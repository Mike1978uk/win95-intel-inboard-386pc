# Printing to the Epson ET-2850 through the Pico: desk study (2026-12-07)

Work list: #50 "Print to the Epson ET-2850 through the Pico". Network shape: [browser_design_2026_12_06.md](browser_design_2026_12_06.md).
Desk only. No device was contacted. "Not verified" means no source read here says it.

## Answer

- The ET-2850 takes AirPrint (IPP, TCP 631), raw port 9100 and LPR 515. Which raster formats IPP accepts is **not verified**.
- Nothing found confirms `image/pwg-raster` or `image/urf` on this model. One `ipptool` run on the owner's LAN settles it.
- Raw 9100 exists, but its language is probably Epson ESC/P-R (undocumented); use IPP instead.
- Win95 has no LPR or 9100 port monitor. Cheapest start: print to a file, send the file to the Pico, no new Win95 code.
- Nothing found breaks the plan. The unproven parts are the printer's formats and what the Win95 PCL driver emits.

## Measured on the owner's printer (2026-12-07)

mDNS `_ipp._tcp` and Get-Printer-Attributes over IPPS from the host PC, read-only. Printer 192.168.68.55,
firmware 05.16.XJ05Q2. This settles stage 1 of the recommended path.

| Attribute | Value |
|---|---|
| `document-format-supported` | octet-stream, `image/pwg-raster`, `image/urf`, `image/jpeg`, `application/vnd.epson.escpr` |
| PWG raster | 360x360 dpi only; `sgray_8`, `srgb_8` (no 1-bit) |
| URF | `RS360`, `W8`, `SRGB24` |
| `compression-supported` | none, gzip |
| Security | plain `ipp://` POST answers HTTP 426 Upgrade Required; `ipps://` works, TLS 1.2 (ECDHE-RSA-AES128-GCM) |
| Other | A4 default, duplex, colour and mono; IPP 1.0-2.0 |

Consequences:
- Build for IPP Everywhere / AirPrint, not this model (owner, 12-07): query Get-Printer-Attributes, then choose
  PWG raster or URF, resolution and colour space from the answer. Any AirPrint printer then works.
- The Pico needs TLS 1.2 to print (mbedTLS, shared with the browser proxy), unless the owner enables non-secure
  IPP in the printer's Web Config. Keep the printer secure.
- 360 dpi only: a 300/600 dpi PCL driver forces resampling on the Pico. Win95's in-box Epson Stylus drivers
  (ESC/P2 raster) are expected to print at 360 dpi in colour with run-length rows; not verified. Capture one on the
  bed next to the LaserJet.
- Row RAM at A4, 360 dpi, 2976 px: 8-bit grey 2.9 KB, sRGB 8.9 KB (computed).

## 1. What the printer accepts

| Claim | Source |
|---|---|
| ET-2850 supports AirPrint and Mopria (the review is of the ET-3850, a sibling model) | [rtings ET-3850 review](https://www.rtings.com/printer/reviews/epson/ecotank-et-3850), [Epson AU compatibility](https://epson.com.au/connect/wireless-printing-compatibility.asp) (reviewer/vendor lists, not a cert) |
| Ports: IPP/IPPS TCP 631 ("AirPrint data"), RAW TCP 9100, LPR TCP 515 | [Epson port FAQ, ET-2850U](https://epson.com/faq/SPT_C11CJ63204~faq-0000525-shared) |
| IPP can be switched off ("Enable IPP", "Allow Non-secure Communication"); same for RAW and LPR. Defaults not stated | [Epson Web Config protocol settings](https://files.support.epson.com/docid/cpd6/cpd64779/source/printers/source/administration/references/web_config_protocol_settings_printers.html) (generic printers page, not ET-2850) |
| Printer language ESC/P-R | retail spec listings, e.g. [Microcenter](https://Microcenter.Com/quickView/638665/epson-ecotank-et-2850-all-in-one) |
| IPP Everywhere requires IPP/2.0, DNS-SD, PWG Raster, and JPEG on colour printers | [PWG IPP Everywhere](https://pwg.org/ipp/everywhere.html) |

Did not contain:
- No `ipptool`, `avahi-browse` TXT or `lpinfo` dump for the ET-2850 was found. Searches of OpenMandriva, Manjaro and EndeavourOS threads, hackmd ipp-usb bug, OpenPrinting (404) gave none.
- The PWG certified-printer list page loaded empty; the ET-2850 is not confirmed certified.
- No source documents ESC/P-R.
- Manjaro thread ([link](https://forum.manjaro.org/t/not-installing-epson-et-2850-printer/164545)): the generic IPP Everywhere driver printed blank sheets on a USB ET-2850. Not a network test; note the risk.
- Fallback if IPP raster fails: Epson's open-source `epson-inkjet-printer-escpr` lists the ET-2850 (same thread). It is the ESC/P-R filter, a large port to a Pico.

Test (owner, 1 minute, the printer is not touched by us): `ipptool -tv ipp://<printer>/ipp/print get-printer-attributes.test`; read `document-format-supported`, `pwg-raster-document-resolution-supported`, `urf-supported`, `uri-security-supported`.

## 2. Win95 driver choice

Not verified: what the in-box HP drivers emit. No source found documents the Win95 HP PCL driver's compression mode.

| Option | Output | Pico work |
|---|---|---|
| HP LaserJet (PCL5) | mono raster, `ESC * b # M` mode 0-3 possible | decode rows; modes: 0 unencoded, 1 RLE, 2 TIFF/PackBits, 3 delta row ([HP PCL5 ref via manualslib](https://www.manualslib.com/manual/277365/Hp-Pcl-5.html?page=324)) |
| HP DeskJet 500C (PCL3) | colour raster | a Win95 driver for it exists ([README, third-party mirror](https://disks.mnetwork.dedyn.io/Folders/Windows%2095/DRIVERS/PRINTR/HP5XX/README.TXT)); colour escape sequences not found |
| Generic / Text Only | text | no graphics; useless except as a smoke test |
| PostScript | needs an interpreter | ruled out (judgement) |

- Win95's LaserJet driver offers a raster-versus-vector choice on the Graphics tab ([Win95 printers.txt](https://discmaster.textfiles.com/view/16744/Soft19.iso/win95-rc/win95_04.cab/printers.txt)). Pick raster: the Pico then sees only rows, and no vector or font commands.
- Mode 2 and 3 are the likely emitted modes (estimate, unverified). Decode mode 0-2 first; mode 3 (delta) needs the previous row, 1 row of RAM.
- Mono first. Colour (DeskJet PCL3 or Color LaserJet) is a later stage.
- Also needed: the PCL job wrapper (`ESC E`, `ESC & l # A` paper size, `ESC * t # R` resolution, `ESC * r 0 A`/`C`). The PCL5 manual is the source; the Win95 job's exact set is unmeasured.

Test: Win95 bed, print a test page to `FILE:`, hex-dump it, count `ESC * b #M` values. One run answers this.

## 3. PCL rows to PWG raster, streaming

From [PWG 5102.4-2012](https://ftp.pwg.org/pub/pwg/candidates/cs-ippraster10-20120420-5102.4.pdf) (read from the PDF):
- File = 4-byte sync "RaS2", then pages. Each page = 1796-byte header + bitmap, integers big-endian.
- Bitmap per line: 1 byte `repeat-1` (1-256 identical lines), then PackBits-like pixels: `count-1` + value for runs (1-128), `257-count` + values for literals (2-128). 1-bit pixels packed 8 per byte.
- Required colour spaces include sGray and sRGB, 1/8/16 bit ([same spec](https://ftp.pwg.org/pub/pwg/candidates/cs-ippraster10-20120420-5102.4.pdf), Table 12).
- Header field offsets: [Chromium encoder](https://chromium.googlesource.com/chromium/src/+/2ea4cd09beb47ca62bb96133aeb66494de766db2/components/pwg_encoder/pwg_encoder.cc): resolution 276/280, width 372, height 376, bits per pixel 388, bytes per line 392, colour space 400, colours 420. It caps literals at 128 because some decoders reject 129.

Streaming:
- Header holds Width and Height, so the page size is fixed before row 1: pad to the full page with white rows. No whole-page buffer needed.
- Emit every line with repeat count 1 (byte `0x00`): no look-ahead, slightly larger. Add row-repeat later if the bus or Wi-Fi shows it.
- IPP over HTTP: [RFC 8010](https://www.rfc-editor.org/rfc/rfc8010) says a server MUST support chunked requests. So the Pico can send the stream chunked, without a size.
- Risk: a CUPS list thread reports one HP printer that failed chunked Print-Job and worked with Content-Length ([thread](https://lists.cups.org/pipermail/cups/2015-July/072885.html)). Epson untested. Fallback: spool the encoded job to the SD card, then send with Content-Length.

RAM (estimate, not measured): A4 at 300 dpi = 2480 px wide. 1-bit row 310 B; 8-bit gray 2.5 KB; sRGB 7.4 KB. Two rows plus PackBits output plus a chunk buffer: under 32 KB mono, under 64 KB colour. Compares with the browser plan's 20-40 KB lwIP and 40-60 KB mbedTLS budgets.

Not read: whether the ET-2850 wants 300 or 600 dpi PWG, or `urf` instead. Apple URF has no public spec read here.

## 4. IPP client on the Pico

- Print-Job = HTTP POST, `Content-Type: application/ipp`, then a short binary attribute block (operation attributes, `document-format`, `printer-uri`, `requesting-user-name`), then the document data ([PWG IPP guide](https://pwg.org/ipp/ippguide.html)). Hand-built: under 200 bytes of constant header; write it in C on lwIP sockets. (estimate)
- Get-Printer-Attributes is worth adding once, to log `document-format-supported` and `printer-state` on the Pico.
- Libraries: none found for a microcontroller. PAPPL and CUPS libcups are POSIX/Windows ([PAPPL](https://github.com/michaelrsweet/pappl)); [ippsample](https://istopwg.github.io/ippsample) is a server for testing. [pyipp](https://pypi.org/project/pyipp/) and an [nmap Lua module](https://svn.nmap.org/nmap-exp/james/main/nselib/ipp.lua?p=29493) are readable encoders for reference.
- TLS: Epson offers "Allow Non-secure Communication" for IPP (settings page above). If left on, plain IPP on port 631 avoids mbedTLS here. Default and IPPS behaviour not verified; the mbedTLS work from the browser plan is the fallback.

## 5. Getting the job from the 5160 to the Pico

Win95 has no LPR and no standard 9100 port. Epson says Win95/98 do not support LPR printing ([Epson admin guide](https://support2.epson.net/manuals/english/page/epl_n2750/adm_g/SETW_2.HTM)). Vendors shipped add-ins: [ACITS LPR monitor](https://ftp.icm.edu.pl/packages/lprng/WINDOWS/acitsplr/ACITSLPR95.HTML), [IBM LPR](https://public.dhe.ibm.com/printers/products/netprt/lpr/readme.txt), [D-Link LPR](https://files.dlink.com.au/products/DP-101P+/REV_A/SetupGuides/DP-101P+_LPR.PDF). HP JetAdmin uses its own port, not raw 9100 (not verified for 9100).

| Path | New Win95 code | Pico work | Cost |
|---|---|---|---|
| A. Print to `FILE:`, then send the file: browser upload form on the Pico's proxy page, or `ftp.exe` to a Pico FTP port (in-box tool, not verified here) | none | HTTP upload or FTP receiver, then decoder | cheapest |
| B. Third-party LPR monitor (ACITS etc.) to a Pico LPD on 515 | none of ours; licence and Win95 behaviour of the add-in unchecked | LPD (RFC 1179) receiver | cheap, real printer queue |
| C. Our own Win95 port monitor to TCP 9100 | yes; Win95 monitors are 16-bit DLLs | raw receiver | dear |
| D. SMB printer share | none | needs an SMB server on a Pico; not researched | unknown |

- `COPY /B file LPT1` is the documented way to send a print file to a port; truncation without `/B` ([MS KB 158081](https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/158/081.HTM)). LPT1 is the real parallel port, not the Pico.
- Win95 "Print to file" is documented in [Win95 printing basics](https://technet.microsoft.com/en-us/library/cc751102) and the KB above.
- Proxy shape: the Pico already owns a private address and port range inside the DaynaPort path (browser design), so a print port on that address is the same mechanism.

## Recommended path

1. **Printer query** (owner, 1 min): run `ipptool` as above. Test: `document-format-supported` lists `image/pwg-raster` or `image/urf`. If neither, stop and re-plan (ESC/P-R filter).
2. **Win95 capture** (bed): print test page and a graphic to `FILE:` with HP LaserJet, raster mode. Test: hex-dump; list the compression modes, resolution and paper size sequences. Compare with the DeskJet 500C file.
3. **PC-side prototype**: a small program (PC, not Pico) turns that PCL file into PWG raster and posts it with Print-Job, chunked, to the printer. Test: a page prints. This proves the converter and the printer before any firmware.
4. **Pico, no Wi-Fi**: move the converter to the Pico; feed it the stored file from the SD card; write PWG to the SD card. Test: the PC reads it with a PWG viewer or CUPS `rastertopwg` reference output, byte match.
5. **Pico to printer**: send over plain IPP, chunked, then Content-Length if chunking fails. Test: page prints; log RAM at peak.
6. **Delivery path A** then **B**: HTTP upload or FTP of the `.prn` into the Pico; later LPD with an LPR monitor. Test: print from a Win95 app via the queue.
7. Colour, after mono works.

**Status 2026-12-10:** stage 5 is done, with the PCL to PWG conversion running on the card (firmware 0032-0034, [`bluescsi/firmware/`](../bluescsi/firmware/README.md)); a colour page printed from the 12-07 capture. Next is the Windows 95 side (stage 6): print without a manual step.

Stages 1-3 need no firmware. Stages 5-6 depend on the browser proxy's lwIP path (phase 1-2 of the browser plan).

## Open questions

- ET-2850 formats and resolutions (stage 1). Whether the printer is certified for IPP Everywhere.
- Is "Allow Non-secure Communication" on by default; does the printer require IPPS from a non-Apple client?
- Which compression modes the Win95 LaserJet and DeskJet drivers emit; whether a raster-only job is possible for text pages.
- Chunked Print-Job on this Epson.
- Page size and margins: Win95 paper size for A4 and the printer's unprintable edge.
- Licence of the ACITS, IBM or D-Link add-ins for repo use (path B).
- SMB server size on the Pico (path D).
- Wi-Fi: the Pico shares the 5160's MAC; the printer is on the LAN, so reaching it is ordinary outbound TCP from the proxy range.
