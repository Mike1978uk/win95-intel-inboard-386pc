"""Write features/progress.md from the GitHub issues: what is being worked on (each open issue's
status block) and what is finished (closed issues). Issues are the public record; docs/worklist.md
stays the detailed plan. Rerun after any issue status change:  python tools/progress_page.py"""
import json, os, re, subprocess

REPO = 'Mike1978uk/win95-intel-inboard-386pc'
OUT = os.path.join(os.path.dirname(__file__), '..', 'features', 'progress.md')

# Component for each open issue; an issue not listed goes under "Other".
GROUPS = [
    ('Graphics and DirectX', [49, 58, 60, 47]),
    ('Disks, SCSI and floppy', [61, 52, 51, 18]),
    ('Network', [50]),
    ('Whole-machine speed', [57, 43, 41]),
]


def gh(*args):
    return json.loads(subprocess.run(['gh', *args], capture_output=True, text=True,
                                      encoding='utf-8', check=True).stdout)


def status(body):
    """The status block's text, without its heading, as one paragraph."""
    lines = body.replace('\r\n', '\n').split('\n')
    if not lines or not re.match(r'>\s*###\s*Status', lines[0]):
        return '', ''
    date = re.search(r'\d{4}-\d{2}-\d{2}', lines[0])
    text = []
    for l in lines[1:]:
        if not l.startswith('>'):
            break
        l = l[1:].strip()
        if not l:
            if text:
                break
            continue
        text.append(l)
    return ' '.join(text).replace('|', '\\|'), date.group(0) if date else ''


def cell(s):
    return s.replace('|', '\\|')


open_issues = {i['number']: i for i in gh('issue', 'list', '--repo', REPO, '--state', 'open',
                                          '--limit', '200', '--json', 'number,title,body,url')}
closed = gh('issue', 'list', '--repo', REPO, '--state', 'closed', '--limit', '500',
            '--json', 'number,title,closedAt,stateReason,url')

out = ['# Progress: what is being worked on, and what is done', '',
       'Generated from the [GitHub issues](https://github.com/%s/issues) by `tools/progress_page.py`;' % REPO,
       'each line is the issue\'s own status block. The detailed plan, in the project\'s shorthand, is',
       '[`docs/worklist.md`](../docs/worklist.md), and finished plan items are in',
       '[`docs/worklist_done.md`](../docs/worklist_done.md).', '',
       '## Being worked on', '']
seen = set()
groups = GROUPS + [('Other', sorted(set(open_issues) - {n for _, ns in GROUPS for n in ns}, reverse=True))]
for name, nums in groups:
    rows = [open_issues[n] for n in nums if n in open_issues]
    if not rows:
        continue
    out += ['### ' + name, '', '| Issue | Where it stands | Updated |', '|---|---|---|']
    for i in rows:
        s, d = status(i['body'])
        out.append('| [#%d %s](%s) | %s | %s |' % (i['number'], cell(i['title']), i['url'], s or 'No status yet.', d))
        seen.add(i['number'])
    out.append('')

done = [i for i in closed if i['stateReason'] == 'COMPLETED']
dropped = [i for i in closed if i['stateReason'] != 'COMPLETED']
for title, rows in (('## Done', done), ('## Closed without doing', dropped)):
    out += [title, '', '| Closed | Issue |', '|---|---|']
    for i in sorted(rows, key=lambda i: (i['closedAt'], i['number']), reverse=True):
        out.append('| %s | [#%d %s](%s) |' % (i['closedAt'][:10], i['number'], cell(i['title']), i['url']))
    out.append('')

t = '\n'.join(out).rstrip() + '\n'
open(OUT + '.tmp', 'w', encoding='utf-8', newline='\n').write(t)
os.replace(OUT + '.tmp', OUT)
print('open %d, done %d, closed without doing %d' % (len(seen), len(done), len(dropped)))
