/** PS4 GPU firmware store contract (PS4-EDK2 compatible).
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */
#ifndef PS4_GPU_FW_H_
#define PS4_GPU_FW_H_
#define PS4_GPU_FW_HOB_GUID \
  { 0x8d3a1f52, 0x4c9e, 0x47b1, { 0xa3, 0x64, 0x19, 0x7e, 0x5c, 0x02, 0xb8, 0x41 } }
#define PS4_GPU_FW_COUNT 8u
#define PS4_GPU_FW_MAGIC 0x5746555047345350ULL
#define PS4_GPU_FW_VERSION 1u
#define PS4_GPU_FW_MAX_TOTAL (256u * 1024u)
#define PS4_GPU_FW_ACPI_SIG 0x46345350u
typedef struct { unsigned int Offset; unsigned int Size; } PS4_GPU_FW_ENTRY;
typedef struct {
  unsigned long long Magic;
  unsigned int Version;
  unsigned int TotalBytes;
  PS4_GPU_FW_ENTRY Entries[PS4_GPU_FW_COUNT];
} PS4_GPU_FW_STORE;
typedef struct {
  unsigned long long StorePhys;
  unsigned int TotalBytes;
  unsigned int Reserved;
} PS4_GPU_FW_HOB;
#endif
