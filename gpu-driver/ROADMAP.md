# PS4 GPU driver development roadmap

Target: PS4 Slim CUH-2xxx / Baikal B1 first. Keep Pro-specific behavior separate.
Scope: GPU KMD, UMD, Linux loader, UEFI ACPI handoff and GPU-only validation.
Do not rebuild the full Windows image/rootfs for ordinary driver iterations.

## Current WinFour baseline

- `gpu-driver/ps4gpu.c` is a WDDM 1.2 KMDOD/display-only driver.
- It acquires the UEFI post-display framebuffer and copies Windows' display-only
  presentation updates into it.
- It has no GCN command submission, GPU memory manager, shader execution or
  functional 3D UMD.
- INF currently lists PCI IDs `1002:9924` and `1002:9920`. Do not change them
  until the actual Slim PCI identity and resources are captured.
- This baseline is not 3D acceleration.

## PS4-EDK2 reference findings

Pinned source reference: `NarYuki/PS4-EDK2` commit
`041f2ec78e8f88b8cea53353206e310349a6bf93`.

The KMD is a Liverpool port of `D-Ogi/amdgpu-wddm` base
`d58af2be9cc84e4f09ebdc28d1f7a3573ba4ae9e`, compiled with clang-cl/lld-link
and WDK/SDK 10.0.26100.0. It contains:
- stage 0: inherited firmware scanout/display-only, no GPU register writes;
- stage 1: gated Liverpool engine initialization, firmware validation,
  memory/GART, SDMA, interrupt and fence infrastructure;
- stage 2: gated full-WDDM/VidMm/command-submission path;
- UMD components: RADV/Vulkan, Mesa D3D10/11, D3D12 and OpenGL;
- separate UVD/video decode paths.

The upstream stage ladder is granular and should be preserved rather than
jumping directly to full WDDM:
- 0: display-only, no GPU register writes;
- 1: BAR5 mapping and read-only memory-controller state check;
- 2: GART enable for VMID 0;
- 3: interrupt ring on MSI;
- 4: RLC/CP firmware, GFX ring and interrupt fence test;
- 5: SDMA firmware and ring tests;
- 6: VM contexts and an indirect buffer in VMID 1;
- 7: SDMA paging primitives;
- 8: full WDDM table, armed over two starts with the boot-loop guard.
Every level must pass independently on the real Slim; an install resets to
level 0, and leaving level 8 must disarm it back to display-only.

**Retail-vs-development distinction:** the upstream README documents the normal
retail-microcode startup as display-only, with no register written. Stage 1 and
stage 2 are guarded and are not automatically enabled by merely supplying PS4F.
The upstream README describes its most tested/full game configuration as using
development-kit microcode. That microcode is excluded from this project: do not
fetch, package, commit, or distribute it. Retail microcode has separate Mesa
compatibility patches for predication, surface sync, indirect draws and pipeline
statistics, but that does not prove full WDDM stability on this Slim.

Do not claim that every UMD/API is functional because a DLL or INF exists. Verify
each API and feature level on real hardware. D3D9 is not currently counted as a
confirmed EDK2 UMD target.

## WinFour PS4F handoff implementation

Source changes now provide an optional runtime path:
1. `loader/pack-gpu-fw.py` packs eight locally supplied retail firmware images
   into the PS4GPUFW v1 store. It validates AMD v1.0 per-kind headers, file
   lengths, microcode ranges, alignment and jump-table bounds.
2. `loader/ps4-uefi-boot.c` validates the store again, places it at a dedicated
   crash-region slot (R + 24 MiB), reserves the memory, adds the PS4 GPU GUID
   HOB and includes the bytes as a kexec segment.
3. `uefi/Ps4GpuFwAcpiDxe` validates the HOB/store and publishes the PS4F ACPI
   table. `tools/integrate-gpu-fw-dxe.py` inserts the module into the pinned
   UefiPayloadPkg DSC/FDF; `build-upl.sh` invokes that integration.
4. `distro/init` optionally reads `/user/home/windows-gpu-fw.store`. If absent
   or invalid, PS4F is omitted and the display-only fallback remains.

No firmware payload is in Git, CI, cache, artifacts or releases. The KMD must
still validate the actual eight images before any firmware write.

## Current CI status (2026-12-24)

- Existing WinFour display-only driver build: passed.
- Loader + PS4GPUFW packer + C validator: passed at run
  `51522518335`; synthetic tests accept a valid store and reject corrupted or
  overlapping entries. No real firmware is used in CI.
- Latest UEFI PS4F DXE payload build: passed at run
  `51522935191` (commit `532c16406929f6bc47c3b1cccc416d95bac588bb`).
  It verifies `Ps4GpuFwAcpiDxe.efi` and `DXEFV.Fv`, including the reserved-memory
  allocation-HOB coverage check, and uploads firmware-free artifact
  `universal-payload-ps4f` (ID `17741723444`; SHA-256
  `a01e1fc60a5150339411b53f52a439b63c6f92ebf4e8872e4de0b384c75e38ed`).
- EDK2 kernel-only KMD build is a separate manual workflow and has not been run;
  its operator must personally review and confirm Microsoft's WDK/SDK package terms.
- Startup diagnostics now enumerate all AMD display-class PCI functions and capture BAR/IRQ/MSI/resource metadata; `sh -n distro/init` is added to loader CI. Real values still require a Slim boot.

## Next engineering stages

1. UEFI DXE build and linked-image verification passed at run `51522935191`; the latest firmware-free artifact is `17741723444`.
2. Run the pinned EDK2 KMD kernel-only build, with retail microcode mode and no
   firmware inputs in CI.
3. Collect the real Slim PCI identity, BAR/resource ranges, IRQ/MSI and memory
   map from `/var/lib/ps4-windows/start.log`; the startup scan now enumerates all AMD display-class functions. Confirm the GPU device ID before INF changes.
4. Validate PS4F publication and reserved-memory lifetime on the physical Slim.
5. Port the KMD in guarded stages. Keep stage 0/Basic Display as fallback; do
   not arm stage 1 until PCI/MMIO/interrupt contracts are verified.
6. After stable KMD stage 1/2, port UMDs feature-by-feature: RADV/Vulkan,
   D3D10/11, D3D12 and OpenGL. Apply the retail CP compatibility patches and
   run API-level tests. Audit UVD separately.
See `RETAIL_UMD_PORT_PLAN.md` for the audited retail command-processor differences and UMD port sequence.
7. Exceed the reference with stronger firmware parsing/CRC verification,
   telemetry, automated regressions, rollback, wider API coverage and tuning.

## License and firmware rules

- The EDK2 amdgpu-wddm derivative and resulting `ps4gpu.sys` are under
  PolyForm Noncommercial License 1.0.0. Preserve required notices and comply
  with its noncommercial terms.
- Preserve AMD/Linux, Mesa, DXVK, vkd3d-proton and other third-party licenses
  independently. Never silently relicense imported code.
- Never use or distribute development-kit microcode. CI uses only synthetic
  firmware fixtures; real retail firmware remains local to the user's own
  console and must not be uploaded as an artifact.
