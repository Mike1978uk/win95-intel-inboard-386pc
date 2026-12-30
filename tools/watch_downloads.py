"""Record GitHub's download and page-view counts, and show what moved since the last run.

    python tools/watch_downloads.py          # record and compare
    python tools/watch_downloads.py --show   # compare only, record nothing

GitHub counts downloads of release files only. For files in dist/ it gives page views over
the last 14 days, so those can also go down. Needs the gh command, signed in as the owner.
"""
import csv, datetime, json, os, subprocess, sys

REPO = 'Mike1978uk/win95-intel-inboard-386pc'
LOG = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'docs', 'downloads.csv')

def gh(path):
    return json.loads(subprocess.run(['gh', 'api', f'repos/{REPO}/{path}'], capture_output=True, encoding='utf8', check=True).stdout)

now = {}
for rel in gh('releases?per_page=100'):
    for a in rel['assets']:
        now['download', a['name']] = a['download_count']
for p in gh('traffic/popular/paths'):
    if '/dist' in p['path'] or p['path'] == '/' + REPO:
        now['views 14d', p['path'].replace('/' + REPO, '') or '/'] = p['count']
for r in gh('traffic/popular/referrers'):
    now['from 14d', r['referrer']] = r['count']

rows = list(csv.reader(open(LOG, encoding='utf8'))) if os.path.exists(LOG) else [['date', 'kind', 'name', 'count']]
last = {}
for date, kind, name, count in rows[1:]:
    last[kind, name] = (int(count), date)

moved = 0
for key, n in sorted(now.items()):
    was, date = last.get(key, (0, 'never'))
    if n != was:
        moved += 1
        print(f'{key[0]:10} {key[1]}: {was} -> {n}  (last {date})')
print(f'{moved} count(s) moved' if moved else 'nothing moved')

if '--show' not in sys.argv and moved:
    today = datetime.date.today().isoformat()
    rows += [[today, k[0], k[1], n] for k, n in sorted(now.items()) if last.get(k, (0,))[0] != n]
    with open(LOG, 'w', newline='', encoding='utf8') as f:
        csv.writer(f, lineterminator='\n').writerows(rows)
