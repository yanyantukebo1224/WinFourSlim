# GPU driver development log

## 2026-12-24 — EDK2 source audit and CI verification

### Done
- Audited WinFourSlim `ps4gpu.c`, INF, build script and EDK2 platform patch. Confirmed current driver is display-only KMDOD.
- Audited PS4-EDK2 README, build script, INF, Liverpool patch and UMD documentation.
- Identified upstream base `D-Ogi/amdgpu-wddm` (`d58af2be`) and LLVM clang-cl/lld-link + WDK/SDK 10.0.26100.0 toolchain.
- Confirmed EDK2 stage separation: stage 0 display-only, stage 1 hardware initialization, stage 2 gated full WDDM. Normal retail-microcode startup is documented as display-only; development-kit microcode is excluded.
- Confirmed EDK2 PS4F consumer contract: 36-byte ACPI header and bounded/versioned PS4GPUFW store with eight entries.
- Checked WinFour `patches/edk2-ps4.patch`: no PS4F or Liverpool firmware handoff. ACPI changes include QEMU test-bench path only.
- Found PCI ID difference: EDK2 uses 1002:9923; WinFour INF lists 1002:9924 and 1002:9920. No blind ID change made.
- Verified Actions run 51519311739: job `Build PS4 GPU driver (x64)` completed successfully. This validates current KMDOD build and certificate check only, not EDK2 KMD or hardware acceleration.
- Updated ROADMAP and added EDK2_PORTING_AUDIT.

### Additional work in this pass
- Added `.github/workflows/gpu-edk2-kernel.yml`: manual, pinned EDK2/amdgpu-wddm kernel-only build using LLVM + WDK/SDK; no UMD, OS image, UEFI, or firmware packaging. It requires the operator to confirm they reviewed and accepted Microsoft WDK/SDK terms.
- The new workflow has not been run yet; the confirmation is intentionally not supplied by the assistant.
- Added `EDK2_PORTING_AUDIT.md` and updated the roadmap with the verified stage and compatibility distinctions.

### Not done / blockers
- No EDK2 source port merged yet.
- WinFour PS4F producer/ACPI handoff not present or verified.
- Actual Slim PCI identity, BAR/MMIO, MSI, memory map and reset ownership unknown.
- No hardware GPU init, 3D, Vulkan, D3D, OpenGL or UVD test performed.
- Existing MinGW workflow does not compile upstream amdgpu-wddm port.

### Next
1. Add pinned, reproducible kernel-only EDK2/amdgpu-wddm build to driver-only Actions (LLVM + WDK); no full OS/UEFI build.
2. Audit exact PS4F producer and compare with KMD consumer.
3. Verify Slim PCI ID and resources before MMIO/register-writing port.
4. Design fail-safe stage gates and rollback, then begin staged KMD port.
5. Audit UMDs individually and add API-level tests after KMD contract works.

## Earlier baseline
- Added driver-only Actions workflow for WinFour KMDOD.
- Fixed test-certificate verification in CI.
- Established GPU driver roadmap.
