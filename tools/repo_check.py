"""Repository showcase check (repo-hygiene section 11). Read-only.

Run from the repo root:  python tools/repo_check.py [--issues]

1. Every dist/ folder has a README.md and is listed in dist/README.md.
2. Every md5 written next to a dist/ file name in dist/*/README.md or FIXES.md
   matches a file in dist/ (catches a README left behind by a newer build).
3. Every file under dist/retired/ is retired: no FIXES.md download link
   points into it without a "RETIRED" heading above it.
4. --issues: open issues whose first line is not a status block, or whose
   block is older than the newest comment (needs gh).
"""
import hashlib, json, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
problems = []


def md5(path):
    with open(path, 'rb') as f:
        return hashlib.md5(f.read()).hexdigest()


def read(path):
    with open(path, encoding='utf-8', errors='replace') as f:
        return f.read()


dist = os.path.join(ROOT, 'dist')
index = read(os.path.join(dist, 'README.md'))
dist_hashes = {}
for dirpath, _, files in os.walk(dist):
    for name in files:
        if name.lower().endswith('.md'):
            continue
        dist_hashes.setdefault(md5(os.path.join(dirpath, name)), []).append(
            os.path.relpath(os.path.join(dirpath, name), ROOT))

for entry in sorted(os.listdir(dist)):
    if not os.path.isdir(os.path.join(dist, entry)):
        continue
    if not os.path.exists(os.path.join(dist, entry, 'README.md')):
        problems.append(f'dist/{entry}/ has no README.md')
    if f'({entry}/)' not in index:
        problems.append(f'dist/{entry}/ is not listed in dist/README.md')

# A full 32-digit md5 on a line that names a file which exists in dist/.
dist_names = {os.path.basename(p).upper() for ps in dist_hashes.values() for p in ps}
md_files = [os.path.join(ROOT, 'FIXES.md')]
for dirpath, _, files in os.walk(dist):
    md_files += [os.path.join(dirpath, n) for n in files if n == 'README.md']
for path in md_files:
    for lineno, line in enumerate(read(path).splitlines(), 1):
        if re.search(r'supersede|was |previous|old |before|original|stock', line, re.I):
            continue
        names = {n.upper() for n in re.findall(r'[A-Za-z0-9_]+\.(?:VXD|DRV|MPD|PDR|SYS|EXE|COM|DLL|INF|UF2|BIN)', line)}
        if not names & dist_names:
            continue
        for h in re.findall(r'\b[0-9a-fA-F]{32}\b', line):
            if h.lower() not in dist_hashes:
                problems.append(f'{os.path.relpath(path, ROOT)}:{lineno}: md5 {h} matches no file in dist/')

fixes = read(os.path.join(ROOT, 'FIXES.md'))
heading = ''
for line in fixes.splitlines():
    if line.startswith('#'):
        heading = line
    if '/dist/retired/' in line and 'raw/' in line and 'RETIRED' not in heading.upper():
        problems.append(f'FIXES.md links a retired file under a live heading: {heading.strip()}')

if '--issues' in sys.argv:
    out = subprocess.run(['gh', 'issue', 'list', '--state', 'open', '--limit', '200',
                          '--json', 'number,title,body,comments'],
                         capture_output=True, text=True, cwd=ROOT, encoding='utf-8')
    for issue in json.loads(out.stdout or '[]'):
        first = (issue['body'] or '').replace('\r\n', '\n').split('\n')[0]
        newest = max((c['createdAt'][:10] for c in issue['comments']), default=None)
        m = re.match(r'>\s*###\s*Status\D*(\d{4}-\d{2}-\d{2})', first)
        if not m:
            if newest:
                problems.append(f"#{issue['number']} has comments but no status block: {issue['title'][:60]}")
        elif newest and m.group(1) < newest:
            problems.append(f"#{issue['number']} status block {m.group(1)} is older than its newest comment {newest}")

for p in problems:
    print(p)
print(f'{len(problems)} problem(s)')
sys.exit(1 if problems else 0)
