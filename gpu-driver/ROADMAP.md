# PS4 GPU driver development roadmap

Target: PS4 Slim (Baikal first). Keep any Pro-specific path separate.
This work covers **only** `gpu-driver/` and its driver-only GitHub Actions;
it does not rebuild the Windows image, UEFI, hypervisor, or WinFour distro.

## Current WinFour baseline

- WDDM 1.2 KMDOD (display-only) driver.
- Takes ownership of the UEFI boot framebuffer and copies Windows' display-only
  presentation updates into it.
- PCI IDs currently listed in the WinFour INF: `1002:9924` and `1002:9920`.
- No GCN command submission, GPU memory manager, shader execution, or working
  Direct3D/Vulkan/OpenGL user-mode driver is implemented in this folder.
- This baseline is not 3D acceleration and is not yet validated on the target
  Slim hardware.

## Primary technical reference: PS4-EDK2

Use the public PS4-EDK2 GPU implementation as the primary architectural reference,
not as a binary blob to drop into WinFour.

Reference locations:
- `NarYuki/PS4-EDK2/windows/ps4gpu/README.md`
- `NarYuki/PS4-EDK2/windows/ps4gpu/ps4gpu.inf`
- `NarYuki/PS4-EDK2/windows/ps4gpu/build.sh`
- `NarYuki/PS4-EDK2/windows/ps4gpu/patches/ps4-liverpool.patch`
- `NarYuki/PS4-EDK2/windows/ps4gpu/umd/`

The EDK2 work is a Liverpool port of `D-Ogi/amdgpu-wddm` (base `d58af2be` plus its PS4 patch), compiled with clang-cl/lld-link and WDK/SDK 10.0.26100.0. It contains staged Liverpool hardware initialization, firmware validation, memory/GART and SDMA work, interrupt handling, a gated full-WDDM path, and Mesa-derived UMD work.

**Important stage distinction:** EDK2 source contains stage-1 engine work and stage-2 full-WDDM code, but its documented normal retail-microcode startup is display-only and reports that no GPU register was written. Its README says the best-tested full/game configuration used development-kit microcode. That microcode is not included and is out of scope. Port public source architecture only; enable hardware paths only when they work with legitimate retail firmware from the user's own console. Source presence is not proof that a feature is enabled or works on this Slim.

The EDK2 package has Vulkan RADV and a wider Mesa/Direct3D/OpenGL component layout. Audit each UMD individually: a registered DLL or stub export is not proof of functional rendering. Track UVD/video decode separately.

Important compatibility work before reuse:
1. Compare the WinFour EDK2 patch and ACPI table construction against the exact
   PS4-EDK2 `PS4F` producer and consumer layouts.
2. Compare PCI identity/subsystem IDs, BAR/MMIO resources, framebuffer ownership,
   interrupt routing/MSI availability, memory apertures and device reset behavior.
3. Port the kernel-mode pieces in small, independently buildable stages.
4. Port or adapt the user-mode driver stack only after the KMD's memory,
   synchronization and command-submission interfaces are stable.
5. Keep the WinFour display-only driver as a recovery fallback throughout.

Do not assume the EDK2 binaries are drop-in compatible: WinFour's firmware,
hypervisor hand-off, ACPI namespace, Windows build and PCI resource exposure
must match the driver's expectations.

## Staged implementation plan

1. **Driver-only CI** — build only `gpu-driver/`, validate AMD64 PE format,
   driver entry/subsystem, INF/catalog/package consistency, and publish a
   driver-only Actions artifact. No full OS/UEFI image build.
2. **Reference audit** — record the EDK2 KMD/UMD architecture, upstream base
   revision, patch set, build dependencies, supported WDDM/DDI levels, and
   licensing obligations. Add static checks for the PS4F table contract.
3. **Firmware/ACPI contract** — verify that WinFour exposes the same safe,
   validated retail firmware data contract expected by the driver. Never add
   proprietary development-kit microcode to CI or artifacts.
4. **Kernel display + device lifecycle** — reliable start/stop, framebuffer
   fallback, modes, power transitions and diagnostics on the target Slim.
5. **GCN engine bring-up** — adapt the public Liverpool/CIK register and
   initialization logic in gated stages; validate memory, rings, interrupts,
   fences and reset independently. Keep acceleration disabled by default.
6. **User-mode graphics** — integrate compatible D3D/Vulkan/OpenGL components
   only after kernel interfaces are proven. Add feature-level and stability
   tests; do not advertise acceleration until tests pass on real hardware.


## Compatibility findings (2026-12-24)

- EDK2 Liverpool INF identifies PCI `1002:9923`; WinFour currently lists `1002:9924` and `1002:9920`. Confirm the actual Slim identity before changing IDs.
- EDK2 KMD reads eight validated firmware images from the `PS4F` ACPI table. Its consumer expects a 36-byte ACPI header followed by a versioned `PS4GPUFW` store with eight offset/size entries and bounds checks.
- WinFour's current `patches/edk2-ps4.patch` has no PS4F or Liverpool firmware handoff. Its ACPI changes include a QEMU test-bench path, not the PS4F producer. PS4F is not confirmed in WinFour.
- EDK2 stage-2 is gated by persistent state/boot-health logic. Preserve safe gating and Microsoft Basic Display recovery.
- EDK2 build needs pinned upstream source, clang-cl/lld-link and WDK/SDK. Current MinGW CI proves only the small KMDOD build.

See `EDK2_PORTING_AUDIT.md` for the source-level comparison.

## Roadmap

1. Keep current driver-only CI green.
2. Add a reproducible kernel-only EDK2/amdgpu-wddm build in Actions (LLVM + WDK); no full OS/UEFI build or firmware blobs.
3. Resolve PCI IDs, BAR/MMIO, ACPI/PS4F, firmware memory lifetime, MSI, memory apertures and reset ownership.
4. Port safe KMD lifecycle and stage-1 pieces behind gates; validate each independently.
5. Enable full WDDM only after stage-1 validation: VidMm, per-process GPU VA, command submission, scheduling, fences and reset.
6. Port UMDs feature-by-feature: RADV/Vulkan, D3D11/12, OpenGL; audit UVD separately.
7. Exceed reference with telemetry, regression tests, stricter validation, rollback, API coverage and performance tuning.

## Licensing and firmware rules

- The PS4-EDK2 GPU README identifies its `amdgpu-wddm` derivative and
  `ps4gpu.sys` as PolyForm Noncommercial License 1.0.0. Review and preserve
  all upstream notices and license terms before copying, modifying, or
  redistributing any source or binary. Do not silently relicense it.
- AMD/Linux source files retain their individual upstream licenses and notices.
- Do not fetch, commit, embed, publish or redistribute proprietary console
  firmware or development-kit microcode. CI may build against public source and
  use test fixtures, but it must not manufacture or package firmware blobs.
- Use only the firmware/microcode legitimately supplied by the user's own
  console at runtime, through a documented and validated interface.

## Test policy

- GitHub-hosted Actions can compile and statically inspect x64 driver artifacts;
  it cannot validate PS4 hardware behavior.
- Every hardware-dependent change must preserve a recoverable Microsoft Basic
  Display path. Hardware tests are required before a stage is called working.
- CI artifacts contain only the driver/package outputs and public test material.
