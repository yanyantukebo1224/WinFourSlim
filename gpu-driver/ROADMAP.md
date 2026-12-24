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

The EDK2 implementation is substantially beyond KMDOD. Its public package
describes a kernel-mode WDDM driver plus user-mode components for Direct3D 9/11/12,
Vulkan, OpenGL and H.264/UVD. Its kernel driver is a port of
`D-Ogi/amdgpu-wddm`, with Liverpool/GCN-specific adaptations based on public
AMD/Linux CIK code. The driver obtains the eight firmware microcode images from
the `PS4F` ACPI table exposed by the PS4 firmware at boot.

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
