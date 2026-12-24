# PS4 GPU firmware handoff — implementation and validation

Date: 2026-12-24
Status: source implementation committed; loader CI passed; latest UEFI PS4F
payload build passed (run 51522935191); physical PS4 Slim validation not yet performed.

## Upstream contract

Pinned reference: `NarYuki/PS4-EDK2` commit
`041f2ec78e8f88b8cea53353206e310349a6bf93`.

The upstream chain is:
1. The Linux/UEFI loader has eight retail GPU firmware images available in the
   initramfs.
2. `phase4/main.c` packs the eight images into a `PS4_GPU_FW_STORE` and passes
   its physical address and size in a GUID HOB.
3. `Ps4AcpiDxe` validates the HOB/store and installs the `PS4F` ACPI table.
4. The Windows KMD reads `PS4F`, validates all eight images with
   `LvpFwParse`, then decides which gated hardware stage may proceed.

Shared layout from `Ps4Pkg/Include/Guid/Ps4GpuFw.h`:
- HOB GUID: `8d3a1f52-4c9e-47b1-a364-197e5c02b841`;
- store magic: `PS4GPUFW`, version 1, maximum 256 KiB;
- eight entries in order: PFP, ME, CE, MEC, MEC2, RLC, SDMA, SDMA1;
- entries contain byte offsets and sizes relative to the store;
- ACPI table signature `PS4F`, standard 36-byte ACPI header followed by store.

## WinFour implementation now present

- `loader/ps4_gpu_fw.h`: fixed-width store and HOB structures; compile-time
  assertions for the 80-byte store header and 16-byte HOB.
- `loader/pack-gpu-fw.py`: local-only packer. Requires exactly one file for
  each suffix and validates per-kind AMD firmware header size (GFX 44 bytes,
  RLC 52, SDMA 48), v1.0 header version, declared file length, aligned and
  bounded microcode range, and jump-table bounds.
- `loader/ps4-uefi-boot.c`: optional `--gpu-fw-store` argument; C-side store
  validation; places the store at R + 24 MiB, after the optional 8 MiB vdisk
  region; adds a reserved-memory allocation HOB and PS4 GPU GUID HOB; passes
  the store bytes as a kexec segment.
- `uefi/Ps4GpuFwAcpiDxe/`: minimal DXE publisher. It validates the HOB and
  store again, creates a PS4F ACPI table with a checksum, and installs it via
  EFI ACPI Table Protocol.
- `tools/integrate-gpu-fw-dxe.py`: idempotently copies the DXE module into the
  pinned EDK2 checkout and adds it to UefiPayloadPkg DSC/FDF.
- `build-upl.sh`: invokes the integration script before building the
  Universal Payload.
- `distro/init`: optionally passes `/user/home/windows-gpu-fw.store`. Without
  that file, it logs that display-only fallback remains active.
- `distro/init` also logs read-only GPU PCI identity, BAR resource ranges,
  class, IRQ and MSI bus state into the startup log for later compatibility
  analysis.

## Local use

On a separate machine with Python 3, put the eight matching **retail firmware
files from the user's own console** in one directory. Use one consistent
Liverpool firmware set, with filenames ending in:
`liverpool_pfp.bin`, `liverpool_me.bin`, `liverpool_ce.bin`,
`liverpool_mec.bin`, `liverpool_mec2.bin`, `liverpool_rlc.bin`,
`liverpool_sdma.bin`, and `liverpool_sdma1.bin`.

Run:

```sh
python3 loader/pack-gpu-fw.py --directory /path/to/amdgpu --output windows-gpu-fw.store
```

Copy `windows-gpu-fw.store` to `/user/home/` on the PS4. The startup script
passes it automatically. If the file is missing or invalid, the PS4F handoff
is not created and the existing display-only path remains.

## CI and current limitations

- Loader/packer/C-validator workflow passed at run `51522518335`; it validates
  valid, corrupted-header and overlapping-entry stores using synthetic fixtures only.
- Latest UEFI PS4F payload build passed at run `51522935191`; it verifies the
  DXE module and firmware volume, including the reserved-memory allocation-HOB
  coverage check. Firmware-free artifact `universal-payload-ps4f` is ID
  `17741723444` (SHA-256 `a01e1fc60a5150339411b53f52a439b63c6f92ebf4e8872e4de0b384c75e38ed`).
- No firmware blobs are stored in the repository, CI cache, build artifacts,
  releases or logs.
- The upstream KMD records the firmware CRC field but does not verify it.
  Independent CRC verification remains a possible hardening task.
- PS4F publication does not enable register writes, stage 1 or full WDDM by
  itself. The upstream normal retail-microcode start is display-only by
  default. Hardware stages remain gated until the real Slim PCI/MMIO/IRQ and
  memory contracts are proven.
- Startup diagnostics now enumerate all AMD display-class PCI functions and log BDF, IDs, BAR resources, IRQ/MSI state, NUMA/local-CPU metadata and driver binding. This is read-only and still needs a physical Slim boot.
- No physical Slim has yet tested PS4F publication or reserved-memory lifetime.

## Recovery and safety requirements

- Never download, commit, embed, upload or redistribute proprietary firmware.
  Do not use development-kit microcode.
- Validate table length, magic, version, entry count, offset overflow, entry
  overlap/range, per-image header/version, microcode range and jump-table bounds.
- Keep Basic Display fallback if the store is absent, malformed, or the KMD
  refuses to start.
- Do not enable GPU register writes merely because PS4F exists. KMD stage gates
  must independently validate PCI identity, BAR/MMIO, interrupt/MSI routing,
  memory apertures, reset ownership and firmware compatibility.
