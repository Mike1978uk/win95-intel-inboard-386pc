# MicroWeb design notes: what jhhoward decided, read before we change more

MicroWeb by James Howard, GPL-2.0, https://github.com/jhhoward/MicroWeb. Context:
[browser_design_2026_12_06.md](browser_design_2026_12_06.md).

"Stock" is commit `fdab490` (the base of our branch `microweb-plus` in `C:\mw\src`). All `file:line` refs are
stock, relative to `src/` unless they start `project/` or `tools/`. View one at
`https://github.com/jhhoward/MicroWeb/blob/fdab490/src/<file>#L<line>`. Read by source only: nothing run.
Whether the released 2.1 `MICROWEB.EXE` was built from exactly `fdab490` is not known.

The source rarely says why. "Why" below is marked **(inferred)** unless a comment gives it.

## 1. Fonts and data packs

- Four packs, not one per mode: `CGA.DAT`, `EGA.DAT`, `DEFAULT.DAT`, `LOWRES.DAT` (`DataPack.cpp:12`). Each
  row of the mode table names one (`VidModes.cpp:5-28`).
- A pack holds 3 proportional (Helvetica) and 3 monospace (Courier) fonts, 3 mouse cursors and 7 small images
  (`DataPack.cpp:26-70`). Bold, italic and underline are drawn, not stored (`Font.cpp:17-41`; the bold entries
  are commented out in `tools/AssetGen.cpp:59-78`).
- Built by `tools/AssetGen.cpp:44-132` from PNGs in `assets/<name>/`. File: entry count, then entries of
  `name[8]` + 32-bit offset, then data; length is the next entry's offset minus this one's (`DataPack.cpp:162`).
  The layout comment in `DataPack.h:12-37` does not match that.
- Loaded once, at video init (`DOS/BIOSVid.cpp:98`), by bare name, so from the current directory, not the
  program's. Never freed.
- Why **(inferred)**: glyphs suited to each pixel shape and height, without carrying every set in RAM.
- HTML font sizes collapse to three (`DataPack.cpp:74-87`).
- **Colours are not in the packs.** Colour schemes and palette tables are compiled in and picked by surface
  format (`DOS/BIOSVid.cpp:105-153`; `tools/PaletteGen.cpp` generates the tables).

## 2. Memory

Three allocators (`Memory/Memory.h:9-19`):

| Allocator | Holds | Behaviour |
|---|---|---|
| `pageAllocator` (linear) | DOM nodes, attribute strings, layout | 8 KB chunks, bump pointer; reset per page, chunks kept and reused (`Memory/LinAlloc.h:25-35`, `LinAlloc.cpp:18-69`) |
| `interfaceAllocator` | UI nodes | plain `malloc` (`Memory/Alloc.h:111-119`) |
| `pageBlockAllocator` | text strings, image lines | EMS, else XMS, else disk, else the linear allocator (`Memory/MemBlock.cpp:128-200`) |

- Pointers are normalised so the offset is under 16 (`Memory/Alloc.h:14-24`), which lets a node link be
  3 bytes (`Node.h:35-47`) **(inferred purpose)**.
- The alignment comment says 2 bytes, the define is 1, which aligns nothing (`Memory/LinAlloc.h:28-35`).
- One allocation must be under 8,190 bytes, else it is an error (`Memory/LinAlloc.cpp:31-35`).
- **EMS**: needs 4.0, takes every free page, 16 KB pages, 4 mapped round-robin (`DOS/EMS.cpp:9-68,113-146`,
  `DOS/EMS.h:7-8`). A returned pointer lasts until its page is remapped.
- **XMS**: one block, the largest free up to 16 MB; every access copies through one 4 KB buffer, writes need
  `Commit()`; items must be under 4 KB (`DOS/XMS.cpp:80-156,171-214`, `DOS/XMS.h:7-8`).
- **XMS is never reset between pages**: `XMSManager::Reset` exists (`DOS/XMS.cpp:158`) and nothing calls it;
  `MemBlockAllocator::Reset` resets EMS only (`Memory/MemBlock.cpp:228-237`). XMS fills and stays full.
- **Disk swap**: only with `-useswap`; 1 MB file, items up to 1 KB, used when under 16 KB of RAM is free
  (`Memory/MemBlock.h:7-8`, `MemBlock.cpp:71-101,155-187`).
- **Out of memory**: the parser stops, closes all open tags, finishes the page (`Parser.cpp:668,758-767`) and
  the status bar says so (`App.cpp:258-263`). A failed stack push is silent (`Stack.h:44-48`).
- Fixed buffers: 16 KB TCP receive x 2 connections (`DOS/DOSNet.h:22-28`); one union sized for the largest
  image decoder (`Image/Decoder.cpp:17-75`); render queue of 512 (`Render.h:12`).
- Pressing `m` prints the memory report (`Interface.cpp:263`). Free memory on our card
  with this program loaded has not been measured.

## 3. 8088 limits

- `wpp -0 -ml -os -oh -ok -ol+ -oi+ -ob -s`: 8086 code, large model (far code and data), optimised for size,
  **no stack checks** (`project/DOS/Makefile`). mTCP is built `-ot -oa`, for speed.
- **Overlays.** Hercules vs BIOS drivers, and each of the six surface renderers, share memory and load from
  the EXE on demand (`project/DOS/MicroWeb.lnk:66-82`).
- `ptach.exe` (mTCP's) patches the Watcom runtime after linking (`project/DOS/Makefile`, link rule).
- The author documents Open Watcom 1.9 (`README.md`, build instructions).
- Stack is 2,048 bytes (`map.map` of our build; no option sets it). The GIF decoder puts 1,024 bytes on it
  (`Image/Gif.cpp:378`), and layout recalculation recurses once per nesting level (`Layout.cpp:240-250`).
- Segment limits show up as sizes: 8 KB chunks, 16 KB EMS pages, `int` coordinates.
- Assembly is small: hardware detection (`DOS/Platform.cpp:43-106`), DOS free memory (`Memory/Memory.cpp:13`),
  XMS calls (`DOS/XMS.cpp`), VESA bank switch (`DOS/SurfVESA.h:9`), PC1512 planes, Hercules fill, mouse cursor
  set, and blits in `DOS/Surf4bpp.cpp`. Layout and parsing are plain C++.
- **Text layout** is integer only: sum byte glyph widths, break at the last space, else mid-word
  (`Nodes/Text.cpp:56-231`). Line breaks become child nodes; an unchanged width reuses them (lines 64-90).
  No floating point at run time; `long` only for scaling (images, tables, percentages).
- **Incremental**: 256-byte reads (`App.h:32`), a character state machine (`Parser.cpp:789-948`), layout runs
  behind the parser (`Layout.cpp:31-95,187-195`), rendering is queued in 200 ms slices and images 16 lines a
  step, breaking off for input (`App.h:33`, `Render.cpp:250-320`). A **table** is not marked for drawing until
  it closes (`Layout.cpp:61`), so a page inside one table appears at the end.

## 4. HTTP

- HTTP/1.1 GET or POST with `User-Agent: MicroWeb 2.1`, `Host`, `Accept-Encoding: identity`,
  `Connection: close` (`HTTP.cpp:319-365`). A new connection for each page and image.
- **Proxy**: `HTTP_PROXY=host:port`; the request line is the whole URL (`HTTP.cpp:93-127`). `Host:` then
  names the proxy, without the port.
- Buffers: URL 512 (`URL.h:22`), host 80, header line 512, timeout 20 s (`HTTP.h:8-20`). A long header line is
  cut, not refused (`HTTP.cpp:510-567`). `Content-Type` is copied into 32 bytes with no forced terminator
  (`HTTP.cpp:466`).
- **https:// becomes http://** before the request, for typed URLs and links alike (`App.cpp:296-302`). The
  proxy cannot tell it was https.
- **Redirects**: 301, 302, 307, 308 only; **303 is not followed** (`HTTP.cpp:427-455`, `HTTP.h:12-15`). No hop
  limit. A relative `Location` fails as "Invalid protocol" (`HTTP.cpp:85,158-161`). A redirect from
  `http://X` to `https://X` shows "HTTPS unsupported" with a FrogFind link (`HTTP.cpp:436-443`,
  `App.cpp:560-585`); to any other https URL it drops the `s`.
- **The body must have an end**: `Content-Length` or `Transfer-Encoding: chunked` (that exact header text).
  `ReadData` never checks for a closed socket (`HTTP.cpp:164-214`). `Content-Length: 0` is an error
  (lines 407-411).
- Status codes other than redirects are not acted on; the body is shown.

## 5. Images

- GIF, JPEG, PNG, chosen by MIME type or extension (`Image/Decoder.cpp:97-141`).
- **GIF**: drawn. First frame only (`Image/Gif.cpp:297`), interlace handled, transparency handled. Over 640
  wide, pixels are skipped (`Gif.cpp:53-57`, `Gif.h:11`). The frame should be the size of the logical screen:
  scaling is computed from the screen header **(inferred from `Gif.cpp:530-560`)**.
- **PNG**: size only, never drawn (`Image/Png.cpp:62-78`).
- **JPEG**: the source allocates and draws, including block-only progressive (`Image/Jpeg.cpp:206-280,2244`).
  `README.md` says only GIF is rendered. Which the released build does is not tested.
- Stored **one byte per pixel** in every mode that is not 1 bpp, 16-colour modes included
  (`Image/Decoder.cpp:188`). Cost is about width x height + 5 x height bytes.
- Dithering: ordered 4x4 for colour, always on (`Gif.cpp:570-611`); 16x16 for mono
  (`Decoder.cpp:29-59`).
- Scaled to the `width`/`height` given, the mode's aspect and zoom (`Decoder.cpp:191-245`), and down to the
  window width (`Nodes/ImgNode.cpp:105-113`).
- **Without both `width` and `height`, layout stops at the image and fetches it once just for its size**
  (`Layout.cpp:37-49`). With both, images load after the page (`ImgNode.cpp:138`, `Layout.cpp:97-106`).
  Repeats of one `src` share data (`ImgNode.cpp:241-262`). `-noimages` turns decoding off.

## 6. Video

- A table of 19 modes: BIOS number, size, surface format, aspect %, zoom %, data pack, whose mouse pointer,
  VRAM segments (`VidModes.h:11-26`, `VidModes.cpp:5-28`).
- Chosen by `-video=x`, else a menu with a detected default: HP 95LX, VGA, EGA, PC1512, CGA, Hercules
  (`DOS/Platform.cpp:116-247`). The choice is not saved.
- One `DrawSurface` class per format; Hercules has its own driver, the rest set the mode by BIOS or VESA
  (`DOS/BIOSVid.cpp:77-240`). The surface addresses VRAM through a per-line pointer table.
- Where the mouse driver cannot draw, MicroWeb draws the pointer (`useMouseDriverCursor`).
- A refused mode is a fatal error (`BIOSVid.cpp:85-89`).

## 7. Input and event loop

- One cooperative loop (`App.cpp:119-277`): network and input update, up to 200 ms of page data, up to 200 ms
  of image data, layout, render, UI. No interrupts of its own beyond Ctrl-Break (`DOS/DOSNet.cpp`).
- Mouse by `int 33h`, keys by `kbhit/getch`; loading and rendering break off when input is waiting
  (`DOS/DOSInput.cpp:201-267`).
- UI is nodes of the same kind as the page (`Interface.cpp`). History is URLs only in 512 bytes
  (`App.h:31`, `App.cpp:505-534`); Back fetches again. There is no cache.

## Our changes against those decisions

Commits `c01a549`, `60ec215`, `56ca757`; `tools/microweb/patches/0001-0003`, `tools/microweb/README.md`.

| Change | Verdict | Why |
|---|---|---|
| 800x600 16-colour modes 6Ah and 102h, `DEFAULT.DAT` | follows | new table rows at the end, existing renderer and pack; one 64 KB plane, no banks. Images still cost 1 byte a pixel, and there is more screen to fill |
| Software pointer in `Surf4bpp` | follows, with a cost | same rule as VESA and PC1512. It shifts 32-bit values in a per-pixel loop, slow on an 8088, not measured. Adds 192 bytes to the surface |
| Refused mode falls back to 640x480 | departs | stock stops. Ours is a user-safety choice |
| Saved mode, 800x600 by default on a VGA, `-safe`, `-pick` | departs | stock asks each start. On an 8088 VGA the default is the heavier mode |
| `ChangeMode` without restart | follows | only within one format and one pack, since packs are loaded once |
| F9 page, `mweb:mode=x` links | follows | built with `parser.Write`, and a pseudo-URL like stock's `download://` |
| `Interface::Resize` | departs, small | repeats the layout sums of the interface set-up; the two can drift |
| `MWEB.CFG` (`video=`, `proxy=`), beside the EXE | departs | stock has command line and environment only. `.DAT` files still load from the current directory, so `MWEB` must be run from `C:\MWEB` |
| `proxy=` fallback in `HTTP.cpp` | follows | `HTTP_PROXY` still wins |
| `MTCPCFG` default, `-help` | follows | convenience only |
| Built with Open Watcom v2, not packed | departs | author documents 1.9 |

## What the Pico-side simplifier should produce for this parser

### Headers

- `Content-Type: text/html; charset=utf-8` (or `ISO-8859-1`), under 32 characters. Also accepted:
  `text/plain`, `image/gif|png|jpeg`; `ISO-8859-2`, `Windows-1252` (`Parser.cpp:1188-1242`). Anything else,
  `application/xhtml+xml` included, opens the download page.
- `Content-Length` or chunked. Never zero length. No compression.
- `Location`: absolute, `http://`, under 500 characters. Turn 303 into 302. Follow http-to-https upstream in
  the Pico and do not pass an `https://` Location through.

### Tags handled (`Tags.cpp:42-95`)

| Tags | Attributes read |
|---|---|
| `html head title script style` | none (title text shown in the title bar, 80 chars, `Interface.h:24`) |
| `body` | `bgcolor text link` |
| `h1`-`h6` | `h1 h2` large, `h3`-`h6` medium, all bold |
| `p div section blockquote dt dd center` | |
| `br hr pre` | |
| `b strong i em cite var u code small` | |
| `font` | `size color` (colour ignored in mono) |
| `a` | `href`; `name` is the only jump target, `id` is not (`Parser.cpp:461`) |
| `ul ol menu li` | `ol` is not numbered differently (one handler) |
| `table tr td th` | table `border cellpadding cellspacing bgcolor width`; cell `bgcolor colspan width`. No `rowspan`, `height`, `valign` |
| `img` | `src alt width height ismap` |
| `form` | `action method` |
| `input textarea` | `type value name width checked`; types `submit button text search password checkbox radio` |
| `button select option` | select `name`; option `selected` |
| `meta` | `charset`, or `content=` containing `charset=...` (lower-case text match) |

`align=left|center|right` works on any tag that opens a block or style (`Parser.cpp:439-460`).

Every other tag is ignored **but its text still shows**: strip `noscript`, `svg`, `iframe`, `template` and the
like with their contents. No CSS, no `style=`, no `class`, no `id`.

### Rules the output must keep

1. Remove `script`, `style` and comments. Comments are skipped (`Parser.cpp:901-918`) but cost bytes.
2. **Write `<br>` or `<br />`, never `<br/>`**: the tag name is cut at whitespace only, so `br/` is unknown
   (`Parser.cpp:408-419`). Same for `<hr/>`.
3. Inside a tag use spaces or LF, not CR: the attribute parser does not treat CR as space (`Parser.cpp:1113`).
4. Close every tag, nested properly. Only `li` closes itself (`Tags.cpp:156-165`). An unclosed `p` nests; a
   close tag with no opener is ignored (`Parser.cpp:103-152`). Keep nesting shallow (2 KB stack; no tested
   limit).
5. **Escape every literal `&` as `&amp;`**: after `&` the parser reads to `;` or whitespace and can swallow a
   following `<` (`Parser.cpp:798-803,889-899`).
6. Text: only ASCII and U+0080-U+017F render; anything else prints `?` (`Parser.cpp:500-523`). Transliterate
   curly quotes, dashes, ellipsis, euro. Named entities are `quot amp lt gt nbsp bull laquo raquo` and the
   Latin-1 set (`Parser.cpp:162-269`); `apos mdash ndash hellip rsquo` show literally.
7. A tag with all its attributes under 2,559 bytes (`Parser.h:123`), attributes under 1,023
   (`Parser.h:44`). Longer is cut and the tail read as a new tag.
8. **URLs under about 500 characters after resolving against the page.** `URL` copies with `strcpy` into 512
   bytes (`URL.h:26-52`): a longer one overruns memory. Drop `data:`, `javascript:`, `mailto:`; they are
   treated as relative paths (`URL.cpp:55-70`).
9. A query-only link (`?q=1`) keeps the trailing `/` form, `dir/?q=1`, not `dir/page?q=1`
   (`URL.cpp:96-180`): make hrefs absolute.
10. Tables: content outside a cell is dropped, captions included (`Parser.cpp:296-324`). Rows x columns under
    2,000, or the cell grid allocation fails and the page stops (`Nodes/Table.cpp:120`). Prefer no layout
    tables: they delay drawing.
11. Spaces: keep the space at the end of a text run, before a tag. A space that starts a run after a tag is
    dropped (`Parser.cpp:806-824`).

### Forms: what actually gets sent

- Only text/password fields, checked boxes/radios and selects (`Nodes/Form.cpp:39-79`).
- **`type=hidden` inputs are dropped** (`Tags.cpp:395-398,418-449`), so hidden search parameters and login
  tokens are lost. The Pico would have to hold them and add them back.
- **A select sends the option's text, not its `value`** (`Form.cpp:63-70`, `Tags.cpp:691-713`).
- Field values are cut at 79 characters (`Nodes/Field.cpp:96-108`). Spaces become `+`; nothing else is URL
  encoded (`Form.cpp:124-131`). Submit button name and value are not sent. A submit input with no `value`
  shows nothing. `textarea` is a one-line field and its contents print as page text.

### Images and page size

- Send GIF, one frame, frame equal to screen size, at most 640 wide, **always with `width` and `height`**.
- Height at most 1,637 (the line table must fit one 8 KB chunk). Smaller is far cheaper: 640x480 is about
  300 KB of RAM, more than conventional memory is likely to have free. 320x240 is about 78 KB.
- There is no fixed page size limit: the page ends where memory does. RAM per node and the free memory on
  our card are **unknown**; measure with `m` on a few pages before picking a page budget.

## Against the browser design doc

- "Why fonts **and colours** come per data pack": colours do not; they are compiled in (section 1).
- "Page budget ~1 MB" and "640x480 images" (retroweb's `ie_win98` profile) do not suit this program without
  EMS: a single 640x480 image is about 300 KB, and XMS is not reclaimed between pages.
- "Pages come back as `http://`; the proxy fetches `https://` upstream": with the proxy setting, MicroWeb
  sends `http://` for an https page, and the firmware fetches plain HTTP unless the line says `https://`
  (`C:\bs\src\src\proxy\proxy_http.c:484-506`). The Pico has to decide to upgrade.
- "Logins work without the 5160 knowing": cookies can live in the Pico, but hidden form fields are dropped and
  303 is not followed (both fixable in the simplifier).
- "Pack the release the same way" (LZEXE): the released 2.1 EXE is `LZ91` with nothing after the packed load
  module; ours carries about 70 KB of overlay sections after its load module. Whether LZEXE keeps those is
  **not tested**, and is unlikely to be safe to assume.
- `tools/microweb/README.md` says the fork is "to be offered back upstream"; the release rule (12-21) says not
  on its own.

## Not read

`Node.cpp` (mostly), `Style.cpp`, `Nodes/` `Scroll CheckBox Button Status ListItem Block StyNode Section`,
`Draw/Surf*.cpp`, the other DOS surface drivers beyond the parts cited, the JPEG decoder's internals,
`tools/FontGen.cpp`, `ImageGen.cpp`, `MouseGen.cpp`, `src/Windows/`, mTCP.
