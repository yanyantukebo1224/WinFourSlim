/** Minimal PS4F ACPI publisher for WinFour's Universal Payload.
 * Firmware bytes are provided at runtime through a validated GUID HOB.
 * No firmware is embedded in this module or build artifacts.
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */
#include <Uefi.h>
#include <IndustryStandard/Acpi.h>
#include <Protocol/AcpiTable.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include "Ps4GpuFw.h"

STATIC EFI_GUID mPs4GpuFwHobGuid = PS4_GPU_FW_HOB_GUID;

STATIC
BOOLEAN
ValidateStore(IN CONST PS4_GPU_FW_STORE *Store, IN UINT32 AvailableBytes)
{
  UINT32 Index;
  UINT32 Other;

  if (Store == NULL || AvailableBytes < sizeof(PS4_GPU_FW_STORE) ||
      AvailableBytes > PS4_GPU_FW_MAX_TOTAL ||
      Store->Magic != PS4_GPU_FW_MAGIC ||
      Store->Version != PS4_GPU_FW_VERSION ||
      Store->TotalBytes != AvailableBytes) {
    return FALSE;
  }

  for (Index = 0; Index < PS4_GPU_FW_COUNT; Index++) {
    UINT32 Offset = Store->Entries[Index].Offset;
    UINT32 Size = Store->Entries[Index].Size;
    if (Size < 64 || Size > 0x10000 || Offset < sizeof(PS4_GPU_FW_STORE) ||
        Offset > Store->TotalBytes || Size > Store->TotalBytes - Offset ||
        (Offset & 3) != 0) {
      return FALSE;
    }
    for (Other = 0; Other < Index; Other++) {
      UINT32 OtherOffset = Store->Entries[Other].Offset;
      UINT32 OtherSize = Store->Entries[Other].Size;
      if (Offset < OtherOffset + OtherSize && OtherOffset < Offset + Size) {
        return FALSE;
      }
    }
  }
  return TRUE;
}

STATIC
BOOLEAN
IsReservedStoreRange(IN EFI_PHYSICAL_ADDRESS Base, IN UINT64 Length)
{
  EFI_HOB_MEMORY_ALLOCATION *Allocation;

  for (Allocation = (EFI_HOB_MEMORY_ALLOCATION *)GetFirstHob(EFI_HOB_TYPE_MEMORY_ALLOCATION);
       Allocation != NULL;
       Allocation = (EFI_HOB_MEMORY_ALLOCATION *)GetNextHob(EFI_HOB_TYPE_MEMORY_ALLOCATION, Allocation)) {
    if (Allocation->AllocDescriptor.MemoryBaseAddress == Base &&
        Allocation->AllocDescriptor.MemoryLength >= Length &&
        Allocation->AllocDescriptor.MemoryType == EfiReservedMemoryType) {
      return TRUE;
    }
  }
  return FALSE;
}

STATIC
VOID
InstallPs4GpuFwTable(VOID)
{
  EFI_HOB_GUID_TYPE *Hob;
  CONST PS4_GPU_FW_HOB *FwHob;
  CONST PS4_GPU_FW_STORE *Store;
  EFI_ACPI_DESCRIPTION_HEADER *Table;
  EFI_ACPI_TABLE_PROTOCOL *AcpiTable;
  UINTN TableLength;
  UINTN TableKey;
  EFI_STATUS Status;

  Hob = GetFirstGuidHob(&mPs4GpuFwHobGuid);
  if (Hob == NULL || GET_GUID_HOB_DATA_SIZE(Hob) < sizeof(PS4_GPU_FW_HOB)) {
    DEBUG((DEBUG_INFO, "PS4F: no GPU firmware HOB; keep display-only fallback\n"));
    return;
  }

  FwHob = (CONST PS4_GPU_FW_HOB *)GET_GUID_HOB_DATA(Hob);
  if (FwHob->StorePhys == 0 || (FwHob->StorePhys & 0xFFFULL) != 0 ||
      FwHob->StorePhys > MAX_UINT64 - FwHob->TotalBytes ||
      FwHob->Reserved != 0 ||
      FwHob->TotalBytes < sizeof(PS4_GPU_FW_STORE) ||
      FwHob->TotalBytes > PS4_GPU_FW_MAX_TOTAL) {
    DEBUG((DEBUG_ERROR, "PS4F: invalid firmware HOB\n"));
    return;
  }

  if (!IsReservedStoreRange((EFI_PHYSICAL_ADDRESS)FwHob->StorePhys,
                            (FwHob->TotalBytes + 0xFFFULL) & ~0xFFFULL)) {
    DEBUG((DEBUG_ERROR, "PS4F: store is not covered by a reserved-memory HOB\\n"));
    return;
  }

  Store = (CONST PS4_GPU_FW_STORE *)(UINTN)FwHob->StorePhys;
  if (!ValidateStore(Store, FwHob->TotalBytes)) {
    DEBUG((DEBUG_ERROR, "PS4F: invalid firmware store; not publishing\n"));
    return;
  }

  Status = gBS->LocateProtocol(&gEfiAcpiTableProtocolGuid, NULL, (VOID **)&AcpiTable);
  if (EFI_ERROR(Status)) {
    DEBUG((DEBUG_ERROR, "PS4F: ACPI table protocol unavailable: %r\n", Status));
    return;
  }

  TableLength = sizeof(EFI_ACPI_DESCRIPTION_HEADER) + Store->TotalBytes;
  Table = AllocateZeroPool(TableLength);
  if (Table == NULL) {
    DEBUG((DEBUG_ERROR, "PS4F: allocation failed\n"));
    return;
  }

  Table->Signature = PS4_GPU_FW_ACPI_SIG;
  Table->Length = (UINT32)TableLength;
  Table->Revision = 1;
  CopyMem(Table->OemId, "WINF4R", sizeof(Table->OemId));
  CopyMem(&Table->OemTableId, &Store->Magic, sizeof(Table->OemTableId));
  Table->OemRevision = 1;
  Table->CreatorId = SIGNATURE_32('W', 'F', '4', 'R');
  Table->CreatorRevision = 1;
  CopyMem((UINT8 *)Table + sizeof(*Table), Store, Store->TotalBytes);
  Table->Checksum = (UINT8)(0 - CalculateCheckSum8((UINT8 *)Table, TableLength));

  Status = AcpiTable->InstallAcpiTable(AcpiTable, Table, TableLength, &TableKey);
  DEBUG((EFI_ERROR(Status) ? DEBUG_ERROR : DEBUG_INFO,
         "PS4F: install table length %u: %r\n", (UINT32)TableLength, Status));
  FreePool(Table);
}

EFI_STATUS
EFIAPI
Ps4GpuFwAcpiDxeEntry(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  InstallPs4GpuFwTable();
  return EFI_SUCCESS;
}
