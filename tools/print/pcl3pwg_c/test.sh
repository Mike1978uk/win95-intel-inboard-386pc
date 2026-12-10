#!/bin/sh
# Byte-compare the C converter with the Python reference on every capture.
# Needs: python with Pillow, and gcc (set CC to override).
set -u
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../../.." && pwd)
CC=${CC:-gcc}
tmp=${TMPDIR:-/tmp}/pcl3pwg_test.$$
mkdir -p "$tmp"
$CC -std=c99 -Wall -Wextra -O2 -o "$tmp/pcl3pwg" "$here/main.c" "$here/pcl3pwg.c" || exit 2

mkdir -p "$tmp/synth"
python -I "$here/gen_synth.py" "$tmp/synth" || exit 2
inputs="$repo/docs/captures/2026-12-07_print_capture/*.PRN $repo/docs/captures/2026-12-10_bsmon_print/*.PRN $tmp/synth/*.PRN"
fail=0
for f in $inputs; do
  for dpi in 360 300; do
    n=$(basename "$f" .PRN)_$dpi
    python -I "$repo/tools/print/pcl3_to_pwg.py" "$f" "$tmp/$n" --dpi $dpi >"$tmp/$n.log" 2>&1 \
      || { echo "SKIP $n: reference failed: $(tail -1 "$tmp/$n.log")"; continue; }
    "$tmp/pcl3pwg" "$f" "$tmp/$n.c.pwg" --dpi $dpi >"$tmp/$n.c.log" || { echo "FAIL $n: C error"; fail=1; continue; }
    if cmp "$tmp/$n.pwg" "$tmp/$n.c.pwg" >"$tmp/$n.cmp" 2>&1; then
      echo "PASS $n ($(wc -c <"$tmp/$n.pwg") bytes) $(sed 's/.*: //' "$tmp/$n.c.log")"
    else
      echo "FAIL $n: $(cat "$tmp/$n.cmp")"; fail=1
    fi
  done
done
rm -rf "$tmp"
exit $fail
