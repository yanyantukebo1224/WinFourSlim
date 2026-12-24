# PS4 GPU firmware handoff — integration plan

Date: 2026-12-24
Status: WinFour source integration implemented; UEFI build and physical Slim validation pending.

## Why this is required

The PS4-EDK2 Liverpool KMD expects eight firmware images through the PS4F ACPI
table (or, as a fallback, in the driver's own directory). WinFourSlim's current
platform patch does not provide that table. A KMD build can succeed without
firmware, but hardware initialization cannot be considered ready.

## Upstream PS4-EDK2 handoff chain

Pinned reference: NarYuki/PS4-EDK2 commit
`041f2ec78e8f88b8cea53353206e310349a6bf93`.

1. The `ps4-uefi.bin` Linux/UEFI loader extracts the eight Orbis-supplied
   Liverpool/Gladius GPU firmware images into the initramfs at
   `lib/firmware/amdgpu/`.
2. `phase4/main.c` scans the initramfs cpio archive for the eight expected
   suffixes, validates their presence/size and packs them into a
   `PS4_GPU_FW_STORE`.
3. The store is copied into the warm-reset reserved memory area. `phase4`
   creates a GUID HOB carrying the physical address and total byte count.
4. `Ps4AcpiDxe` reads that HOB, validates the store header and every
   offset/size range, then installs an ACPI table with signature `PS4F`.
5. The Windows KMD reads `PS4F` through
   `AuxKlibGetSystemFirmwareTable('ACPI', 'PS4F', ...)`, validates all eight
   firmware images, and only then proceeds with the relevant hardware path.

The shared layout is declared in `Ps4Pkg/Include/Guid/Ps4GpuFw.h`:
- eight entries in fixed order: PFP, ME, CE, MEC, MEC2, RLC, SDMA, SDMA1;
- magic `PS4GPUFW`, version 1, maximum total store size 256 KiB;
- each entry is a byte offset and size relative to the start of the store;
- the ACPI table has the standard 36-byte ACPI header followed by the store.

## What WinFourSlim now has

- The root contains `loader/ps4-uefi-boot.c`, which constructs the HOB list
  used to start the EDK2 Universal Payload.
- The loader now accepts an optional locally prepared PS4GPUFW store, validates
  the header and entries, loads it at R+24 MiB in the crash-kernel region, and
  adds a reserved-memory HOB plus the PS4 GPU firmware GUID HOB.
- A minimal WinFour DXE module now validates the GUID HOB/store and installs
  the PS4F ACPI table. The integration script adds it to the Universal Payload
  DSC/FDF. The build is still pending CI.
- `patches/edk2-ps4.patch` adds a QEMU-oriented ACPI test-bench path; it does
  not add the PS4F firmware producer.
- Therefore, PS4F is an upstream integration dependency, not a feature the
  current GPU driver can conjure by itself.

## Safe integration options

A. Reuse the upstream data contract end-to-end:
- identify the exact Linux-side point where the user's own console's Orbis
  firmware files are available;
- pass validated firmware bytes into reserved memory before the UEFI handoff;
- add a versioned GPU firmware HOB to the existing loader HOB list;
- add a small UEFI DXE producer that validates and installs PS4F;
- preserve the reserved memory through ExitBootServices and Windows startup.

B. Use the KMD's documented driver-directory fallback for local testing:
- accept only locally supplied firmware files from the user's own console;
- never commit, upload, publish, or put them in GitHub Actions artifacts;
- validate all eight images before any hardware writes;
- keep the full-WDDM and register-writing stages disabled until validation.

Option A is the preferred automated design. Option B can be a temporary local
test route, but it does not solve the automatic handoff.

## Scope boundary

The integration now spans the Linux loader and UEFI Universal Payload. The
ordinary GPU driver workflow remains driver-only; a separate loader validation
workflow and a separate UEFI payload build workflow test these components.

## Safety and recovery requirements

- Firmware bytes must originate from the user's own console at runtime.
- No firmware blobs in source control, CI cache, build artifacts, releases or
  logs.
- Validate table length, magic, version, entry count, offset overflow, entry
  overlap/range, per-image format and checksum before use.
- Keep Basic Display fallback if PS4F is missing or invalid.
- Do not enable GPU register writes merely because the table exists; the KMD
  must separately pass PCI/MMIO/interrupt and staged initialization checks.
