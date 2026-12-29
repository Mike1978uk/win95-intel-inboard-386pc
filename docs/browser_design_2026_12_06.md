# Browser for the 5160: design (owner, 2026-12-06)

Goal: browse HTTPS sites from Windows 95 on the 5160 at 800x600, type URLs, follow links, save files to disk,
see images, all without the 8-bit bus carrying more than it must. Agreed with the owner 2026-12-06.

Background: [browser_tls_options_2026_12_06.md](browser_tls_options_2026_12_06.md) (MicroWeb, Detritus,
simplifiers), [bluescsi_tls_review_2026_12_06.md](bluescsi_tls_review_2026_12_06.md) (jcs's TLS device).
Suggested by @andrew-hoffman ([#50](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/50)).

## Shape

The BlueSCSI's Pico does the heavy work; the 5160 gets small, plain HTML.

| Step | Where | Why |
|---|---|---|
| Wi-Fi, TCP, TLS 1.3, gzip | Pico: lwIP and mbedTLS 3.6.2, both in the Pico SDK we build with | No ciphertext crosses the 8-bit bus: one crossing per byte, against three for a 5160-side TLS loop (review, option B) |
| Strip scripts, styles, forms the browser cannot use | Pico, one pass, a tag whitelist as the original FrogFind does | Bytes over the bus are what the 5160 renders, nothing else |
| Images | Pico: decode JPEG at reduced scale, send GIF, 256 colours at most; sizes after retroweb's `ie_win98` profile (800x600 screen, 640x480 images, page budget ~1 MB) | MicroWeb already draws GIF |
| Cookies | Pico, per site, in RAM | Logins work without the 5160 knowing |
| Downloads | Pico passes the file through unchanged when the 5160 asks for it raw | Save-to-disk gets the real file |
| Render, URL bar, links, history, save-to-disk | 5160: MicroWeb's core (parser, layout, renderer) with our Win32 layer (GDI at 800x600 on the Mach8, Winsock) | Light: it only sees clean HTML and small GIFs |

The Pico is an **HTTP proxy**. Any Windows 95 browser can use it (IE, Netscape, ours): set the proxy to the Pico.
Pages come back as `http://`; the proxy fetches `https://` upstream. Links inside a page are rewritten to go back
through it.

## How the Pico joins the network

Facts from the firmware (`C:\bs\src`, `lib/BlueSCSI_platform_RP2MCU/BlueSCSI_platform_network.cpp`,
`CMakeLists.txt`):
- No IP stack on the Pico today (`CYW43_LWIP=0`): it bridges raw Ethernet frames between SCSI and the Wi-Fi chip.
- The Wi-Fi chip runs with the 5160's DaynaPORT MAC (`memcpy(cyw43_state.mac, mac, ...)`, line 168), so the
  router sees the 5160 as 00:80:19:8B:9E:8F. A Wi-Fi client gets one MAC, so the Pico cannot be a second machine.

So the Pico **shares the 5160's MAC and IP** and owns a range of TCP ports:
- 5160 to proxy: frames the 5160 sends to the proxy address (a private address answered only inside the
  BlueSCSI, never sent on Wi-Fi) go to the Pico's lwIP instead of the radio. Replies go into the 5160's receive
  queue as if they had come from Wi-Fi.
- Proxy to the internet: lwIP opens connections from the 5160's IP with source ports in a range Windows 95 never
  uses (it picks 1024-5000); received frames to those ports go to lwIP, the rest to the 5160 as now.
- ARP and DHCP stay the 5160's; the Pico learns the IP, gateway and DNS server from the 5160's own traffic, or
  from a DaynaPORT setting.

Not checked: whether the cyw43 driver can feed lwIP and the raw path at once; how the proxy address is reached
when Windows 95 ARPs for it (answered inside the BlueSCSI).

## RAM

Pico 2 W, 520 KB. Measured from link maps 2026-12-06: our firmware with jcs's TLS device, 311 KB static, 211 KB
heap. The proxy would replace the TLS device (BearSSL context 24 KB, core-1 stack 12 KB, roots ~58 KB heap) with:

| Part | Estimate, not measured |
|---|---|
| lwIP, a few TCP connections | 20-40 KB |
| mbedTLS, one TLS 1.3 session, record buffers | 40-60 KB; roots as now, from the SD card |
| HTML streamer, cookie table | under 16 KB |
| JPEG decode at reduced scale, GIF encode | 10-30 KB working space |

Likely fits if the 64-frame queue (97 KB) shrinks while browsing. Read the link map at each phase.

## Phases, cheapest test first

Each phase is tested on the card before the next; commits after the test.

0. Desk: how cyw43 hands frames in (one path or two), where to divert, the port range; RAM map. No card.
1. The 5160 pings the proxy address and gets an answer from the Pico (lwIP, no Wi-Fi). One flash, `ping`.
   Done 12-07: 172.31.86.1 answers in 6 ms, TTL 255; router pings unchanged. lwIP 2.2.1, IP-only netif, no ARP;
   +24,184 B static RAM, +25,376 B flash (`src/proxy/` in the firmware, patch 0016).
2. Plain HTTP proxy, no TLS: IE on the 5160 with the proxy set fetches an `http://` page. Proves the split.
   Done 12-07 (patch 0018): the 5160 fetched `http://example.com/` through 172.31.86.1:8080, HTTP 200, 577 B,
   using the URL prefix form (`http://172.31.86.1:8080/http://host/path`, for clients with no proxy setting).
   The Pico's connections leave from the 5160's IP on ports 49152 and up; the gateway is learned from its ARP
   traffic and used as DNS. Static RAM now 393,780 B, heap 128 KB. Not yet tried: IE with the proxy set;
   Windows 95's own port range (`netstat` showed none open).
3. TLS 1.3 upstream with mbedTLS: `https://` pages through the same proxy. Check certificates against the
   SD-card roots and the clock.
   Done 12-07 (patch 0020) with BearSSL instead, already linked for the TLS device: TLS 1.2, no added flash.
   URL form `http://172.31.86.1:8080/https://host/path`. On the card: google.com, example.com, github.com,
   vogons.org and bbc.co.uk (885 KB, 13 s) fetched; expired, wrong-host and self-signed certificates refused
   (502). Roots: 33 in `cacerts.pem` on the SD root (Windows store and Mozilla's list via curl). Clock from
   patch 0019. 24 KB heap per secure connection, two at once. Wikipedia untested: its 5 KB reply header is
   over the V9x agent's download limit, not the proxy's. IE's own `https://` goes by CONNECT, still 501.
4. Simplifier: whitelist streamer, page budget; measure bytes over the bus before and after for a few sites.
5. Images: JPEG to small GIF.
6. The 5160 browser: MicroWeb core with `src/Windows/` brought to Windows 95 (Winsock 1.1, period compiler),
   800x600, save-to-disk, proxy built in.
7. Cookies.

## Fallback

jcs's TLS device (#464, opcode 0x1D) as a hosted LUN under ID 5 (`TLS52.hda`, our firmware fix d89790b9) stays
available: the 5160 does TCP, the Pico does TLS 1.2. It costs three bus crossings per byte and one session at a
time; use it only if the proxy route fails at phase 1 or 2.

## Release: one set, when it all works (owner, 2026-12-21)

MicroWeb+ is not offered upstream or published on its own. It goes out as one release, with everything a
stranger needs to use it, each part credited with its URL and what it gave:

- BlueSCSI firmware with the proxy (and the simplifier when done), offered to the BlueSCSI maintainers.
- The DOS network route: `T130ASPI.SYS`, and the `DP.COM -l` LUN option back to Mike Brutman (mTCP); the
  DaynaPORT DOS findings back to Chris Lenderman (cml37).
- MicroWeb+ for DOS and the Windows front end.
- The browser features in this design that are built and tested by then: save-to-disk downloads, images,
  possibly simple video playback ([video_via_pico_research_2026_12_07.md](video_via_pico_research_2026_12_07.md)).

Before it goes:

- **Footprint.** As small as it can be, and it must still run on an 8088/8086, MicroWeb's own target: test
  on an 8088 bed. Compare memory in use, not file size: stock 2.1 is LZEXE-packed (126,428 B on disk), our
  build is not (248,576 B, 12-21); pack the release the same way.
- **jhhoward's design decisions understood first**: why fonts and colours come per data pack, the memory
  manager, the 8088 limits. Write them down; our changes follow them or say why not.
- Credits: MicroWeb, mTCP, CuteMouse, BearSSL, lwIP, BlueSCSI, jcs's TLS work, and every other source used.

## Rules that apply

- No new SCSI ID: every BlueSCSI device is a LUN under ID 5 (owner, 2026-12-06).
- Size matters on the 5160: measure binary size and bus bytes at each step.
- Upstream: jcs and the BlueSCSI maintainers own #464; anything offered back is the owner's to write.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 A light browser for Windows and DOS (owner, 12-06; DOS added 12-20)** - Weight rule (owner 12-20): only what is shown crosses the bus - the Pico fetches, decrypts, strips scripts and styles, lays out for the 5160's width, scales and dithers images to its palette, streams (174 KB heap), and keeps simplified pages, images and history on the SD card, so back/forward/reload cost the Pico, not the web or the 5160's disk; the 5160 reads a screen at a time. Our own browser on MicroWeb's core (owner 12-20; [jhhoward/MicroWeb](https://github.com/jhhoward/MicroWeb) 2.1, GPL-2.0, credited): 1 stock MicroWeb in DOS through the proxy (baseline), 2 the fork, named MicroWeb+ (owner 12-20, as our DaynaPORT additions), light, offered back upstream, 3 pages from the Pico over SCSI instead of mTCP (no TCP/IP on the 5160), 4 the Windows front end; same page records for both. Windows (was): the Pico as a simplifying HTTPS proxy (TLS 1.3 via mbedTLS, gzip, scripts stripped, JPEG to small GIF, cookies) sharing the 5160's IP; the 5160 browser is MicroWeb's core with our Win32 layer at 800x600, save-to-disk. Phase 0 done 12-07; phase 1 done 12-07 on the card: the 5160 pings the Pico at 172.31.86.1 (6 ms, lwIP), router unaffected; +24 KB RAM, +25 KB flash. Phases 2-3 done 12-07: http:// and https:// pages fetched through the Pico (BearSSL, bad certificates refused). 12-20: the 5160 fetched https://example.com through the Pico (`http://172.31.86.1:8080/https://example.com/`, 200, page intact; firmware `bc1`). 12-21 (0076, on the card): the proxy also takes a proxy-aware client's `GET https://`, for MicroWeb+ (`tools/rawget/`). 0077 (12-21, on the card): an unsized reply to an HTTP/1.1 client is passed on chunked, so MicroWeb sees its end (it waited for a length). 12-21: stock MicroWeb ran on the card (step 1 done, MWEB boot entry, CuteMouse); MicroWeb+ forked (step 2), 800x600 16 colours the default -> tools/microweb/README.md. Next: the same in IE on screen (owner). Phase 4, the simplifier, done 12-23 (0087). Released as one set with the firmware, DOS driver and Windows front end, not piecemeal (owner 12-21, docs/browser_design_2026_12_06.md#release-one-set-when-it-all-works-owner-2026-12-21). Owner 12-20: TLS 1.3 wanted (BearSSL stops at 1.2); compared 12-20: mbedTLS 3.6 (in the pico-sdk, Apache-2.0, RP2350 SHA-256 hook), wolfSSL the fallback; measure both on the chip (docs/tls13_library_choice_2026_12_20.md); XPModernNetwork [XPModernNetwork](https://github.com/r57zone/XPModernNetwork) (XP schannel.dll on wolfSSL, TLS 1.3; local CA re-signs certificates, errors mapped to the browser's own; XP only). Fallback for secure pages, idea from @andrew-hoffman (11-30): the Pico does only the crypto (jcs, [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464), opcode 0x1D), built as tls464 (311 KB static, 211 KB heap), on the card as TLS52.hda (ID 5 LUN 2), no 5160 client (docs/bluescsi_tls_review_2026_12_06.md). -> docs/browser_phase0_2026_12_07.md
