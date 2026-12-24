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


## 2026-12-24 — PS4F handoff implementation

### Implemented
- Added `loader/ps4_gpu_fw.h` with the fixed-width PS4GPUFW store/HOB ABI and compile-time size assertions.
- Added `loader/pack-gpu-fw.py`: local-only packer for eight user-supplied retail firmware images. It validates file sizes, microcode offsets, store bounds, alignment and overlaps. No firmware is downloaded or stored in Git.
- Updated `loader/ps4-uefi-boot.c`: optional `--gpu-fw-store`, C-side validation, dedicated crash-region slot at R+24 MiB, reserved-memory allocation HOB, PS4 GPU firmware GUID HOB, and kexec segment handoff. Existing boots without the option remain unchanged.
- Added `uefi/Ps4GpuFwAcpiDxe/`: minimal DXE module that validates the HOB/store and publishes the PS4F ACPI table with checksum. Missing/invalid data leaves PS4F absent.
- Added `tools/integrate-gpu-fw-dxe.py`; `build-upl.sh` now inserts the module into the pinned Universal Payload DSC/FDF.
- Updated `distro/init`: looks for `/user/home/windows-gpu-fw.store`; absent store explicitly keeps the display-only fallback.
- Documented local packer usage in the root README.

### CI
- First loader CI exposed a missing `OFF_GPU_FW` constant. Fixed the source and reran.
- Loader + Python packer CI run 51521089985 completed successfully. The run also creates a synthetic test store and passes it through the C validator; no real firmware is present in CI.
- UEFI PS4F DXE build run 51520890734 reached the EDK2 build but failed before compiling the new DXE module: EDK2 could not find `llvm-ar`. Updated the workflow to install LLVM 18 and add `/usr/lib/llvm-18/bin` to PATH; the next run will reveal any module-specific compile issues.

### Not done / blockers
- No physical Slim boot has tested PS4F publication or the store's reserved-memory lifetime.
- PS4F table publication does not itself enable GPU register writes or 3D acceleration.
- Actual Slim PCI ID, BAR/MMIO, interrupt/MSI, VRAM map and reset ownership remain unverified.
- No EDK2 KMD/Full-WDDM port or target-hardware graphics test yet.

### Next
1. Finish and inspect the UEFI payload CI; fix any DSC/FDF/EDK2 compile errors.
2. Run the manual EDK2 KMD kernel-only build after the operator confirms Microsoft WDK/SDK package terms.
3. Verify real Slim PCI resources and memory map before any MMIO/register-writing path.
4. Add loader/HOB negative tests and a dry-run integration test; preserve Basic Display fallback.
5. Begin staged KMD integration only after the handoff and hardware contract are proven.


## 2026-12-24 — retail validation hardening and hardware diagnostics

### Done
- Tightened `loader/pack-gpu-fw.py` to mirror the upstream KMD's v1.0 firmware parser: per-kind header sizes (GFX 44, RLC 52, SDMA 48), declared file length, version, aligned microcode range and jump-table bounds.
- Extended loader CI to test both valid and corrupted PS4GPUFW stores through the C validator. Run 51521656094 completed successfully; no real firmware is used.
- Added read-only GPU PCI diagnostics to `distro/init`: vendor/device/subsystem IDs, class, IRQ, MSI bus and BAR resource ranges are recorded in the startup log.
- Audited upstream retail UMD compatibility and added `RETAIL_UMD_PORT_PLAN.md`: retail SET_PREDICATION, SURFACE_SYNC, indirect-draw and pipeline-stat differences; RADV/Vulkan, D3D10/11, D3D12 and OpenGL port sequence; separate UVD firmware requirement.
- Rewrote ROADMAP and FIRMWARE_HANDOFF_PLAN to match current implementation rather than the earlier design-only state.

### CI update
- UEFI build run 51521338269 successfully compiled `Ps4GpuFwAcpiDxe.efi` and built the Universal Payload and DXEFV. The job failed only because its verification step searched the packed UniversalPayload.elf for a module debug string. The workflow now checks the module .efi and DXEFV output separately.
- Corrected UEFI verification run 51521930908 is in progress.

### Remaining blockers
- No physical Slim has yet booted this PS4F DXE module.
- No actual Slim PCI/BAR/IRQ report has been collected; the new startup logging will provide it on the next WinFour run.
- EDK2 KMD kernel-only build remains manual and awaits operator confirmation of Microsoft WDK/SDK package terms.
- No stage-1 engine bring-up, full WDDM, 3D API, or UVD has been validated on hardware.

### Next
1. Confirm UEFI payload CI passes the corrected module/FV checks.
2. Run the EDK2 kernel-only workflow after WDK/SDK terms are reviewed and accepted by the operator.
3. Use the next PS4 startup log to confirm actual PCI ID, BAR5, IRQ/MSI and memory ranges.
4. Only then decide whether to port/enable Liverpool stage 1; keep stage 0 and Basic Display recovery intact.


## 2026-12-24 — latest loader CI and Liverpool-only input tightening

- Restricted the packer to exact `liverpool_*.bin` names for the Slim target; it no longer accepts Gladius/Pro images by accident.
- Fixed a stale error-message variable reference found during source review.
- Loader/PS4GPUFW CI run 51522118897 passed: Linux loader compiled, synthetic store packed, C validator accepted the valid fixture and rejected the corrupted header, and no firmware blob was produced.
- The EDK2 UEFI build passed at run 51521930908; a new run will also upload the firmware-free payload artifacts.


## 2026-12-24 — fail-closed optional firmware fallback

- Changed the Linux loader so an unreadable, malformed, or too-large-for-the-reserved-region optional PS4GPUFW store is ignored rather than aborting the Windows boot. In each case it continues without a PS4 GPU HOB/PS4F table, preserving the display-only path.
- Changed the startup log to say the store is pending loader validation, not already enabled.
- Loader CI run 51522518335 passed after this change.
- Expanded loader CI run 51522440788 to reject overlapping firmware entries as well as a corrupted header; passed.
- UEFI payload + artifact workflow 51522350192 completed successfully. It built and uploaded `UniversalPayload.elf`, `Ps4GpuFwAcpiDxe.efi` and `DXEFV.Fv` as firmware-free artifact ID 17742476029: https://github.com/yanyantukebo1224/WinFourSlim/actions/runs/51522350192/artifacts/17742476029.


## 2026-12-24 — DXE pointer validation hardening

- Hardened the PS4F DXE publisher: requires the store physical address to be page-aligned and rejects address+length overflow before dereferencing it.
- Linked the firmware-free PS4F Universal Payload artifact from the root README. The previous artifact run 51522350192 succeeded; a new UEFI build is triggered for the pointer-validation change.
- Loader CI remains green after the invalid-store fallback change (run 51522518335).


## 2026-12-24 — EDK2 stage ladder and DXE memory-range validation

- Added the upstream stage 0-8 ladder to ROADMAP and the audit: display-only; BAR5/MC check; GART; MSI interrupt ring; RLC/CP+GFX ring; SDMA; VMID1; SDMA paging; then full WDDM armed across two starts with boot-loop guard.
- Hardened the PS4F DXE module to require the store's page-aligned physical range to be covered by an EfiReservedMemoryType allocation HOB before dereferencing it.
- UEFI build run 51522935191 completed successfully. The `build-universal-payload` job compiled `Ps4GpuFwAcpiDxe.efi`, verified the module/FV outputs, and uploaded the firmware-free `universal-payload-ps4f` artifact (ID `17741723444`).
- Artifact SHA-256: `a01e1fc60a5150339411b53f52a439b63c6f92ebf4e8872e4de0b384c75e38ed`.
- The latest DXE now requires the page-aligned PS4F store range to be covered by an `EfiReservedMemoryType` allocation HOB before it dereferences the store.
- Reminder: none of the GPU stages above has been enabled on the physical Slim. Stage 0 remains the only validated safe baseline in the upstream design.


## 2026-12-24 — PS4F reserved-memory validation build passed

- Confirmed GitHub Actions run `51522935191` completed with conclusion `success` (run number 6, commit `532c16406929f6bc47c3b1cccc416d95bac588bb`).
- All build, PS4F module verification, and firmware-free artifact upload steps passed.
- Artifact `universal-payload-ps4f` (ID `17741723444`) contains the Universal Payload, `Ps4GpuFwAcpiDxe.efi`, and `DXEFV.Fv`; SHA-256 `a01e1fc60a5150339411b53f52a439b63c6f92ebf4e8872e4de0b384c75e38ed`.
- Updated the root README and handoff/roadmap status to point to this newest artifact.
- This is a build-time result only. No PS4 Slim boot, real firmware-store test, GPU MMIO, KMD initialization, or 3D acceleration has been validated.

### Next
1. Operator reviews Microsoft's WDK/SDK package terms and manually starts the EDK2 kernel-only workflow if they agree; assistant does not tick the terms confirmation.
2. Boot WinFour on the Slim with the existing display-only baseline and collect `/var/lib/ps4-windows/start.log` to obtain actual PCI ID, BAR, IRQ and MSI diagnostics.
3. Compare the real hardware report with the pinned EDK2 KMD's PCI/resource assumptions before planning any hardware initialization.
4. Keep stage 0 as default until each hardware stage is independently validated.

## Earlier baseline
- Added driver-only Actions workflow for WinFour KMDOD.
- Fixed test-certificate verification in CI.
- Established GPU driver roadmap.


## 2026-12-24 — broader read-only PCI inventory

- Expanded `distro/init` diagnostics to enumerate every AMD vendor `1002` PCI function with display-class code `0x03*`, instead of relying only on the expected `0000:00:01.0` BDF.
- The log now records each matching function's BDF, vendor/device/subsystem IDs, class, IRQ, MSI bus state, BAR resource ranges, NUMA node, local CPU mask, and bound driver symlink when available.
- Kept the existing `0000:00:01.0` lookup and Slim/legacy stub selection unchanged; the new scan is observational only and does not map, probe, or write BARs.
- Updated `gpu-handoff-validation.yml` to run `sh -n distro/init` and to trigger when `distro/init` changes.
- This change is intended to avoid missing the real GPU if its PCI BDF differs from the current assumption. It still requires a physical boot to produce meaningful values.

### Next
1. Confirm the loader/diagnostic CI run passes.
2. Collect the next Slim `/var/lib/ps4-windows/start.log` and use the enumerated display-class PCI function as the hardware identity source.
3. Do not change PCI IDs, map BARs, or enable Stage 1 until the report is reviewed.
