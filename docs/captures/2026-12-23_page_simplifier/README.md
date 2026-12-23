# Pages cut down on the BlueSCSI for MicroWeb (2026-12-23)

The proxy (firmware 0087) leaves out what [MicroWeb](https://github.com/jhhoward/MicroWeb) does not draw, before the page
crosses the slow bus: scripts, styles, comments, unknown tags and attributes. Words, links, forms and images stay.
Only a client calling itself MicroWeb gets this; every other client gets the page as sent.

## On the 5160

Fetched over HTTPS through the BlueSCSI, wired network, with `RAWGET.EXE` giving MicroWeb's name:

| Page | As sent | Simplified |
|---|---|---|
| Wikipedia, IBM Personal Computer XT | 344,219 B | 72,521 B |
| BBC News | 1,141,279 B | 98,893 B |
| Hacker News | not fetched | 16,255 B |
| GitHub, jhhoward/MicroWeb | 260,552 B | 22,943 B |

"As sent" came with another client name, or before the fixes below. Bytes are what `RAWGET` received, headers and chunk
sizes included. Not yet looked at in MicroWeb itself.

## Two faults the card found

- **Large sites were not simplified at first** (`btui11`): they send 5 to 10 KB of reply headers, more than the proxy holds,
  so it passed the reply on untouched. Headers MicroWeb does not read are now dropped as they arrive.
- **GitHub sends its page in chunks** although asked not to (HTTP/1.0). They are now undone first.

## On a PC

- 8 real pages: 2.0 to 11.8 times smaller; visible text, links and number of images the same before and after.
- 60,000 random broken pages: the same output however the input is split, no memory fault.
- Undoing chunks: GitHub's page split at random 200 ways, always the same as Python's decoding.
