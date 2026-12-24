# PS4-EDK2 to WinFourSlim GPU porting audit

Date: 2026-12-24. Target: PS4 Slim CUH-2xxx, Baikal B1. Source audit only; no hardware validation implied.

## Result
WinFour currently has a small WDDM 1.2 KMDOD. PS4-EDK2 has a much larger Liverpool port of amdgpu-wddm, but separates safe display-only operation, staged engine initialization, and gated full WDDM. Its documented normal retail-microcode startup is display-only. Do not equate code present in the tree with features active on retail firmware.

## WinFour confirmed state
- `gpu-driver/ps4gpu.c` acquires/maps the post-display framebuffer and copies display-only present updates. The ISR returns FALSE.
- No GCN command submission, GPU memory manager, shader execution, or working 3D UMD is present in this folder.
- INF IDs are `1002:9924` and `1002:9920`; do not change them until actual Slim PCI identity is confirmed.
- `patches/edk2-ps4.patch` still contains no PS4F producer. The WinFour Linux loader now has an optional PS4GPUFW store segment and GUID HOB; a new minimal `uefi/Ps4GpuFwAcpiDxe` module publishes PS4F. The module is integrated into the Universal Payload build by `tools/integrate-gpu-fw-dxe.py`. Its UEFI build is pending CI, and physical hardware behavior is unverified.

## PS4-EDK2 confirmed state
- Upstream base: `D-Ogi/amdgpu-wddm` commit prefix `d58af2be`, plus `ps4-liverpool.patch`.
- Toolchain: clang-cl + lld-link + WDK/SDK NuGet 10.0.26100.0.
- EDK2 INF identifies Liverpool as PCI `1002:9923`.
- Firmware: PS4F producer is in upstream `Ps4Pkg/Drivers/Ps4AcpiDxe/Ps4AcpiDxe.c`; shared layout is `Ps4Pkg/Include/Guid/Ps4GpuFw.h`. The loader extracts eight Orbis-supplied images into initramfs, `phase4/main.c` packs them into reserved memory and passes a GUID HOB, then Ps4AcpiDxe installs PS4F. The KMD expects a 36-byte ACPI header followed by bounded/versioned `PS4GPUFW` store with eight offset/size entries.
- Stage 0 preserves firmware scanout/display-only. Stage 1 contains Liverpool hardware/engine initialization. Stage 2 is the gated full-WDDM path. MEC compute engines remain halted during stage 1.
- Normal retail-microcode startup is documented as `started, display-only, no register written`. README describes development-kit microcode as the most complete/game-tested configuration. Such microcode is out of scope and must never enter source, CI, or artifacts.
- UMD tree includes RADV/Vulkan, radeonsi/D3D10-11, D3D12 and OpenGL components. A separate stub UMD returns E_NOTIMPL; package registration is not proof of functional rendering. The retail CP compatibility patch changes predication, surface sync, indirect draw and pipeline-stat behavior in shared Mesa command-buffer code. UVD reads a separate `liverpool_refresh_uvd.bin` from the driver directory and must be validated independently. See `RETAIL_UMD_PORT_PLAN.md`.

## Compatibility matrix
| Area | WinFourSlim | PS4-EDK2 | Status |
|---|---|---|---|
| KMD | WDDM 1.2 KMDOD | amdgpu-wddm Liverpool KMD | Not drop-in |
| PCI ID | 9924 / 9920 | 9923 | Verify on actual Slim |
| Boot framebuffer | Acquire/map/copy | Preserved in stage 0 | Concept reusable |
| PS4F | Optional loader HOB + new DXE publisher | HOB consumer + ACPI table | Implemented in source; UEFI CI/hardware pending |
| GCN init | None | Staged Liverpool code | Not ported |
| VRAM/GART/VidMm | None | Staged KMD path | Not ported |
| SDMA/rings/fences | None | Staged engine/full-WDDM | Not ported |
| Interrupt/MSI | ISR stub | Liverpool IH/MSI logic | Not ported; resources unknown |
| 3D UMD | None | Mesa-derived components | Not ported |
| UVD/video | None | UVD-related code paths | Not validated |

## Porting rules
1. Port source at pinned upstream revisions; do not transplant EDK2 binaries.
2. Specify and validate the PS4F producer/consumer contract before relying on it. Never fabricate firmware data.
3. Confirm actual PCI ID, BAR/MMIO, interrupt resources, RAM/VRAM map and reset ownership before register writes.
4. Keep hardware-writing/full-WDDM stages disabled by default until each preceding stage passes target tests.
5. Preserve boot framebuffer and Basic Display recovery.
6. Keep firmware out of CI; never use or distribute development-kit microcode.
7. Preserve PolyForm Noncommercial, AMD/Mesa and other third-party notices/licenses.

## Next
- [x] Add pinned kernel-only EDK2/amdgpu-wddm Actions workflow (LLVM + WDK), no firmware inputs. Manual run is pending operator confirmation of Microsoft package terms.
- [x] Locate upstream PS4F producer and trace the loader → phase4 → HOB → Ps4AcpiDxe → KMD contract.
- [x] Implement optional WinFour loader PS4GPUFW HOB and minimal PS4F DXE publisher. UEFI build and target-hardware validation remain pending.
- [ ] Confirm real Slim PCI ID/resources from Windows hardware report.
- [ ] Define staged gates and rollback before MMIO porting.
