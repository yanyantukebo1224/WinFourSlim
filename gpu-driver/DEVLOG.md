# GPU driver development log

## 2026-12-24 — EDK2 source audit and CI verification

### Done
- Audited WinFourSlim `ps4gpu.c`, INF, build script and EDK2 platform patch. Confirmed current driver is display-only KMDOD.
- Audited PS4-EDK2 README, build script, INF, Liverpool patch, UMD documentation, shared `Ps4GpuFw.h`, `phase4/main.c` and `Ps4AcpiDxe.c`.
- Identified upstream base `D-Ogi/amdgpu-wddm` (`d58af2be`) and LLVM clang-cl/lld-link + WDK/SDK 10.0.26100.0 toolchain.
- Confirmed EDK2 stage separation: stage 0 display-only, stage 1 hardware initialization, stage 2 gated full WDDM. Normal retail-microcode startup is documented as display-only; development-kit microcode is excluded.
- Traced the full upstream PS4F producer chain: Linux loader extracts Orbis firmware into initramfs; phase4 packs eight images into reserved memory and a GUID HOB; Ps4AcpiDxe validates and publishes PS4F; KMD reads and validates the table. Shared contract is 36-byte ACPI header plus bounded/versioned PS4GPUFW store with eight entries.
- Checked WinFour root/loader/UEFI patch: its loader creates a HOB list but has no GPU firmware HOB; no upstream phase4 or Ps4AcpiDxe exists in this repo. The EDK2 patch's ACPI changes are QEMU test-bench only.
- Found PCI ID difference: EDK2 uses 1002:9923; WinFour INF lists 1002:9924 and 1002:9920. No blind ID change made.
- Verified Actions run 51519311739: job `Build PS4 GPU driver (x64)` completed successfully. This validates current KMDOD build and certificate check only, not EDK2 KMD or hardware acceleration.
- Updated ROADMAP and added EDK2_PORTING_AUDIT.

### Additional work in this pass
- Added `.github/workflows/gpu-edk2-kernel.yml`: manual, pinned EDK2/amdgpu-wddm kernel-only build using LLVM + WDK/SDK; no UMD, OS image, UEFI, or firmware packaging. It requires the operator to confirm they reviewed and accepted Microsoft WDK/SDK terms.
- The new workflow has not been run yet; the confirmation is intentionally not supplied by the assistant.
- Added `EDK2_PORTING_AUDIT.md` and `FIRMWARE_HANDOFF_PLAN.md`; updated the roadmap with verified stage, compatibility and PS4F producer-chain findings.

### Not done / blockers
- No EDK2 source port merged yet.
- WinFour PS4F producer/ACPI handoff not implemented; requires Linux loader + UEFI DXE integration outside current gpu-driver-only build scope.
- Actual Slim PCI identity, BAR/MMIO, MSI, memory map and reset ownership unknown.
- No hardware GPU init, 3D, Vulkan, D3D, OpenGL or UVD test performed.
- Existing MinGW workflow does not compile upstream amdgpu-wddm port.

### Next
1. Run the new manual kernel-only workflow after the operator confirms Microsoft package terms.
2. Design WinFour loader/UEFI PS4F handoff (cross-scope change), or document a local driver-directory fallback.
3. Verify Slim PCI ID and resources before MMIO/register-writing port.
4. Design fail-safe stage gates and rollback, then begin staged KMD port.
5. Audit UMDs individually and add API-level tests after KMD contract works.

## Earlier baseline
- Added driver-only Actions workflow for WinFour KMDOD.
- Fixed test-certificate verification in CI.
- Established GPU driver roadmap.
