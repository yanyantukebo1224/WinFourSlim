#!/usr/bin/env python3
"""Install the PS4F DXE module into a pinned EDK2 checkout, idempotently."""
import pathlib
import shutil
import sys

repo = pathlib.Path(__file__).resolve().parents[1]
edk2 = pathlib.Path(sys.argv[1]).resolve()
source = repo / "uefi" / "Ps4GpuFwAcpiDxe"
target = edk2 / "Ps4GpuFwAcpiDxe"
if not (edk2 / "UefiPayloadPkg/UefiPayloadPkg.dsc").is_file():
    raise SystemExit(f"not an EDK2 checkout: {edk2}")
if target.exists():
    shutil.rmtree(target)
shutil.copytree(source, target)

dsc = edk2 / "UefiPayloadPkg/UefiPayloadPkg.dsc"
fdf = edk2 / "UefiPayloadPkg/UefiPayloadPkg.fdf"
for path, anchor, line in [
    (dsc, "  MdeModulePkg/Universal/Acpi/AcpiTableDxe/AcpiTableDxe.inf",
     "  Ps4GpuFwAcpiDxe/Ps4GpuFwAcpiDxe.inf"),
    (fdf, "INF MdeModulePkg/Universal/Acpi/AcpiTableDxe/AcpiTableDxe.inf",
     "INF Ps4GpuFwAcpiDxe/Ps4GpuFwAcpiDxe.inf"),
]:
    text = path.read_text()
    if line not in text:
        if anchor not in text:
            raise SystemExit(f"expected insertion anchor missing in {path}")
        text = text.replace(anchor, anchor + "\n" + line, 1)
        path.write_text(text)
print("PS4F DXE module integrated into UefiPayloadPkg DSC/FDF")
