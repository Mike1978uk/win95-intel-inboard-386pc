# DaynaPORT frame compression: research, 2026-12-10

1. Recommend LZ4 block format: Pico compresses each 4-8 KB batch, the Win95 VxD decodes. A one-byte flag per batch passes incompressible data raw.
2. Reason: the 5160 already runs an LZ4 decoder of ours at 23 cycles/byte (0.29 us/B), against 5.3 us/B on the SCSI bus. Break-even ratio is 1.06:1.
3. Arithmetic (below): 8 KB batch at 2.0:1 costs 24 ms instead of 43 ms (1.8x on the SCSI leg); at 3.0:1, 2.6x. Text-class ratios for 1.5 KB frames and 8 KB batches are estimates: nothing found measures them.
4. Nothing to reuse on the Pico side: no compressor in C:/bs/src or the SDK it builds with. Add upstream `lz4.c` (BSD-2).
5. Risks: ring-0 decode time (2-3 ms an 8 KB batch) on the interrupt path; 128-byte record padding eats ratio; Pico compress speed is unmeasured. First step is host-only: run LZ4 over a pcap.

## 1. Candidates

Cost anchors measured here: `docs/magnaram_and_swap_compression_2026_10_01.md` stage 2 (LZ4BENCH on the 5160, 80 MHz, 4 KB swap pages):
copy floor 0.83 ms (16 c/B), LZ4 decompress 1.17 ms (23 c/B), LZ4 compress 4.71 ms (92 c/B).
Other families have no 386 measurement; "est." is a guess from design and from the same-core ratios in the Frontiers paper (row: Cortex-M33 160 MHz, binary data).

| Algorithm | Decoder size | Decode on 386/486 | Compress on M33, RAM | Licence | Ratio, text / small packets |
|---|---|---|---|---|---|
| **LZ4 block** | ours: ~300 B asm, est. (`SWAPCOMP.ASM` 712-~800) | **23 c/B measured** (0.29 us/B) | Frontiers M33 160 MHz: 42.5 ms for 33.6 KB binary (0.8 MB/s, accel 1), decode 5.0 ms. Likely code-in-flash bound; unmeasured on RP2350. Hash table 4-16 KB, tunable. | Library BSD-2; `lz4` CLI GPL-2+ | Silesia 2.11:1. Frontiers CSV 30.9% (3.2:1). Stateless 1.5 KB frame: est. 1.5-2.2:1. |
| LZ4 HC | same decoder | same | 42 MB/s on i7 vs 780 (lz4 README); 15x slower compress | BSD-2 | Silesia 2.72:1. Too slow for the Pico per batch. |
| FastLZ L1 | est. similar to LZ4 | est. 1.2x LZ4's time (Frontiers M33: 6.1 vs 5.0 ms) | 31.7 ms vs 42.5 ms (Frontiers) | MIT | CSV 3.7:1 (27.2%): slightly better than LZ4 there. 8 KB window. |
| LZF | est. small | est. like LZ4 | 431 MB/s i7 (lz4 README) | BSD or GPL dual (from memory, not fetched) | Silesia 2.08:1 |
| Snappy | est. small | est. like LZ4 | 529 MB/s i7 | BSD-3 (from memory) | Silesia 2.09:1 |
| LZO | est. ~1 KB | est. like LZ4 | 603 MB/s i7 | GPL (commercial option) (from memory) | Silesia 2.11:1. Licence blocks the VxD. |
| LZSS / heatshrink | ~200-300 B est.; bit-level | est. 40-80 c/B (bit reads); Frontiers M33: 66.8 ms vs 5.0 ms for LZ4, 13x | 117 ms vs 42.5 ms; RAM 2^W window, as low as 50 B | ISC | CSV 4.8:1 (20.9%, best config). Better ratio, 13x slower decode. |
| LZW / V.42bis | table walk, est. 1 KB | Frontiers M33: 47.8 ms vs 5.0 ms | 61.9 ms | V.42bis not fetched; licensing not checked | CSV 3.1:1 (bit-packed codes). Needs state across packets to do well. |
| Deflate (miniz/tinfl, zlib) | 3-4 KB est. | lz4 README: 13x slower decode than LZ4 on i7; Frontiers miniz L1: 12.2 ms, 2.4x | miniz L1 219 ms (M33). zlib -1 108 MB/s i7 | miniz public domain / MIT (from memory); zlib | Silesia 2.74:1 (-1), 3.1:1 (-6). CSV 6.5:1. |
| ZX0 / aPLib class | Z80 decoder 68-673 B | est. 3-5x LZ4: bit-oriented | Optimal parser "a few seconds" a file (ZX0 README); `-q` fast mode larger | ZX0: BSD-3 compressor, decoders free with credit | Best ratio of the LZ class; compress is the blocker |
| Predictor (RFC 1978) | tiny | est. ~LZ4 or faster | 64 KB guess table; fast | no fee, no patent assurance | RFC says weaker ratio than others; no figure |

LZ4 facts (block format spec): 1-byte token (4-bit literal count, 4-bit match length), 2-byte offset, 64 KB window, no entropy coder. The block length is out-of-band, so we frame it. Incompressible data expands about 0.4%. The decoder needs no table, so it fits the 386's 16 KB L1 cache (`docs/driver_review_2026_11_04.md` section 3a).

## 2. Compression already on the Pico side

- `C:/bs/src` (BlueSCSI firmware): none. Hits are only `zip_parser.cpp:25` (a DEFLATE method constant, to read ZIP headers, not decode) and `BlueSCSI_disk.cpp:947` (a list of file extensions, `.lzo`, `.lz4`, to skip as images).
- `C:/bs/src/lib`: BearSSL, BlueI2S, ZipParser, minIni, SCSI2SD, platform code. No inflate/deflate/LZ4 (grep of BearSSL).
- Pico SDK as built, `C:/Users/lycet/bluescsi-toolchain/pico-sdk-internal`: `src` has no miniz/LZ4/inflate. `lib/` holds btstack, cyw43-driver, lwip, mbedtls, tinyusb.
- lwIP PPP (`lib/lwip/src/netif/ppp/`): has `vj.c` (Van Jacobson header compression) and `mppe.c` (encryption). `ccp.c` defines `DEFLATE_SUPPORT` and `PREDICTOR_SUPPORT` hooks but ships no compressor.
- `C:/bs/src/src/proxy/lwipopts.h`: no PPP, no compression options set.
- Result: a compressor must be added. LZ4's `lz4.c`/`lz4.h` are two files, no dependencies.

## 3. Per-packet compression on slow links

| Scheme | RFC | Algorithm | Per-packet mode | What the RFC says about ratio |
|---|---|---|---|---|
| Stac LZS | RFC 1974 | LZ77, 7/11-bit offsets | history count 0 = cleared per packet | none; per-packet reset lowers it; worst-case expansion 12.5%; licence from Stac |
| MPPC | RFC 2118 | LZ77, 8 KB history, prefix codes | history kept; flush bit resets | none; use limited to PPP products |
| Predictor | RFC 1978 | guess table, 64 KB | stateful | "not as good as other" |
| PPP Deflate | RFC 1979 | deflate, up to 32 KB window | sync flush per packet; shared history | "2:1 on the Calgary corpus in under 64 KB"; native-form fallback if it expands |
| IPComp | RFC 3173 | any (CPI) | stateless per datagram; not sent compressed if no smaller | none; recommends a minimum-size threshold |

- Stateless is the case that applies: a batch is independent, with no loss recovery. Patent filings found by search (US 7630394, US 7924843) say per-packet ratio falls as packets shrink and that deflate beat the others tested. Their figures were from 125-byte payloads, not ours. Not independently checked.
- Web text: W3C measured zlib on one HTML file, 42 KB to 11 KB (3.8:1), saving 19% of the page and 23-27% of elapsed time (LAN test). Images, the rest of the payload, did not compress. This is whole-file, not per-frame.
- No source found gives LZ4 or LZS ratios on 1.5 KB frames of HTTP. The ratio column above for that case is an estimate.
- Header compression is a separate lever. RFC 1144 (VJ): 40-byte TCP/IP header to about 3 bytes on average (4 for interactive), 16 connection slots, about 2 KB state. Generic LZ got about 16 bytes on the same headers. VJ is for a point-to-point link: it rewrites IP/TCP only, on one endpoint pair, and the frame must be rebuilt at the far end. Over Ethernet frames it saves at most 54 bytes of 1,514 (3.6%) per full frame, but about half of every 60-byte ACK. LZ4 over a batch of ACKs catches the repeated parts (MACs, IPs, ports) without state. ROHC (not fetched; no RFC read) is stronger than VJ, with a larger state machine and a bigger decoder.

## 4. What SWAPCOMP teaches

Sources: `docs/swapcomp_bed_results_2026_10_02.md`, `docs/fable_review_2026_11_13_swapcomp.md`, `docs/magnaram_and_swap_compression_2026_10_01.md`, `docs/driver_review_2026_11_04.md`, `docs/5160_tuned_config.md`, memory note `project_swapcomp_hang_2026_11_22.md`. `docs/cross_driver_levers_2026_11_01.md` repeats the cost: LZ4 "0.29 us a byte".

- **Algorithm.** LZ4 block format, hand-written in MASM, 32-bit flat VxD (`drivers/swapcomp/src/SWAPCOMP.ASM`, 919 lines, 21,332-byte VxD with the compressor). Whole 4 KB pages. A page stored raw if it compresses to more than 6 sectors. Zero-page slots and a 4-bit slot table. Raw fallback flag is per slot. Fold-hash compressor, 2-8 KB table.
- **Measured on the 5160** (LZ4BENCH, 80 MHz, 64 real swap pages, round trip checked): decompress 1.17 ms/4 KB (23 c/B), compress 4.71 ms (92 c/B), copy floor 0.83 ms. Repeat run: 1.11-1.13 ms and 5.05-5.07 ms (`docs/captures/2026-11-05_lz4hash/README.md`). The 4-candidate search cost 9.29 ms: 2x compress for 4% ratio. Bed-only: the bed charges CPU in full and refunds no bus time, so bed timings do not predict the card.
- **Ratio.** 2.26:1 on the swap sample, 2.64:1 on live swap traffic (swap is 16-bit code and bitmaps, not text). Expect text to be better, small frames worse.
- **Result on the 5160.** Whole PAGERUN workload -4.5% (297.6 s to 282.8 s, four runs); every step lower; Errors 0, Fallback 0, ChecksumErrors 0 in the bed checksum build (25,016 reads). Locked RAM +20-24 KB. Cost model that predicted it: sector saved = 1.96 ms of bus against 1.17 ms decode.
- **Why retired.** 2026-11-22: Doom 95 with sound hung 6/6 with SWAPCOMP loaded, played ~9 minutes without it; the owner retired it ("hangs + CPU cost"; the memory note says never re-offer it). 2026-11-23: the hang recurred with SWAPCOMP out: a Win16 fault in Msgsrv32 (16-bit multimedia callbacks, Sound Blaster Pro driver), about 1 in 3 boots. So the sound hang is not caused by the compressor. Open point, not concluded here: 6/6 with SWAPCOMP against ~1 in 3 without is unlikely by chance alone ((1/3)^6 is about 0.14%), so SWAPCOMP may have raised the rate, perhaps by adding ring-0 time or locked-RAM pressure. Nothing in the repo tests that.
- **Does the cause apply to a network decoder?** The Msgsrv32 fault: no direct link. The shared exposure is time spent at ring 0 while the sound callbacks run. SWAPCOMP did nothing at interrupt time (Fable review "Interrupts and reentrancy"). A network decoder would be driven by the NIC receive path. Decoding 8 KB takes about 2.4 ms there (8,192 x 0.29 us). Do that outside the IRQ handler, in a scheduled event, with interrupts enabled.
- **Reusable code.**
  - `drivers/swapcomp/src/SWAPCOMP.ASM`: `LZ4_Decompress` (:731 on; ESI = block, ECX = length, EDI = output, EAX = bytes or 0), `LZD_Ext` (:712), `LZ_Copy` (:542). Every read and write is bounds-checked; a malformed block returns 0. Fable review found no defect in it. One change needed: the output limit is the constant `PAGE_BYTES`, so make it a parameter for 8 KB batches. It saves all registers with `pushad`.
  - `tools/swapcomp/LZ4BENCH.C` (`lz4_compress` :122, `lz4_decompress` :216): freestanding C, usable as a host test of the batch format, not as the Pico's compressor.
  - `tools/swapcomp/lz4est.py`: ratio estimator for a sample of pages; adapt to a pcap.
  - `tools/swapcomp/lz4dict.py`: preset-dictionary test; on swap it added 2.19 to 2.32:1 at 60 KB. A small dictionary of HTTP/TCP header strings could help small batches; not measured.
  - Project licence applies; the decoder has no third-party code (check `LICENSE` before publishing).

## 5. Recommendation

**LZ4 block format, stateless per batch.**

- Why: the decoder exists, is audited, runs at 23 c/B on this CPU, needs no table, and the Pico side is one BSD-2 library. Ratio beyond LZ4 costs decode time we pay at 386 speed: heatshrink and deflate decode 13x slower than LZ4 on both the M33 and an i7. At 5.3 us/B on the bus, a ratio gain from 2.0 to 2.7 (deflate) saves 8192 x (1/2.0 - 1/2.7) x 5.3 = 5.6 ms per 8 KB, but its decode (est. 5-10 ms per 4 KB in this project's own table) costs more.
- Frame format: batch = 1 flag byte (0 raw, 1 LZ4) + 2-byte length + payload, padded to the T130B's 128-byte block. Raw batches cost no decode. Skip compression for batches under about 256 bytes (IPComp's threshold advice, RFC 3173).

Arithmetic, bus 5.3 us/B (190 KB/s block rate), decode 0.29 us per output byte (measured, swap data; text decodes faster per output byte as long matches copy at 16 c/B), 8 KB batch (8,192 B), 43.4 ms uncompressed:

| ratio | bytes over SCSI | bus time | decode | total | speed-up | saved |
|---|---|---|---|---|---|---|
| 1.2:1 | 6,827 | 36.2 ms | 2.4 ms | 38.6 ms | 1.12x | 4.8 ms |
| 1.5:1 | 5,461 | 28.9 | 2.4 | 31.3 | 1.39x | 12.1 |
| 2.0:1 | 4,096 | 21.7 | 2.4 | 24.1 | 1.80x | 19.3 |
| 2.64:1 (our swap, live) | 3,103 | 16.4 | 2.4 | 18.8 | 2.31x | 24.6 |
| 3.0:1 | 2,731 | 14.5 | 2.4 | 16.9 | 2.57x | 26.5 |

Break-even: 5.3 x (1 - 1/r) = 0.29 gives r = 1.06. Rounding the compressed size up to 128 bytes adds an average 64 B (0.34 ms) per batch, and 64 B (0.34 ms) more if the record also has a header; at 1.5 KB frames sent one at a time, 64 B of padding on about 700 B compressed is 9%, so batch frames.

Expected gain on the SCSI leg for text/HTML: **1.4x to 2.6x** (ratio 1.5 to 3.0). Basis: ratio assumption only; HTML at 3.8:1 whole-file (W3C) falls to 2-3:1 for LZ4 in 4-8 KB blocks (estimate). Images, ZIPs and TLS traffic pass at 1.00x (flag set). Not all of the 190 KB/s is wire time: the Win95 TCP/IP stack and the Pico's WiFi and compress time are not in this figure, so end-to-end gain is lower.

Pico compress cost, the unmeasured term: Frontiers' M33 run gives a worst case of 0.8 MB/s, 10 ms an 8 KB batch (if the code runs from flash). With the code in RAM, est. 5-20 MB/s: 0.4-1.6 ms. Even at the worst case, a 2.0:1 batch costs 10 + 21.7 + 2.4 = 34 ms against 43.4 (1.27x); pipelined with the previous batch's transfer it is hidden.

The other direction (guest to Pico) would cost the 386 4.71 ms per 4 KB (1.15 us/B, measured) to compress. Net at 2.0:1: 5.3 -> 2.65 + 1.15 = 3.8 us/B, 1.4x. Real, but triple the CPU time on the interrupt path; leave for after reads work.

**Risks**
1. Ring-0 time: 2.4 ms per 8 KB decode, on a machine where a ring-0 stall may be implicated in the sound fault (section 4). Decode outside the IRQ.
2. No measured ratio on our traffic. Cheapest test, host only: capture a pcap of a browsing session, split into 4-8 KB batches, run `lz4` on each. If the mean ratio is under 1.3:1, stop.
3. Pico compress speed on the RP2350 is unmeasured; the one data point (Frontiers) is a different part and clock.
4. Framing change touches both firmware and driver, and the T130X.MPD block-mode handshake pads to 128 B (`docs/daynaport_network_writeup.md`). A mismatched build must fall back to raw (negotiate with the feature-bit byte, as the block-mode WRITE does).
5. Decoder fault on a bad batch: SWAPCOMP's decoder returns 0 on malformed input; use that to drop the batch and let TCP retransmit.
6. Reopening swap compression is not proposed: owner's rule. Only the decoder code is reused.

## Sources

| Source | Gave | Lacked |
|---|---|---|
| https://github.com/lz4/lz4 | Silesia ratio and speed for LZ4, LZ4 HC, LZO, Snappy, LZF, zlib, Zstd (i7); BSD-2 library, GPL CLI | Memory use; any embedded or Cortex-M figures |
| https://github.com/lz4/lz4/blob/dev/doc/lz4_Block_format.md | Token, offset, 64 KB window, end-of-block rules, 0.4% expansion | Decoder cost |
| https://github.com/atomicobject/heatshrink | LZSS, window/lookahead RAM, ISC | Code size, ratios, speeds |
| https://www.frontiersin.org/journals/computer-science/articles/10.3389/fcomp.2026.1925314/full | LZW, heatshrink, LZ4, FastLZ, miniz on a Cortex-M33 at 160 MHz: ratio and ms | Only the first 100,000 characters read; sensor CSV/binary, not network data; no flash sizes; one timing per config |
| https://github.com/einar-saukas/ZX0 | Z80 decoder sizes, slow optimal compressor, BSD-3 | Ratio and speed figures |
| https://raw.githubusercontent.com/ariya/FastLZ/master/README.md | MIT, level 1 format, enwik8 speeds | Hash-table memory; level 2 text |
| https://www.rfc-editor.org/rfc/rfc1974 (Stac LZS) | Per-packet reset mode, 12.5% worst-case expansion | Any ratio, window size, patent text |
| https://www.rfc-editor.org/rfc/rfc2118 (MPPC) | 8 KB history, use restricted to PPP | Ratio |
| https://www.rfc-editor.org/rfc/rfc1978 (Predictor) | 64 KB guess table, no fee | Ratio figure |
| https://www.rfc-editor.org/rfc/rfc1979 (PPP Deflate) | Sync flush per packet, 32 KB window, 2:1 on Calgary | Web-traffic ratio |
| https://www.rfc-editor.org/rfc/rfc3173 (IPComp) | Stateless per datagram, non-expansion rule, size threshold | Ratio; does not name Deflate or LZS |
| https://www.rfc-editor.org/rfc/rfc1144 (VJ) | 40 to about 3 bytes; 16 slots; 18-150 us per packet | Only the first 100,000 of 131,330 characters read |
| https://www.w3.org/Protocols/HTTP/Performance/Compression/LAN.html | zlib on HTML 42 KB to 11 KB; 19% payload, 23-27% time | Compress time; per-frame data |
| https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/7630394 and /7924843 | (via search summary only) per-packet ratio falls with small packets; deflate best | Not opened; do not rely on it |
| https://developer.arm.com/community/arm-community-blogs/b/architectures-and-processors-blog/posts/lz4-decompression-routine-for-cortex-m0-and-later | (search result only) a small Cortex-M LZ4 decoder exists | Not opened; no figures |
| https://software-dl.ti.com/simplelink/esd/simplelink_msp432_sdk/1.50.00.12/docs/lz4/users_guide/docguide.llQpgm/benchmarking.html | (search result only) | Not opened; says compress speed was not benchmarked |
| `C:/Users/lycet/RiderProjects/86Box-Inboard/docs/magnaram_and_swap_compression_2026_10_01.md` | LZ4BENCH 5160 numbers, ratios | Network data |
| `.../docs/swapcomp_bed_results_2026_10_02.md`, `docs/fable_review_2026_11_13_swapcomp.md`, `docs/driver_review_2026_11_04.md`, `docs/5160_tuned_config.md`, `docs/captures/2026-11-05_lz4hash/README.md` | SWAPCOMP results, design, review, retirement | The cause of 6/6 hangs with it |
| `C:/Users/lycet/.claude/projects/C--Users-lycet-RiderProjects-86Box-Inboard/memory/project_swapcomp_hang_2026_11_22.md` | Hang history, Msgsrv32 fault | |
| `.../docs/daynaport_network_writeup.md` | 128-byte block records, T130X.MPD | Frame size distribution of real traffic |
| `C:/bs/src`, `C:/bs/src/src/proxy/lwipopts.h`, `C:/Users/lycet/bluescsi-toolchain/pico-sdk-internal/{src,lib/lwip/src/netif/ppp}` | Grep: no compressor; lwIP PPP has `vj.c` only | |

Not verified: Snappy/LZF/LZO/miniz licences (from memory), decoder code sizes other than ours (estimates), V.42bis and ROHC (not fetched; no URL).
