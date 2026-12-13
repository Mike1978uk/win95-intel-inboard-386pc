# BlueSCSI extras: internet clock and HTTPS proxy

Two firmware additions for a BlueSCSI v2 on a Raspberry Pi Pico 2 W, with Wi-Fi joined. Neither needs
our network driver; both work with any host that can send a SCSI command (the proxy also needs a
network path to the board, which our DaynaPORT driver gives). Overview and the rest of the BlueSCSI
work: [`features/bluescsi.md`](../features/bluescsi.md).

**Status:** Preview. Tested on the project's IBM 5160 with a Trantor T130B and Windows 95, 2026-12-07.
Nothing else was tried: other boards, other SCSI cards, other PCs.

## What you need

- A BlueSCSI v2 on a Pico 2 W, Wi-Fi credentials in `bluescsi.ini`.
- The firmware build `BlueSCSI_Pico_2_DaynaPORT_proxy.bin` (patches 0001-0020), see
  [Install the firmware](#install-the-firmware).
- `EnableToolbox = 1` and `ToolBoxSharedDir = /` in `bluescsi.ini` ([template](../bluescsi/sdcard/bluescsi.ini)).
- On Windows 9x: [`TBGET.EXE`](../dist/tbget/README.md) and `WNASPI32.DLL` in `SYSTEM`.

`TBGET <host adapter> <target> ...` below uses `1 5`: host adapter 1, SCSI ID 5, as on our machine.
Use your own numbers (`TBGET 1 5` with no option lists the SD card's files).

## 1. Internet clock for the host

**What it is.** The Pico has no battery clock. Once Wi-Fi joins it asks `pool.ntp.org` (SNTP), about
25 s after power-up, and again daily. The host reads the result with a Toolbox command. A PC with no
clock chip can set its clock from the BlueSCSI at every boot. Firmware patch
[`0019`](../bluescsi/firmware/0019-Fetch-internet-time-and-offer-it-to-the-host.patch), independent of
the proxy.

**Install.** Flash the firmware (below). Put `TBGET.EXE` and `WNASPI32.DLL` where the PC finds them.

**Use.**

```
TBGET 1 5 -time        print the time
TBGET 1 5 -settime     print it, then set the Windows clock
```

To set the clock at each boot, put `TBGET 1 5 -settime` in the Startup group, or add a string value
under `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\Run` (for example
`BSTIME` = `C:\TBGET.EXE 1 5 -settime`). The first minute after power-up it reports the time as not
known yet; `-time` and `-settime` wait up to two minutes for it.

**For other hosts.** Vendor command DDh, 10-byte CDB, bytes 1-4 = `TIME`. It returns 16 bytes:

| Bytes | Meaning |
|---|---|
| 0-7 | Unix seconds, UTC, big-endian |
| 8 | Bit 0 set = time is valid; clear = not fetched yet |
| 12-15 | Seconds since the last fetch, big-endian |

**Limits.** Needs Wi-Fi and a reachable `pool.ntp.org`. UTC only; Windows applies the time zone. The
clock is held in RAM, so it is lost at power-off and fetched again.

**If the PC reaches the internet itself.** [`TIMESYNC.EXE`](../dist/timesync/README.md) sets the
Windows clock from SNTP over the PC's own network and can store it in a battery clock chip. Use it
when the machine has one; use `TBGET -settime` when it does not.

## 2. HTTP and HTTPS proxy on the Pico

**What it is.** The Pico answers at a private address, `172.31.86.1`, port 8080, and fetches web
pages for the host, including `https://`. The host sends plain HTTP; TLS 1.2 (BearSSL) runs on the
Pico, so no ciphertext crosses the SCSI bus. Patches
[`0016`](../bluescsi/firmware/0016-Answer-the-5160-at-a-proxy-address-with-lwIP.patch),
[`0018`](../bluescsi/firmware/0018-Add-a-plain-HTTP-proxy-on-the-proxy-address.patch),
[`0020`](../bluescsi/firmware/0020-Fetch-https-pages-through-the-proxy.patch). Design:
[`docs/browser_design_2026_12_06.md`](browser_design_2026_12_06.md).

**What it needs.**

- The BlueSCSI is the host's network adapter (DaynaPORT driver, Wi-Fi joined). The proxy shares the
  host's IP address and sends from TCP ports 49152 and up.
- For `https://`: `cacerts.pem` in the SD card root, and the clock set (section 1).

**Install.**

1. Flash the firmware (below).
2. Copy [`bluescsi/firmware/cacerts.pem`](../bluescsi/firmware/cacerts.pem) (33 root certificates) to
   the SD root. From Windows 9x:
   ```
   TBGET 1 5 -put C:\CACERTS.PEM cacerts.pem
   TBGET 1 5 -reboot
   ```
   The reboot makes the board read the file.
3. Check the host's network works; `ping 172.31.86.1` should answer.

**Use.**

- In any client that takes a URL, prefix the target:
  `http://172.31.86.1:8080/http://example.com/` and `http://172.31.86.1:8080/https://example.com/`.
- Or set a browser's HTTP proxy to `172.31.86.1`, port `8080`, for `http://` addresses.

**Errors.**

| Reply | Cause |
|---|---|
| 503 "clock not set" | The time is not known yet; wait about a minute after power-up |
| 502 | The certificate failed: expired, wrong host or not signed by a root in `cacerts.pem` |
| 501 | The client sent CONNECT (see limits) |

**Limits.**

- A browser told to use the proxy and typing `https://` sends CONNECT, which returns 501. Use the URL
  prefix form for secure sites.
- Two secure connections at once (24 KB of RAM each). HTTP/1.0, one request per connection.
- Pages come back unchanged: no stripping of scripts, no image conversion. Heavy pages are heavy.
- Do not name a file on the SD root with a prefix the firmware reads as an image type (`hd`, `cd`, `fd`,
  `mo`, `re`, `tp`, `zp`, `pr`, `ne`, `am`, `tls`) unless it is an image. `.pem` files are exempt in this firmware.
- Tested with `google.com`, `example.com`, `github.com`, `vogons.org`, `bbc.co.uk` (885 KB in 13 s);
  expired, wrong-host and self-signed certificates were refused. Not tested: IE with its proxy setting
  (only the URL prefix form was); Windows 95's own port range against 49152 and up; Wikipedia.

## Install the firmware

Patch order, upstream base and the prebuilt image:
[`bluescsi/firmware/README.md`](../bluescsi/firmware/README.md). The image is
[`BlueSCSI_Pico_2_DaynaPORT_proxy.bin`](../bluescsi/firmware/BlueSCSI_Pico_2_DaynaPORT_proxy.bin)
(patches 0001-0020); its checksum is in
[`SHA256SUMS`](../bluescsi/firmware/SHA256SUMS). Check it before use.

The `.uf2` and `.bin` in `dist/daynaport/` carry patches 0001-0015 only and have neither feature.

Two ways to flash:

- **USB (BOOTSEL):** needs a `.uf2`; none is built for 0001-0020. Build one from the patches.
- **From the host, over SCSI:** with the Toolbox enabled, put the `.bin` on the SD card, read it back
  and compare, then reboot the board; the bootloader flashes it. Our script
  [`tools/bs_flash.ps1`](../tools/bs_flash.ps1) does this through the V9x remote agent (it assumes our
  paths and agent host; read it before use) and refuses to reboot if the read-back differs. By hand:
  ```
  TBGET 1 5 -put C:\FW.BIN BlueSCSI_Pico_2_DaynaPORT_x.bin
  TBGET 1 5 -reboot
  ```
  The Toolbox keeps 31 characters of the name: a longer one loses its `.bin` and is never flashed, so keep it
  short. Delete the old image before each put (`bs_flash.ps1` does); a put that stops on an SD write error
  leaves a short file and the read-back check refuses the restart. Tell builds apart by the "FW Version" line in
  `log.txt`, not the file name.
  About 60 s to put 800 KB. `log.txt` on the SD card shows "Firmware update successful!"
  ([`dist/daynaport/README.md`](../dist/daynaport/README.md)).
