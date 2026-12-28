# Building the published firmware

`BlueSCSI_Pico_2_DaynaPORT.bin` / `.uf2` in [`dist/daynaport/`](../../dist/daynaport/), build `replug7`
(.bin md5 `e3c6065bab535bef5588fa6b01273d93`, .uf2 md5 `474be419a50e9ad4c5a9571be928f156`), FW Version
`2026.08.18-dev Dec 27 2026 23:48:48 build replug7`.

A clean rebuild from this page was not tried. The patch steps were: on a scratch clone they give source identical to
the build tree's commit `681a66df` (2026-12-28). The three TinyUSB patches likewise give the four source files the
build used. The facts below were read from the build folder and the toolchain on 2026-12-28.

## Sources

| Part | Version | Commit |
|---|---|---|
| [BlueSCSI-v2](https://github.com/BlueSCSI/BlueSCSI-v2) `main` | - | `14cf34983dd6ab69b11b1d90c0b392ba9c3c6720` |
| [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464), merged in | - | `22c061d27c42d7abe39dd623b0690f4cabe60c64` |
| [pico-sdk-internal](https://github.com/bluescsi/pico-sdk-internal) | 2.2.0, tag `v2.2.0-UltraSupport-rel2` | `220e452e9a49e54fa7eb4ac713b53592fe874152` |
| SDK submodule `lib/btstack` | v1.6.2-1 | `501e6d2b86e6c92bfb9c390bcf55709938e25ac1` |
| SDK submodule `lib/cyw43-driver` | v1.1.0 | `dd7568229f3bf7a37737b9e1ef250c26efe75b23` |
| SDK submodule `lib/lwip` | 2.2.1 | `77dcd25a72509eb83f72b033d219b1d40cd8eb95` |
| [TinyUSB](https://github.com/hathach/tinyusb) (instead of the SDK's) | 0.21.0 | `dae3f9a366bfcddbf9dcf1b48d7500286a849539` |
| [BlueSCSI/SdFat](https://github.com/BlueSCSI/SdFat), fetched by CMake from branch `bluescsi-fastseek` | - | `688c9e17e80214bf55d52bf33bfcb52d75d833a9` |
| [BlueSCSI/CUEParser](https://github.com/BlueSCSI/CUEParser), fetched by CMake | pinned | `8c765596f1f8771c1b66d3063d13e33b0efab896` |
| [pico-extras](https://github.com/raspberrypi/pico-extras) (`PICO_EXTRAS_PATH`) | `sdk-2.2.0` | `82409a94de00802105c84e5c06f333114bb8b316` |

BearSSL 0.6, minIni, ZipParser and SCSI2SD are in the BlueSCSI tree.

## Tools

Arm GNU Toolchain 14.3.Rel1 (`arm-none-eabi-gcc` 14.3.1 20250623), CMake 4.4.0, Ninja 1.12.1, picotool 2.1.1,
on Windows.

## Patches

Clone with `core.autocrlf=false`, here and in this repository: with CRLF line endings the merge resolution does not
apply.

BlueSCSI, on `14cf3498`:

1. `git am 0001-*.patch ... 0009-*.patch`
2. `git merge 22c061d2`, then `git apply merge-464-resolution.patch`, `git add` and commit.
3. `git am` for `0010` to `0095`, in number order.

TinyUSB, on a clean clone of tag `0.21.0`, `git apply` in this order:

1. `tinyusb-0.21-rp2-all-2026-12-14.patch` (holds the other `tinyusb-0.21-*` patches dated up to 12-14)
2. `tinyusb-0.21-rp2-bounded-stop.patch`
3. `tinyusb-0.21-config-reread-and-lock.patch`

`tinyusb-hub-descriptor-wvalue.patch` and `tinyusb-defer-attach-while-control-busy.patch` are not in that tree.

## Configure and build

`PICO_SDK_PATH` and `PICO_EXTRAS_PATH` set to the two clones.

```
cmake -S <BlueSCSI> -B <build> -G Ninja -DPICO_BOARD=pico2_w -DBLUESCSI_TARGET=Pico_2_DaynaPORT \
  -DCMAKE_BUILD_TYPE=Release -DBLUESCSI_USB_HOST=ON -DBLUESCSI_BT=ON -DBLUESCSI_COLD_IN_FLASH=ON \
  -DBLUESCSI_SCSI_TIMING=ON -DBLUESCSI_BUILD_NAME=replug7 -DPICO_TINYUSB_PATH=<tinyusb>
cmake --build <build> --parallel
```

`BLUESCSI_USB_DEBUG` is off. The options are those in the build folder's `CMakeCache.txt` on 2026-12-28, after later
builds in the same folder; `replug7` kept no copy of its own. The build used here also passed `-Dpicotool_DIR` and
`-Dpioasm_DIR` for prebuilt tools. The version line carries the build time, so a rebuild does not match byte for byte.
[`tools/bluescsi/fw_build.ps1`](../../tools/bluescsi/fw_build.ps1) rebuilds an already configured folder.
