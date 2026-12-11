# DaynaPORT LZ4 batch ratio on web traffic, 2026-12-11

1. **Go, against the 1.3:1 threshold.** Mixed session (71% HTML by bytes, 29% images), 8 KB batches, LZ4 default: mean ratio 2.73:1, median 2.50:1, 2.65:1 mean after 128-byte padding.
2. Byte-weighted, the same mix is 1.92:1 (1.87:1 padded), because 28% of batches are JPEG/GIF and go raw. Expected time per batch 29.2 ms to 16.9 ms: 1.72x (HC level 9: 1.80x). HTML alone: 3.43:1 mean, 2.41x. Images and ZIP: 1.00x to 1.03x, no loss with a raw flag.
3. The caveat that matters: small old-web pages (FrogFind results, the 68k.news front page) give only 1.63:1 mean in 8 KB batches (1.57:1 byte-weighted), 1.41x, from 14 batches. The large-page ratios (3.4:1) come from Wikipedia, GitHub and CNN pages that a proxy for a 5160 would likely trim.
4. At 4 KB batches the figures drop: mixed 2.33:1 mean, 1.56x; old-web small 1.50:1, 1.30x. Use 8 KB.
5. Not measured: Pico compress speed, real 5160 traffic, TLS, the 68k.news article pages (all returned 404). Details in section 5.

## 1. Ratio per content type

Batches hold whole frames: a 1,514-byte frame leaves 5 frames (mean 7,567 B) in an 8 KB batch and 2 frames (3,031 B) in a 4 KB one. The final partial batch of each stream is dropped. "Mean" is the mean of per-batch ratios, "agg" is total input bytes over total compressed bytes. "Padded" is raw bytes over the compressed bytes plus a 3-byte header (flag, length) rounded up to 128. "Raw" is the share of batches sent uncompressed because the bus saving did not pay for the decode (saving < 0.29 us per output byte); "grew" is the share where LZ4 output was not smaller than the input (zero in every row).

8 KB batches, LZ4 default (fast):

| Content | Batches | Mean | Median | Agg | Mean padded | Median padded | Raw | Grew |
|---|---|---|---|---|---|---|---|---|
| HTML/text, all | 738 | 3.43 | 3.01 | 2.97 | 3.31 | 2.96 | 0% | 0% |
| HTML, old-web small (FrogFind, 68k.news front) | 14 | 1.63 | 1.44 | 1.57 | 1.60 | 1.43 | 0% | 0% |
| HTML, large (Wikipedia, CNN, GitHub) | 724 | 3.46 | 3.05 | 3.02 | 3.35 | 2.96 | 0% | 0% |
| Images (JPEG, GIF) | 215 | 1.01 | 1.01 | 1.01 | 1.00 | 1.00 | 100% | 0% |
| ZIP | 63 | 1.11 | 1.02 | 1.06 | 1.09 | 1.00 | 84% | 0% |
| Mixed 71/29 HTML/images | 3,872 | 2.73 | 2.50 | 1.92 | 2.65 | 2.46 | 28% | 0% |

8 KB batches, LZ4 high compression (level 9):

| Content | Mean | Median | Agg | Mean padded | Median padded | Raw |
|---|---|---|---|---|---|---|
| HTML/text, all | 3.90 | 3.38 | 3.31 | 3.75 | 3.29 | 0% |
| HTML, old-web small | 1.72 | 1.47 | 1.64 | 1.69 | 1.44 | 0% |
| HTML, large | 3.94 | 3.42 | 3.37 | 3.79 | 3.29 | 0% |
| Images | 1.01 | 1.01 | 1.01 | 1.00 | 1.00 | 100% |
| ZIP | 1.12 | 1.02 | 1.06 | 1.10 | 1.00 | 81% |
| Mixed 71/29 | 3.06 | 2.76 | 2.02 | 2.95 | 2.69 | 28% |

4 KB batches (frame-limited to 3,031 B), default / high:

| Content | Batches | Mean default | Mean high | Median default | Mean padded default | Raw |
|---|---|---|---|---|---|---|
| HTML/text, all | 1,843 | 2.87 | 3.13 | 2.57 | 2.68 | 0% |
| HTML, old-web small | 33 | 1.50 | 1.56 | 1.34 | 1.45 | 0% |
| HTML, large | 1,809 | 2.89 | 3.16 | 2.62 | 2.70 | 0% |
| Images | 538 | 1.01 | 1.01 | 1.01 | 0.99 | 100% |
| ZIP | 158 | 1.09 | 1.11 | 1.01 | 1.07 | 90% |
| Mixed 71/29 | 9,669 | 2.33 | 2.52 | 1.98 | 2.19 | 28% |

Padding to 128 bytes costs about 3% of the ratio on HTML (3.43 to 3.31) and about 1% on the mix at 8 KB. On the small old-web pages it costs 2%.

## 2. Time per batch and speed-up

Bus 3.8 us/B, decode 0.29 us per output byte. Baseline is the whole batch padded to 128 bytes at 3.8 us/B. A batch sent raw pays no decode. Mean batch is 7,567 B (8 KB limit) or 3,031 B (4 KB limit), so the baseline is 29.2 ms and 11.7 ms. Compress time on the Pico is not included (section 5).

| Content, 8 KB batch | Default: ms per batch | Default speed-up | High: ms per batch | High speed-up |
|---|---|---|---|---|
| HTML/text, all | 12.1 | 2.41x | 11.1 | 2.62x |
| HTML, old-web small | 20.6 | 1.41x | 19.8 | 1.46x |
| HTML, large | 12.0 | 2.43x | 11.0 | 2.66x |
| Images | 29.2 | 1.00x | 29.2 | 1.00x |
| ZIP | 28.4 | 1.03x | 28.4 | 1.03x |
| Mixed 71/29 | 16.9 | 1.72x | 16.2 | 1.80x |

| Content, 4 KB batch | Default: ms per batch | Default speed-up | High speed-up |
|---|---|---|---|
| HTML/text, all | 5.8 | 2.01x | 2.14x |
| HTML, old-web small | 9.3 | 1.30x | 1.34x |
| HTML, large | 5.7 | 2.04x | 2.16x |
| Images | 11.7 | 1.00x | 1.00x |
| ZIP | 11.4 | 1.03x | 1.03x |
| Mixed 71/29 | 7.5 | 1.56x | 1.62x |

If images were not raw-flagged, a 1.01:1 batch would lose: compressing every image batch cost 0.945x in the first run, which is why the flag decision uses the bus-saving rule above.

## 3. Method

- Fetch (`urllib`, `User-Agent: Mozilla/5.0 (compatible; compression-ratio-test/1.0)`, `Accept-Encoding: identity`, no cookies or personal data) into `scratchpad/lz4test/data`. Python run with `-I`. Scripts: `scratchpad/lz4test/scripts/fetch.py`, `fetch2.py`, `sim.py`; results `scratchpad/lz4test/results.json`. They are not in the repo.
- Wire: each response gets an HTTP/1.1 200 header (Server, Date, Content-Type, Content-Length, Connection, Cache-Control; about 170 B), is split into 1,460-byte TCP segments, and each gets a 54-byte header: Ethernet (fixed MACs, 0x0800), IPv4 (incrementing ID, TTL 64, DF, correct header checksum, 192.168.68.1 to .71), TCP (port 80 to a random high port, random initial sequence advancing by payload, ACK/PSH flags, varying window, correct checksum over the pseudo-header). Data direction only (Pico to PC): the PC's ACKs are not in the sample.
- Batches: frames in arrival order, whole frames, closed when the next frame would pass 4,096 or 8,192 bytes. Each content type is one stream, so a batch can span two responses.
- Compression: `lz4.block.compress(store_size=False)`, mode `default`, and `high_compression` level 9 (library default level). Size taken from the returned block; nothing decoded back.
- Mix: all four images (1,575,090 B) plus a random subset of the 18 HTML responses totalling 3,920,707 B (71.4% HTML), shuffled; five shuffles pooled (seeds 0-4). ZIP is left out of the mix. The mix is by response, not by what a page would load: no image is tied to its page.
- Sample: 18 HTML responses, 5,391,116 B (4 FrogFind searches and its home page, 68k.news front page, 3 Wikipedia articles, lite.cnn.com front page and 5 articles, 3 GitHub repository pages); images are 2 JPEG (318,436 B, 245,244 B), 1 JPEG of 9,022 B, 1 GIF (1,001,718 B) (the GIF is larger than the brief, "few hundred KB"); ZIP 462,886 B. Wire frame counts: 3,702 for HTML.

## 4. Reading the numbers

- Ratio is dominated by page size. A 7 KB FrogFind page is five frames and its text is short, so a batch has little repeated material; large Wikipedia, GitHub and CNN pages carry long repeated markup and compress 3:1 or better. The headline mixed figure leans on the large pages. The old-web small row is the closer match to what a proxy hands the 5160, and has only 14 batches (8 KB) and 33 (4 KB).
- lite.cnn.com is not light: each article was about 590 KB of HTML with inline script and CSS. A proxy that strips this would shrink the HTML share and the ratio.
- Byte-weighted ratio for the mix (1.92:1) is below the per-batch mean (2.73:1) because mean-of-ratios counts each batch equally and the images stay at 1.0. The speed-up is time-weighted and is the figure to use for the decision.
- The ZIP is an archive of source text, partly stored rather than deflated, so it is a weak control (1.06:1). The JPEG and GIF controls are 1.01:1.

## 5. Not measured

- Pico compress speed. All timings above exclude it. The research doc's worst case (0.8 MB/s, 10 ms per 8 KB) would push the old-web small 8 KB figure from 20.6 ms to about 30.6 ms, above the 28.9 ms baseline, unless the compress overlaps the previous batch's transfer.
- Real traffic captured from the 5160 or from the proxy. The proxy's actual output (stripped markup, its own headers, ASCII-reduced text) is not what was fetched.
- TLS traffic. It would not compress and would show as raw.
- 68k.news article pages: every article and section URL under 68k.news returned 404 on 2026-12-11, so only the front page is in the sample.
- The PC to Pico direction, ACK-only frames, loss and retransmission, and TCP segments smaller than 1,460 bytes mid-response.
- Decode time on the 5160 with these inputs. 0.29 us per output byte is the swap-page measurement; text with long matches should decode faster.
- Anything past the host: the 128-byte block handshake, the Win95 stack, WiFi.

## 6. Sources

Fetched 2026-12-11. Sizes in bytes.

- http://frogfind.com/ (2,175): old-web search home page.
- http://frogfind.com/?q=windows%2095 (7,832), ?q=ibm%20pc%20xt (9,249), ?q=retro%20computing (7,530), ?q=scsi (7,206): result pages.
- http://68k.news/ (67,639): front page.
- http://68k.news/news?s=world and the other section and article URLs linked from the front page, plus /about, /more, /weather, /options: all 404, nothing kept.
- https://en.wikipedia.org/wiki/IBM_Personal_Computer_XT (333,802)
- https://en.wikipedia.org/wiki/SCSI (300,253)
- https://en.wikipedia.org/wiki/Windows_95 (562,676)
- https://lite.cnn.com/ (257,214): front page.
- https://lite.cnn.com/2026/12/11/science/voyager-1-data-glitch-fix-troubleshooting (593,410)
- https://lite.cnn.com/2026/12/11/world/harry-meghan-passports-cyber-security-intl-hnk (597,166)
- https://lite.cnn.com/2026/12/11/markets/stocks-selloff-asia-ai-fears (592,867)
- https://lite.cnn.com/2026/12/10/middleeast/gadi-eisenkot-israel-prime-minister-policies-gaza-world-intl (623,947)
- https://lite.cnn.com/2026/12/11/asia/punch-the-monkey-dies-intl (590,496)
- https://github.com/lz4/lz4 (276,053), https://github.com/atomicobject/heatshrink (274,157), https://github.com/einar-saukas/ZX0 (284,179): GitHub README pages.
- https://upload.wikimedia.org/wikipedia/commons/thumb/1/11/IBM_PC_XT_5160.JPG/1280px-IBM_PC_XT_5160.JPG (318,436): JPEG.
- https://upload.wikimedia.org/wikipedia/commons/thumb/1/11/IBM_PC_XT_5160.JPG/960px-IBM_PC_XT_5160.JPG (245,244): JPEG (same photo, smaller size).
- https://upload.wikimedia.org/wikipedia/commons/a/a9/Example.jpg (9,022): small JPEG.
- https://upload.wikimedia.org/wikipedia/commons/2/2c/Rotating_earth_%28large%29.gif (1,001,718): GIF.
- https://github.com/lz4/lz4/archive/refs/tags/v1.9.4.zip (462,886): ZIP.
- Failed, nothing kept: lite.cnn.com font links, two other Wikimedia image URLs (400, 404).
