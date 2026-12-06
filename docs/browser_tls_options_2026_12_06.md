# Browser and TLS options for the Inboard 386/PC, 2026-12-06

Desk study from web pages read today; nothing built or run. Context: [bluescsi_tls_review_2026_12_06.md](bluescsi_tls_review_2026_12_06.md).
Page fetches were summarised by a small model, so file names and claims marked "unconfirmed" need a look at the source before relying on them.

## 1. jhhoward and MicroWeb

Profile: https://github.com/jhhoward (41 repos). Relevant ones:

| Repo | What | URL |
|---|---|---|
| MicroWeb | 16-bit DOS web browser, 8088 class | https://github.com/jhhoward/MicroWeb |
| HTSGET | mTCP HTGET fork with HTTPS; folder `wolfssl` (library not stated on the page) | https://github.com/jhhoward/HTSGET |
| Faux86, WolfensteinCGA, SCI drivers, Vidsync | not network related | profile page |

MicroWeb facts (README and source, https://github.com/jhhoward/MicroWeb):

| Item | Finding |
|---|---|
| Target | DOS, 16-bit real mode, 8088 upward. No Win16/Win32 build listed |
| Toolchain | OpenWatcom 1.9 C++, `wmake`, `project/DOS`; README says builds on Windows only |
| Licence | GPL-2.0 (COPYING.md) |
| Network | mTCP library, needs a DOS packet driver; also serial via EtherSLIP |
| HTTPS | None. `HTTPRequest::Open()` sets `UnsupportedHTTPS` for `https://`; an off-host https redirect is rewritten to http. Workarounds: `HTTP_PROXY` env var (e.g. retro-proxy) or FrogFind (linked on an https redirect) |
| Features | GIF only (PNG/JPEG sizes read for layout); no CSS, no JavaScript; many video modes incl. CGA/EGA/VGA/Hercules/VESA |
| Memory | Real mode, 640K recommended; XMS or EMS for heavier pages (`src/DOS/XMS.cpp`, `EMS.cpp`); experimental `-useswap` disk swap |
| Release | v2.1, 2026-03-12 (GitHub releases API). Latest commit 2026-06-30, "Moved linear allocator code to its own cpp file" |

Where TLS would go:

- `src/HTTP.cpp`: class `HTTPRequest`, non-blocking state machine in `Update()` (DNS, `OpeningSocket`, `ConnectingSocket`, `SendHeaders`, `ReceiveHeaderResponse`, `ReadData` with chunked support). It talks only to `Platform::network->CreateSocket()` and the socket's `Connect/Send/Receive/IsClosed/Close`.
- `src/DOS/DOSNet.cpp/.h`: `DOSNetworkDriver` and `DOSTCPSocket : NetworkTCPSocket`. All mTCP calls (`TcpSocket`, `Utils::initStack`, `Tcp::drivePackets`) are confined here (base-class names inferred; `DOSNet.h` not read).
- Cleanest insertion: a `DOSTLSSocket` deriving `NetworkTCPSocket` that wraps a `DOSTCPSocket` and the SCSI shuffle loop (STATUS, READ_CIPHER to TCP, TCP to WRITE_CIPHER, READ_PLAIN, WRITE_PLAIN). Then drop the `UnsupportedHTTPS` checks in `HTTP.cpp` and pass the hostname through to INIT.
- mTCP is still needed: the TLS device does no TCP, the host does.
- Alternative with no offload: HTSGET shows wolfSSL linked into an mTCP DOS program. A 486 at 83 MHz may do the crypto itself, but RAM in real mode and the handshake time are unknown. Not measured; not found in the page.

## 2. MicroWeb inside a Win95 DOS box

Not found as a documented, working setup. Leads only:

- A Vogons poster reports running packet-driver DOS programs including mTCP from Win95 DOS prompts by loading the driver in AUTOEXEC.BAT, no shim (search result, https://www.vogons.org/viewtopic.php?p=260890, unconfirmed which post). That implies the driver, not Win95, owns the NIC, which is incompatible with Win95 owning it through NDIS.
- WINPKT is the classic shim for packet drivers under Windows 3.x; it needs a real driver on one interrupt and exposes a virtual one (https://discmaster.textfiles.com/view/19737/kermit.zip/archives/msk314.pkz/NETWORKS/WINPKT.DOC). It does not allow several TCP/IP apps at once.
- NDIS3PK2 (an NDIS-to-packet-driver shim) turned up in the same search (https://discmaster.textfiles.com/view/7505/ftp.wwiv.com.zip/ftp.wwiv.com/pub/PPPBCKP/NDIS3PK2.ZIP/README). Not read; Win95 suitability unknown.
- Win95 hosts our NDIS driver DAYNANET; a second consumer of the same SCSI TLS device from a DOS box would also need a VxD or ASPI path. Not found anywhere.
- Realistic route today: boot to DOS (Win95 "MS-DOS mode" or a separate boot menu entry), packet driver over the T130B, MicroWeb with mTCP. No Windows.

## 3. Alternatives

| Browser | Win95/DOS? | Licence | TLS | Swap effort |
|---|---|---|---|---|
| Arachne 1.97 (DOS, 16-bit) | DOS; needs 500 KB base, 1 MB XMS/EMS (https://en.wikipedia.org/wiki/Arachne_(web_browser)) | GPL-2.0 (https://sourceforge.net/projects/arachne-browser/) | None found | Higher than MicroWeb: older codebase, own TCP stacks; no evidence of a clean socket layer |
| Dillo 3.1+ | Unix-like only; Dillo-Win32 defunct, continued as D+ from 3.0p9 (https://en.wikipedia.org/wiki/Dillo) | GPL-3 (unconfirmed) | Mbed TLS (https://tech.slashdot.org/story/24/05/11/1348216) | Not a Win95 target; 3.x needs FLTK and a modern toolchain |
| Links 2.1 | Win9x build listed as v2.1 (https://www.vogons.org/viewtopic.php?p=728157) | GPL | None noted | Unknown; not checked |
| NetSurf | Nothing found for Win95 | GPL-2 (unconfirmed) | OpenSSL/GnuTLS | Not found |
| Off By One 3.5d | Win9x era, last reviewed 2014 (https://www.softpedia.com/get/Internet/Browsers/Off-By-One-Browser.shtml) | Freeware, closed source (licence not stated on page) | None | Closed source: not possible |
| Opera 10.70 build 3488 | Win95, TLS 1.2 reported working (https://www.vogons.org/viewtopic.php?p=730607) | Proprietary | Built-in | No swap needed, but a heavy 32-bit browser for a 640 KB-plus-extended 5160; not tested here |
| RetroZilla TLS1.2 (roytam1) | Win95 listed as alternate (same Vogons list) | MPL | Built-in | Same weight concern |

None of these has a pluggable offload layer. MicroWeb is the only one where the socket layer is a small named interface.

## 4. Proxies on Win95 itself

None found that run on Win95 with TLS. Found, all on a modern PC:

| Proxy | Runs on | Pluggable TLS? | URL |
|---|---|---|---|
| WebOne | modern PC (.NET) | Not stated | https://github.com/atauenis/webone |
| macproxy | Python/Flask, modern PC; strips scripts and CSS | Uses Python Requests; swap needs code change | https://github.com/rdmark/macproxy/ |
| windows98-ie-proxy | Python/Flask, modern PC, GPL-3; rewrites HTML so assets also load through it | Requests library | https://github.com/snacsnoc/windows98-ie-proxy |
| dehttps-proxy.py (Apple II) | Python | Python ssl | https://git.applefritter.com/Apple-2-SW/ProDOS-Utils/src/branch/master/README-https-gateway.md |
| VintageHive | modern PC | not checked | https://github.com/FoxCouncil/VintageHive |
| stunnel | Windows, 2000 and up | OpenSSL; client-mode wrap of plain TCP | https://www.stunnel.org/pipermail/stunnel-users/2018-December/006194.html |

A Vogons user says a Windows proxy on MSFN runs only on 2000 and up (https://www.vogons.org/viewtopic.php?p=730540). The reason a Win95 proxy is missing is plausible but unsourced: BearSSL or similar would be needed, plus a Win32 build for Win95.

## 5. Recommendation

1. Modify MicroWeb: add a `DOSTLSSocket` over the TLS device and mTCP, in DOS. It is GPL-2, already runs on 8088-class RAM, and its socket interface is small. Cost: a DOS packet driver over the T130B (not built) and drivers for opcode 0x1D from real mode.
2. A local proxy on Win95 is not available off the shelf and would be a new program anyway; a proxy on a modern PC works today but defeats "on the 5160" and costs the TLS device nothing to use.
3. TLS alone does not render modern pages: MicroWeb has no CSS or JavaScript. Simplifying proxies are macproxy, windows98-ie-proxy (rewrites HTML) and FrogFind (https://frogfind.com, linked by MicroWeb). WebOne also converts content per its overview. A bare TLS socket layer simplifies nothing.

## Not found

- Whether MicroWeb has a Win32 or Win16 build: none listed.
- A confirmed Win95 DOS-box packet driver arrangement that coexists with an NDIS NIC.
- HTSGET licence, TLS version, RAM use and measured handshake time.
- HTTPS or SSL support in Arachne 1.97.
- NetSurf or Links on Win95 with TLS; Off By One licence.
- Whether any listed proxy has a swappable TLS layer beyond its language's stock library.
- `DOSNet.h` contents and exact base-class names; MicroWeb memory use with a TLS socket added. The 16.7 KB BearSSL record buffer sits on the Pico, not the host; the host needs only its own shuffle buffers (Detritus reads 1 KB at a time).

## Owner's direction, 2026-12-06

Build a Windows browser on MicroWeb's core rather than port MicroWeb or run it in DOS: keep its parser, layout and
renderer, replace `src/DOS/` with a Win32 layer (GDI drawing at 800x600 on the Mach8, Winsock over DAYNANET, a TLS
socket over the BlueSCSI device). GPL-2.0 follows from MicroWeb. DOS networking (DP.COM with a LUN option) is still
needed for the DOS agent.
