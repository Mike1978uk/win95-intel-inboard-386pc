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
| Target | DOS, 16-bit real mode, 8088 upward; also a Windows test build (`src/Windows/`, MSVC v142, not a Win95 target) |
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
- Realistic route today: boot to DOS (Win95 "MS-DOS mode" or a separate boot menu entry), packet driver over the T130B, MicroWeb with mTCP. On Windows, its `src/Windows/` test build is the starting point (see the comparison below).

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

## Detritus compared with MicroWeb

Desk study, 2026-12-06; nothing built or run. Sources read: Detritus file list and source on AmendHub, MicroWeb file tree and source on GitHub (raw files and tree API). Line counts for Detritus are AmendHub line anchors; MicroWeb sizes are bytes from the GitHub tree API (not lines).

MicroWeb has a Windows build. `src/Windows/` (WinVid, WinNet, WinInput, Platform; 26.9 KB) and `project/Windows/Windows.vcxproj` exist, last touched 2026-06-30 ("Fixed VESA video mode emulation in Windows build"), https://github.com/jhhoward/MicroWeb/tree/master/src/Windows. It is a test host for the DOS code, not a Win95 target (see below). Detritus is a classic Macintosh System 6 program, not DOS or Windows.

### Facts

| Item | Detritus | MicroWeb |
|---|---|---|
| Target | Classic Mac OS (System 6), 68k; window titled "cyberpal"; https://jcs.org/2026/11/25/detritus (video post, little text) | DOS real mode 8088+; also a Windows test build |
| Language, toolchain | C; Mac Toolbox; build files `detritus.π.r` (MPW/Think-style resource file). Compiler not stated | C++ (no STL), OpenWatcom 1.9 `wmake` for DOS; MSVC v142 project for Windows |
| Licence | Permissive ISC-style notice, "copyright 2021-2024 joshua stein", in the file headers read (html.c, http.c, browser.c, request.c). No LICENSE file in the 36-file listing | GPL-2.0 or later, header in each file; COPYING.md |
| Source size | about 12,800 lines in the 10 files counted: html_tree.c 3575, html_tokenize.c 2303, html_entities.c 2304, browser.c 1309, request.c 925, tcp.c 652, http.c 513, html.c 494, scsi.c 358, html_data.c 322. Others (gemini, gopher, finger, dnr, util, settings) not counted | `src/` about 600 KB: core 226 KB (Parser 31, Tags 19, Interface 19, App 17, Render 15, HTTP 13, Layout 8, Unicode.inc 29), Nodes 108, Image 89 (Jpeg 54, Gif 17), DOS 94, Draw 45, Windows 27, Memory 14 |
| Binary, memory | Not stated anywhere read. Page text kept in Mac memory handles | Not stated. Real-mode 640K; optional XMS/EMS; experimental disk swap (README) |
| HTML | Tokenizer and tree builder are written to the WHATWG HTML spec (the post links it); renderer html.c handles block tags, nested UL/OL, PRE, BR, TITLE, INPUT; no TABLE, FORM or SELECT handling in html.c | Own parser (Parser.cpp) and a node per tag (`src/Nodes/`, 32 files); layout and render are separate passes; tables and forms: not read, unconfirmed |
| CSS | None; only margin fields | None (README) |
| Images | None decoded; IMG becomes the text `[ img: alt ]`. `TVAppendBitMap` exists but no decoder | GIF rendered (README); PNG and JPEG sizes read for layout. `Jpeg.cpp` (54 KB, picojpeg-style) and `Png.cpp` (1.6 KB, signature only) are in the tree; whether JPEG is drawn: not confirmed |
| Fonts, output | Geneva and Monaco through QuickDraw TextEdit-style text view; output is a styled text stream, not a layout tree | Bitmap fonts from a `DataPack` asset file; draws into its own surfaces (1/2/4/8 bpp) |
| HTTP | Sends `GET ... HTTP/1.0`, `Connection: close`; reads to close. Redirects 301/302/307 (cap of 5 in browser.c). No chunked, no gzip, no cookies, `Content-Length` parsed but not used | `HTTP/1.1`; GET and POST; chunked decoding; `Location` redirects. No gzip or Cookie in HTTP.cpp (grep found none) |
| TLS | BlueSCSI device through `scsi.c`; `request_data_shuffle` in request.c (STATUS-driven; plain reads of 1024 bytes). Host does DNS and TCP (MacTCP) | None; `https://` is refused or rewritten; relies on a proxy or FrogFind |
| Modern sites | Not stated. HTTP/1.0 without compression is friendly to simple pages; no layout, so sites render as text. No proxy needed since it has TLS | Not stated beyond the README: HTTP only, so a simplifying proxy is required today |

### Platform split

MicroWeb is the cleaner one. `src/Platform.h` defines four abstract classes: `VideoDriver` (init, `DrawSurface*`, palette), `NetworkDriver` and `NetworkTCPSocket` (`Connect/Send/Receive/IsConnectComplete/IsClosed/Close`, `ResolveAddress`), `InputDriver` (mouse, keys), plus a static `Platform` holder. The core never touches mTCP; `src/DOS/DOSNet.cpp` (4.6 KB) is the whole socket implementation. `src/Windows/WinNet.cpp` (5.6 KB) is the Winsock one.

For a Win95 port, what is already there and what is not:

| Piece | State in MicroWeb's Windows build | Gap for Win95 on the 5160 |
|---|---|---|
| Video | `WinVid.cpp` makes a window and an 8-bit DIB with a 6x6x6 colour cube plus the 16 EGA colours, and the core draws into it | Resolution is hard-coded 640x480 (800x600 commented out). Blit method not read. The MSVC v142 project targets Windows 10 SDK; Win95 needs another compiler (MSVC 6, OpenWatcom, or MinGW) |
| Network | Winsock 2 with `getaddrinfo`, `ws2_32.lib` | Win95 has Winsock 1.1 unless the WS2 update is installed, and `getaddrinfo` is not in it (from general knowledge, not checked here). Use `gethostbyname` and `wsock32` instead |
| Input | `WinInput.cpp`, 4.5 KB | Not read |
| Files, assets | `DataPack` asset file | Not read |
| Memory | `src/Memory/` linear allocator and blocks | Real-mode paging tricks (XMS, EMS) are in `src/DOS/` and would simply not be built |

Detritus separates less: `request.c` mixes URL parsing, MacTCP calls (`_TCPCreate`, `_TCPRcv`), the event loop (`GetNextEvent`, Command-period) and the TLS shuffle in one file; `browser.c` is Toolbox throughout (windows, controls, handles, Standard File). Only `scsi.c`, the `request_data_shuffle` logic, `http.c`, `html*.c` and the URI code carry over, and `html.c` writes straight to the Mac text view through `browser_print`.

### Speed and memory techniques

| Technique | Detritus | MicroWeb |
|---|---|---|
| Streaming | Bytes go from socket to HTML tokenizer to text view as they arrive; page grows in a Mac handle | Non-blocking `HTTPRequest::Update()` state machine, parser fed per chunk, layout incremental (not read in detail) |
| Image decoding | None | Incremental GIF decoder (`ImageDecoder::Process(data, len)`), dithered to the surface palette (`paletteLUT`); XMS holds images |
| Paging | None; Mac handles | XMS, EMS, linear allocator, optional disk swap |
| Event yielding | Shuffle loop returns to the event loop when an event arrives | Platform `Update()` per frame |

### What to take from which

| Part | Take from | Why | New work (estimate) |
|---|---|---|---|
| TLS host loop (STATUS, READ_CIPHER, WRITE_CIPHER, READ_PLAIN, WRITE_PLAIN, CLOSE; INIT struct) | Detritus `scsi.c` (358 lines) and `request_data_shuffle` (about 130 lines) | Only existing host code for opcode 0x1D | Rewrite the SCSI transport for Win95: IOS/DAYNAIOS path to send CDBs, device lookup. Same logic, new transport; about 300 to 500 lines. Fix the signed `tlen` compare noted in the TLS review |
| TLS socket wrapper | New, as a `NetworkTCPSocket` subclass | `Platform.h` makes this one class | about 200 lines, plus Winsock TCP underneath |
| HTTP, chunked, redirects, POST | MicroWeb `HTTP.cpp` | Detritus does HTTP/1.0 only | Minor: pass hostname and scheme to the TLS socket; drop the `UnsupportedHTTPS` branch. Gzip and cookies new if wanted |
| Parser, layout, render, forms, tables | MicroWeb | Detritus's renderer has no layout, tables, forms or images | Little; check forms and tables coverage first |
| Images | MicroWeb GIF; JPEG if enabled (picojpeg-style) | Detritus has none; modern sites mostly serve JPEG and PNG | PNG decoder is new (inflate needed, or reuse a small one); JPEG scaling to 800x600 8-bit |
| Drawing, fonts, input | MicroWeb `src/Windows/` as a base | Already a Win32 window plus DIB | Resolution, Win95-safe calls, speed of the blit (all new on this card; Mach8 write cost is the known limit), larger fonts. About 1 to 2 KLOC changed |
| Sockets | MicroWeb `WinNet.cpp` as a base | Already Winsock | Back to Winsock 1.1 calls; about 100 lines changed |
| HTML5 tokenizer/tree builder | Detritus `html_tokenize.c`, `html_tree.c` (5,900 lines) | Spec-accurate on messy modern markup | Not needed first; MicroWeb's parser is smaller. Optional later if sloppy pages break it |
| Proxy fallback | FrogFind, WebOne, macproxy (earlier sections) | Cuts down JS and CSS-heavy pages | Configuration only |

Licence: Detritus's notice is ISC-style permissive (copyright and permission notice must stay in copies). Permissive code may be combined into GPL-2.0-or-later code; keep the notice in the borrowed files. The reverse is not possible, so the combined program is GPL-2.0 or later because of MicroWeb. No Detritus LICENSE file exists; the file headers are the only grant seen. Ask jcs to confirm if the code is redistributed in `dist/`.

Rough new-code total for the MicroWeb-based Win95 build: 1,000 to 2,000 lines of C or C++ (TLS transport and socket, Win95 video and network fixes, resolution and blit tuning), none of which touches the parser. That is a guess from the file sizes, not a measured figure.

### Recommendation

1. Base on MicroWeb's core and its existing `src/Windows/` layer: it already has a Win32 window, Winsock and a socket interface where TLS slots in; fix it for Win95 and 800x600.
2. Take only the TLS shuffle logic and `scsi.c` structure from Detritus (permissive licence, GPL-2.0 compatible); do not take its renderer, which has no layout or images.
3. Expect to still need a simplifying proxy or FrogFind for CSS and JavaScript sites; neither candidate fixes that.

### Not found

- Binary size or memory use of either program: not stated in anything read.
- A Detritus README or LICENSE file; the licence is only the header text in files.
- Detritus support for images, tables, forms, CSS, cookies, gzip, chunked: html.c, http.c, browser.c show none; html_tree.c, html_tokenize.c and tcp.c were line-counted only, not read.
- Whether MicroWeb draws JPEG, and whether its tables and forms are complete (Tags.cpp and Nodes/ not read).
- Whether MicroWeb's Windows build runs on Win95 at all: it is built with MSVC v142 and uses `getaddrinfo`; the Win95 limits are from general knowledge, not tested.
- The blit call in `WinVid.cpp` (only the first 150 lines were read) and `WinInput.cpp`.
- Any measurement of either browser on a 486 at 83 MHz, or of TLS device handshake time.
- How Detritus performs against modern HTTPS sites: the post and source say nothing; its HTTP/1.0 requests and absent compression suggest simple pages only.
- Detritus's compiler and the amount of its 68k binary: not stated.

## Simplifiers: FrogFind-ng, retroweb, oldbeige (owner's links, 2026-12-06)

Question: could page simplification run on the BlueSCSI's Pico 2 W (RP2350, 150 MHz M33, 520 KB SRAM) so the 5160 gets a small page over SCSI? Read 2026-12-06 from the GitHub API, raw source files and the live sites (curl). Nothing built or run. Statements about the Pico are this note's assessment, not from any source.

| Item | FrogFind (original) | FrogFind-ng | retroweb | oldbeige |
|---|---|---|---|---|
| URL | https://github.com/ActionRetro/FrogFind | https://github.com/RayTrunk/FrogFind-ng | http://retroweb.bjrno.com ; source https://github.com/BjornB2/retroweb | http://oldbeige.net |
| Who | Sean (Action Retro) | Ray Trunk; repo created 2026-06-10, 5 commits, 13 stars; not a GitHub fork (API `fork: false`) though the README calls it a reimplementation | Bjorn Heirman, personal service, "no availability guarantee"; https://bjornsblog.nl | "YesterGearPC"; hobby site; credits FrogFind as inspiration |
| What | Search (DuckDuckGo) plus article reader plus image shrinker | Same idea in Python plus Wikipedia, Reddit, news, weather, Wayback fallback, admin panel | General page-to-legacy-HTML proxy with browser profiles and an HTTP forwarding proxy | Download archive: searches archive.org, serves HTML 2.0 result pages, proxies files; not a general page simplifier |
| Language, size | PHP; files about.php, image.php, image_compressed.php, index.php, read.php (read.php 5.5 KB) | Python 3.12 (84 KB), HTML templates 30 KB, shell 20 KB; Docker, nginx, Redis | PHP 8, 310 KB, GD + cURL + DOM + SQLite; `src/ContentExtractor.php` 15 KB | Not published; server header says nginx |
| Licence | GPL-3.0 | README says GPL-3.0; GitHub detects none (no LICENSE file in the tree) | MIT, (c) 2026 Bjorn Heirman | Not stated |
| Extraction | fivefilters/readability.php ^3.1 (PHP port of Mozilla Readability) | `readability-lxml` 0.8.1 (`Document.summary(html_partial=True)`), then BeautifulSoup/lxml | Own `CustomDOMExtractor`: prefer `<main>`/role=main, else outer `<article>`, else long `<section>`, else legacy BODY, else top-3 scored `<div>`s; falls back to whole body if under 200 chars; Readability is a composer dependency but the extractor read here is the custom one | archive.org JSON search results reformatted |
| Tag stripping | `strip_tags` whitelist: a ol ul li br p small font b strong i em blockquote h1-h6; strong to b, em to i; curly quotes to ASCII | Removes script style iframe noscript svg form button input; keeps the rest (tables, div, img); strong to b, em to i; Unicode normalised to ASCII; links rewritten to `/read?a=` | Profile-driven: `generic` = HTML 2.0, ISO-8859-1, no tables, 125 KB page budget; other profiles HTML 3.2 / 4.01-basic; `ie_win98` = 800x600, 1000 KB budget. Strips nav/aside/footer/template/hidden, sidebar-like classes. Blocks password fields, uploads, CONNECT | HTML 2.0, no JS, no CSS, no Unicode |
| Images | GD: JPEG or PNG only, landscape to 300 wide, portrait to 200 high (also scales up), JPEG q80 / PNG level 8 | Pillow: max 300x200 box (shrink only), alpha flattened on white, JPEG q80 optimised, or PNG level 8 if source was PNG | GD: any of GIF/JPEG/PNG/WebP in, always GIF out (truecolor to GD palette, at most 256 colours), white background; default box 160x120 for `generic`, up to 1280 per request; 8 MB source cap, 16 Mpixel cap; image-links mode available | Screenshots to 128x128 GIF, under 10 KB each (site's own claim) |
| HTTPS for the client | None (client uses plain HTTP to the host) | nginx on 80, 443 optional | None; HTTP only. Forwarding proxy `retroweb.bjrno.com:8081`; "HTTPS proxying and CONNECT are not supported" | None by design (https returned no response); IE2/Netscape 2 era |
| Limits | 8 MB passthrough cap for non-HTML | 30/min search, 60/min read, 120/min image (env defaults); 8 MiB download cap; 15 s timeout; SSRF block list; cache 600 s search, 1800 s article | 120 image requests/min per client plus traffic limits and abuse escalation; GET, HEAD, constrained POST only; no logins, payments, downloads; 8 MB source | 800 MB file cap; 24 h search cache; robots.txt crawl-delay 5; about 300k requests served since 2026-05-15 per its stats page |
| Port to C on a Pico | Needs a Readability port: none known in C; the algorithm is scoring by paragraph text density and class names | readability-lxml needs libxml2 (lxml) and Python | The DOM-extractor rules are simple heuristics (about 15 KB PHP), the nearest to portable; needs an HTML tokenizer and DOM | Nothing to port |

### Notes

- FrogFind-ng vs FrogFind: language (PHP to Python/FastAPI, Docker, Redis, nginx), extra services (Wikipedia, Reddit, News, Weather, Wayback, admin panel, SSRF guard, rate limits). Simplification is weaker, not stronger: the original whitelists a dozen text tags; the "ng" reader only deletes a few tags and keeps tables and images, then relies on Readability. The image rule (300x200 box, JPEG q80) is copied "identical to original PHP logic" per a code comment.
- FrogFind-ng core functions: `app/routes/reader.py::read`, `app/services/readability_service.py::fetch_and_extract`, `_run_readability`, `_convert_to_retro`; `app/services/image_processor.py::fetch_and_compress`, `_process`; `app/security/ssrf.py::validate_url`; `app/services/ddg.py::normalize_text`. File list: `app/{config,limiter,main}.py`, `app/routes/{about,admin,image,news,reader,reddit,search,weather,wiki}.py`, `app/security/{auth,middleware,ssrf}.py`, `app/services/{cache,ddg,image_processor,news,readability_service,reddit,wayback,weather,wikipedia}.py`, 13 templates, `nginx/conf.d/`, `scripts/generate_admin.py`, Dockerfile, docker-compose.yml, deploy.sh, requirements.txt (FastAPI, httpx, readability-lxml, BeautifulSoup4, lxml, Pillow, Redis, slowapi). A stray `uvicorn.err` is committed.
- Gzip and TLS in all three are done by the server's HTTP library (httpx, cURL, PHP streams), not by the simplifier. On a Pico that is the existing BearSSL path plus a gzip inflate (not found in any of these projects; any C inflate with a 32 KB window fits the 520 KB SRAM).
- Assessment for the Pico, not sourced: the lowest-cost subset is the original FrogFind rule: a tag whitelist and quote clean-up, streamed in one pass with no DOM, plus drop of script/style blocks. That needs no Readability. Full Readability or retroweb's DOM scoring needs the whole page in RAM: a modern page is often 1 MB or more, over the 520 KB limit, unless a bounded buffer or PSRAM is used. Images: JPEG decode with DCT downscale (picojpeg or TJpgDec style) fits; PNG needs inflate plus unfiltering, heavier; WebP is out of reach in practice; output as 8-bit GIF or the 5160's own format needs a quantiser. None of this was prototyped.
- retroweb's profile table is useful as data: an `ie_win98` profile exists at 800x600, 640x480 images, 1000 KB budget, HTML 4.01 basic with tables.

### Not found

- FrogFind-ng LICENSE file (README only); any gzip handling in the simplifier code; anything about HTTPS on the client side beyond nginx 443.
- retroweb: rate limits for page requests (only image 120/min seen), page-level blocked-site list, the exact GD quantiser settings (GD defaults assumed), whether `ContentExtractor.php` calls Readability anywhere (only the custom extractor was read).
- oldbeige: source code, licence, owner identity beyond the handle "YesterGearPC", any HTML stripping rules for general pages (it only handles archive.org search/downloads), https support.
- A C or MCU port of Readability or of any of these simplifiers; Pico RAM measurements.
- Whether the three sites remain up: all three answered on 2026-12-06 (retroweb and oldbeige over plain HTTP; the retroweb HTTPS cert is only for mcp.retroweb.bjrno.com).

Sources: https://github.com/RayTrunk/FrogFind-ng (README, tree and raw files via api.github.com), https://github.com/ActionRetro/FrogFind (read.php, image.php, image_compressed.php, composer.json), https://github.com/BjornB2/retroweb (README, composer.json, config/profiles/builtin.php, src/ContentExtractor.php, src/Rendering/Image/*, public/image.php), http://retroweb.bjrno.com, http://oldbeige.net (/, /about, /stats, /robots.txt).
