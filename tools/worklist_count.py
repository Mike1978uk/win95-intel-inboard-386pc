#!/usr/bin/env python3
"""Count open work-list items per section, current and Later.

  python tools/worklist_count.py [git-revision]     default: the file on disk
"""
import subprocess
import sys

if len(sys.argv) > 1:
    text = subprocess.run(['git', 'show', sys.argv[1] + ':docs/worklist.md'],
                          capture_output=True, check=True).stdout.decode('utf-8')
else:
    text = open('docs/worklist.md', encoding='utf-8').read()

rows, section, later = {}, None, False
for line in text.splitlines():
    if line.startswith('## '):
        section, later = line[3:], False
    elif line.startswith('### '):
        later = 'later' in line.lower()
    elif section and line.startswith('- [ ] '):
        rows.setdefault(section, [0, 0])[later] += 1
for name, (now, after) in rows.items():
    print(f'{now:4} current {after:4} later  {name}')
now, after = (sum(r[i] for r in rows.values()) for i in (0, 1))
print(f'{now:4} current {after:4} later  = {now + after} open')
