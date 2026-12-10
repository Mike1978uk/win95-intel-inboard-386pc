# pcl3pwg_c

Streaming C99 port of `../pcl3_to_pwg.py` (HP DeskJet 500C PCL3, modes 0-3 and 9, to PWG raster,
A4, sRGB). Push API: `pcl3pwg_init`, `pcl3pwg_feed` (any chunk size), `pcl3pwg_finish`; output goes
to a callback. One page row at a time, no heap, no stdio. The Python stays the reference.

Test: `./test.sh` (gcc on PATH, or `CC=...`; Python with Pillow). It builds `main.c`, then compares
C and Python output byte for byte for each capture in `docs/captures/2026-12-07_print_capture/`
and for the synthetic jobs from `gen_synth.py`, at 360 and 300 dpi output. Non-zero exit on a difference.

Memory, 360 dpi output: struct 2752 B + work buffer 8192 B (`pcl3pwg_work_size`) = 10944 B.
At 300 dpi output: 9584 B. Code: 3756 B text, Cortex-M33 `-Os`; double arithmetic comes from
libgcc (the Pico SDK maps it to the RP2350 double coprocessor).

Not handled as the Python does: negative `*b#Y`, negative `&a#H`, mid-job `*t#R` after the first row,
short mode 0-2 rows (Python raises IndexError), unknown compression modes (Python raises KeyError).
