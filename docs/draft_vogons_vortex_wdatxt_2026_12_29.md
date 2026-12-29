# Post to Vortex286 (approved by the owner 2026-12-29)

https://www.vogons.org/viewtopic.php?t=112093

```
@Vortex286 A quick update on the WDATXT-FASST: it now works in 86Box, thanks to your board tracing and for pointing us to its BIOS. DOS starts from its own BIOS 3.33 in all four transfer modes, and the 1993 SST DOS drivers work with it too.

I've offered it to 86Box, with credit to you: https://github.com/86Box/86Box/pull/10682

It has only been tested in the emulator, so anything you notice that differs from your real card would be a big help. Two things I couldn't settle from the documents:
- What do W1 13-14 and 15-16 do, if anything?
- The BIOS also looks for a card at 350h and 360h. Do you know which cards those are?

The CEI 3Plus is next. DOS and Windows 95 drivers for the cards come after that, though I can't promise when.

As before, this work is done with the help of an LLM, Claude Code; that includes this post.

Thank you for your continued input, this card would not be there without it.

Mike
```
