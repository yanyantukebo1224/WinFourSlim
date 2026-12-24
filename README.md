<div align="center">

<img src="images/winfour-banner.jpg" alt="winFour" width="100%">

<h1>winFour</h1>

<img src="https://img.shields.io/badge/platform-PS4-003791?logo=playstation&logoColor=white" alt="Platform: PS4">
<a href="https://github.com/blue0x1/winFour/releases"><img src="https://img.shields.io/github/v/release/blue0x1/winFour?label=release" alt="Release"></a>
<a href="https://github.com/blue0x1/winFour/releases"><img src="https://img.shields.io/github/downloads/blue0x1/winFour/total?label=downloads" alt="Downloads"></a>
<a href="https://github.com/blue0x1/winFour/stargazers"><img src="https://img.shields.io/github/stars/blue0x1/winFour?style=flat&label=stars" alt="Stars"></a>

Real Windows 10 running directly on a jailbroken PS4's hardware: <b>not an emulator, not a VM</b>.<br>
Started from <a href="https://github.com/blue0x1/ps4-multiboot">PS4 Multiboot</a>. It gets HDMI sound and 8 CPU cores, and installs by itself. The AMD GPU driver is a work in progress (off by default).<br>
<b>Experimental:</b> expect bugs, and keep a backup of anything important.

</div>

## How it works

1. **Multiboot starts Linux**, which prepares Windows' disk and boot files and, on a PS4 Pro, patches your AMD driver (installed, but off by default).
2. **Linux hands the PS4 to a small hypervisor and UEFI**, which start Windows like on a PC.
3. **The hypervisor only fills in what the PS4 lacks** (ACPI, a clock, a disk controller). The CPU, GPU, RAM and USB are the real hardware.

**Not emulation:** the PS4's CPU is x86-64 like a PC's, so Windows runs on it directly at full speed.

## Download

Put these files in `/user/home/` on the PS4 (over FTP):

| File | Name in `/user/home/` | From |
|---|---|---|
| winFour | `windows-ps4-rootfs.tar.xz` (keep this exact name) | [Releases](https://github.com/blue0x1/winFour/releases) |
| Windows 10 22H2 x64 ISO, **English (United States)** | any name ending in `.iso`, e.g. `Win10_22H2_English_x64.iso` | [Microsoft](https://www.microsoft.com/software-download/windows10) |
| AMD driver, Adrenalin 22.6.1 (optional, only for the experimental AMD driver) | `radeon-software-adrenalin-2020-22.6.1-win10-win11-64bit-legacyasics-june23-2022-legacy.exe` | [AMD release notes](https://www.amd.com/en/resources/support-articles/release-notes/RN-RAD-WIN-22-6-1-LEGACY.html) (click the download link there) |

- **ISO:** English (United States) only; other languages stop Setup (OOBELOCAL). Add your language in Windows later.
- **AMD file:** exactly 485,776,184 bytes; don't run or unpack it.
- **Also:** Multiboot v1.5.0-beta.10+, 55 GB free, USB keyboard and mouse.

## Install

1. Copy the files to `/user/home/` on the PS4 over FTP.
2. Start Multiboot, choose **Windows** and pick the disk size. Setup runs by itself (small squares on the right are normal).
3. **Each time Windows restarts, the PS4 goes back to its home screen:** send the payload again and choose **Windows**.
4. At the first desktop, wait about 6 minutes, then restart. Now it has 8 cores.

User **Player**, no password. To start over, delete `windows-disk.img` and `windows-ps4.img`.

## Status: experimental

Works: the desktop (Microsoft basic display driver), HDMI sound, 8 cores, USB keyboard, mouse, storage and WiFi dongles.

**AMD GPU driver: work in progress.** Since v1.0.2 it is **off by default**, because with it some PS4 Pros go black after the Windows logo. Windows uses Microsoft's basic display driver instead: the desktop, apps and video work, and 3D runs on the CPU. We're working on the AMD driver now. To try it anyway, put an empty `windows-amd-on.txt` in `/user/home/` (fat and Slim PS4s also need `windows-amd-test.txt`). If the screen goes black, delete it again and start Windows once more.

### Supported PS4s

| PS4 | Southbridge | Status |
|---|---|---|
| Pro CUH-70xx / 71xx | Belize | Works, basic display driver (AMD driver experimental, off by default) |
| Pro CUH-72xx, Slim CUH-21xx / 22xx | Baikal | Supported since v1.0.1, basic display driver (AMD driver experimental, off by default) |
| Slim CUH-20xx | Belize | Should work, basic display driver (few reports yet) |
| Fat CUH-10xx / 11xx | Aeolia | Not supported: its CPU has no AMD-V, which winFour's hypervisor needs ([#7](https://github.com/blue0x1/winFour/issues/7)) |

Not yet:
- **The AMD GPU driver on by default** (work in progress, see above).
- **PS4 WiFi and Bluetooth.** Use a USB WiFi dongle (RT5370 works).

## Building

1. `./build-upl.sh`: the UEFI firmware. The first run downloads EDK2 and applies our PS4 changes (`patches/edk2-ps4.patch`). Needs git, python3, gcc, nasm and iasl (acpica-tools).
2. `./make-distro.sh`: `out/windows-ps4-rootfs.tar.xz` (needs gcc, nasm, 7-Zip, busybox-static, xz).

## Credits

By Chokri Hammedi ([blue0x1](https://github.com/blue0x1)).

## Support the project

If winFour is useful to you, you can support the project with Bitcoin:

BTC: `bc1qurykr6wjwsajpatrsyhmvutz3xy526jumncm4l`

## License

GPL-2.0 (see [LICENSE](LICENSE)). The EDK2 changes in `patches/` stay under EDK2's BSD-2-Clause-Patent license, and the ReactOS/Microsoft headers in `gpu-driver/inc/` under theirs.


## Experimental PS4 GPU firmware handoff (PS4F)

The Slim GPU work now has an optional, fail-closed firmware handoff path. The
normal boot path is unchanged: if no local firmware store is supplied, UEFI
does not publish PS4F and Windows keeps the existing display-only fallback.

To prepare a store on a separate Linux/macOS/Windows machine with Python 3:

1. Place the eight matching **retail firmware files from your own console** in
   one directory. The files must be named exactly `liverpool_pfp.bin`, `liverpool_me.bin`,
   `liverpool_ce.bin`, `liverpool_mec.bin`, `liverpool_mec2.bin`,
   `liverpool_rlc.bin`, `liverpool_sdma.bin`, and `liverpool_sdma1.bin`.
   This packer targets the Slim/Liverpool path; do not substitute Gladius/Pro files.
2. Run:
   ```sh
   python3 loader/pack-gpu-fw.py --directory /path/to/amdgpu --output windows-gpu-fw.store
   ```
3. Copy `windows-gpu-fw.store` to `/user/home/` on the PS4.

The Linux startup checks for `/user/home/windows-gpu-fw.store`. When present,
the loader validates the PS4GPUFW header, all eight entries, bounds, alignment
and overlap, then places it in a dedicated reserved crash-kernel region and
adds the PS4_GPU_FW_HOB. The UEFI DXE module validates it again before
publishing the `PS4F` ACPI table. If absent or invalid, the handoff is refused
and the existing display-only path remains available.

**Firmware is never included in this repository, CI, build cache, release
artifacts, or logs.** The packer does not download firmware. Do not use
development-kit microcode. This experimental path has not yet been validated
on a physical PS4 Slim; PS4F publication alone does not enable GCN register
writes or 3D acceleration.


### Building the EDK2 kernel driver

The separate [**PS4 GPU — EDK2 kernel-only build**](https://github.com/yanyantukebo1224/WinFourSlim/actions/workflows/gpu-edk2-kernel.yml) workflow builds only the
pinned Liverpool `ps4gpu.sys` kernel driver. It does not build the Windows
image, rootfs, UEFI payload, or user-mode drivers, and it does not download or
package firmware. It is a manual workflow because its WDK/SDK setup requires
the operator to review and confirm Microsoft's package terms before the
workflow proceeds. The resulting source-derived driver remains subject to the
upstream PolyForm Noncommercial License and required notices.

The latest firmware-free PS4F-enabled Universal Payload build succeeded at
[GitHub Actions run 51522935191](https://github.com/yanyantukebo1224/WinFourSlim/actions/runs/51522935191)
(artifact: `universal-payload-ps4f`, artifact ID `17741723444`, 14-day retention).
This build includes the DXE check that requires the entire page-aligned PS4F store
range to be covered by an `EfiReservedMemoryType` allocation HOB. Artifact SHA-256:
`a01e1fc60a5150339411b53f52a439b63c6f92ebf4e8872e4de0b384c75e38ed`.
