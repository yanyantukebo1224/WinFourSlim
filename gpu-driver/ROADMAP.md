# PS4 GPU driver development roadmap

Target: PS4 Slim (Baikal first), with the existing PS4 Pro path kept separate.
This roadmap covers **only** `gpu-driver/`; it does not rebuild the Windows image,
UEFI, hypervisor, or the WinFour distro.

## Current baseline

- WDDM 1.2 KMDOD (display-only) driver.
- Takes ownership of the UEFI boot framebuffer and copies Windows' display-only
  presentation updates into it.
- PCI IDs in the INF: `1002:9924` and `1002:9920`.
- No GPU command submission, GCN rings, VRAM manager, shader execution, or
  Direct3D user-mode driver is implemented yet. This is **not 3D acceleration**.
- The driver is marked untested on real PS4 hardware in the source README.

## Development gates

1. **Reproducible CI build** — compile the driver alone, validate AMD64 PE format,
   native subsystem and embedded test signature, and publish a short-lived
   Actions artifact. No rootfs/UEFI/distro build is part of this workflow.
2. **KMDOD correctness** — review framebuffer ownership, pixel format, pitch,
   bounds, device start/stop and failure fallback. Keep the Basic Display path
   available if the miniport fails.
3. **Slim display modes** — only after the baseline is tested on a real Slim,
   implement and validate DCE8 mode-setting/cursor work in isolated steps.
4. **Hardware acceleration research** — separately document the exact GPU
   family, firmware hand-off, MMIO resources, memory layout, interrupt model,
   and GCN generation before attempting command submission.
5. **3D stack** — only after the kernel-mode hardware path is independently
   stable, consider a memory manager, command processor/rings, synchronization,
   and a matching user-mode driver. A display-only KMDOD cannot be upgraded to
   D3D acceleration by changing INF metadata or enabling a registry flag.

## Test policy

- GitHub-hosted Actions can compile and statically inspect the x64 driver, but
  cannot validate PS4 hardware behavior.
- Every hardware-dependent change must retain a safe fallback to Microsoft's
  Basic Display Adapter and be tested on the intended Slim model before being
  treated as working.
- Never package or redistribute proprietary console firmware/microcode. The
  build artifact contains only the driver build and public test certificate.
