# Retail microcode UMD compatibility port plan

Date: 2026-12-24
Status: upstream retail compatibility changes audited; not ported into WinFour.

## Why a separate UMD port is needed

The PS4-EDK2 UMD tree is not just a set of DLLs. It includes Mesa-derived
RADV/Vulkan, radeonsi/D3D10-11, D3D12, OpenGL and hosted WDDM components. Retail
PS4 command-processor microcode differs from the development-kit version.
Loading the retail firmware table is not enough: command streams emitted by
the UMD must match the retail parser and synchronization behavior.

## Confirmed retail CP differences from upstream `umd/retail/README.md`

1. **SET_PREDICATION** — retail firmware supports the ZPASS operation, but its
   BOOL64/BOOL32/PRIMCOUNT paths can wait forever for occlusion results. The
   upstream Mesa patch converts those unsupported operations to CLEAR (draws
   execute unconditionally) while preserving ZPASS.
2. **SURFACE_SYNC** — setting DEST_BASE in CP_COHER_CNTL can trigger ME-side
   partial flushes and stall. The retail path emits CACHE_FLUSH_AND_INV_EVENT
   first when CB/DB actions are required, then SURFACE_SYNC without DEST_BASE.
3. **Indirect draws** — retail PFP accepts the old 6-dword
   DRAW_(INDEX_)INDIRECT_MULTI form, not Mesa's 9-dword count-buffer form.
   The patch emits one DRAW_(INDEX_)INDIRECT per draw on GFX7 and disables
   drawIndirectCount extensions for this target.
4. **Pipeline statistics** — retail ME does not toggle
   COMPUTE_PIPELINESTAT_ENABLE on PIPELINESTAT_START/STOP. The patch writes the
   register from the shared barrier path so compute invocation counts work.

The patch lives in the shared Mesa command-buffer code, so RADV, radeonsi and
OpenGL must all use the same retail fix set. Do not patch one DLL in isolation.

## UVD is a separate firmware path

The eight PS4F images are PFP, ME, CE, MEC, MEC2, RLC, SDMA and SDMA1. The
upstream UVD implementation separately reads `liverpool_refresh_uvd.bin` from
the driver directory and validates its firmware header before loading it.
Therefore PS4F does not prove UVD firmware is present or UVD is usable. Keep
UVD disabled until its local firmware availability, parser, engine startup,
decode jobs and reset path are independently validated. No UVD firmware belongs
in CI or published artifacts.

## Port sequence after KMD is stable

1. Pin the exact Mesa source commit and upstream `umd/retail/patches` revision.
2. Port the retail CP compatibility patch as a reproducible patch, with
   before/after tests for packet lengths and register masks.
3. Build RADV first (ACO path); verify ICD registration, device enumeration,
   shader compile, draw, fence completion and reset.
4. Build radeonsi/D3D10-11 and the D3D11.1 hosted shell only after RADV's
   winsys/memory contract is stable.
5. Build D3D12/vkd3d-proton and OpenGL as separate feature slices.
6. Add per-API tests that distinguish hardware rendering from software
   fallback. Report exact feature levels and disabled extensions.
7. Audit UVD separately; do not imply H.264 decode works because the KMD has
   UVD source files.

## Guardrails

- Keep the default retail startup at display-only until stage 1 passes on the
  physical Slim. UMD installation must not arm the full WDDM table by itself.
- Preserve Basic Display fallback and the upstream boot-loop guard.
- Do not use development-kit microcode. Use only legitimate retail firmware
  from the user's own console, locally; never upload it to GitHub or CI.
- Preserve Mesa, DXVK, vkd3d-proton, PolyForm Noncommercial and all other
  upstream notices and license terms.
