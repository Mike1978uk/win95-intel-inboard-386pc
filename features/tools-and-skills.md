# Tools for working on a 1980s machine from a modern PC

The IBM 5160 is a 1983 design; this one carries upgrades from every decade since, up to a BlueSCSI that gives it USB, a standard that arrived over a decade after the machine. Testing on it is still slow: a bad driver hangs it and leaves no log. These are the tools that let the work be done from a modern PC: run programs and copy files on the real machine remotely, read its memory and ports, test changes in emulator test beds first, and keep the method written down.

Last checked against the work: 2027-01-02

**Status:** In daily use for this project. The DOS agent binaries are published; the scripts are in the repo and assume this project's folder layout and machines.

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [V9XAGNT.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dos-agent/V9XAGNT.EXE) · [AGENT.INI](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dos-agent/AGENT.INI) · [WATTCP.CFG](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dos-agent/WATTCP.CFG) · [V9XLOOP.BAT](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dos-agent/V9XLOOP.BAT) · [DOS4GW.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dos-agent/DOS4GW.EXE) | Michael Dale's V9x Remote Agent; its DOS version is our contribution | Remote control of a DOS PC over the network: run programs, copy files | Copy to `C:\V9XREMOT\`, set `allowed_client=` in `AGENT.INI` and your address in `WATTCP.CFG`, load a packet driver, then `CALL C:\V9XREMOT\V9XLOOP.BAT` from `AUTOEXEC.BAT` ([steps](../dist/dos-agent/README.md#install)). Keep it on your own network: it has no password |
| [DOSEND.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dosend/DOSEND.EXE) and [DOSEND.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dosend/DOSEND.VXD) | Ours | Ends a DOS session stuck at `Abort, Retry, Fail?` or at a prompt ([how](../dist/dosend/README.md)) | Keep both in one folder; run `DOSEND`. `DOSEND spare` closes only the hidden session that blocks Start > Shut Down; use it just before shutting down |
| [SCSICACH.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/scsicache/SCSICACH.EXE) | Ours | Lists each SCSI device's cache settings | Run it; it writes `C:\SCSICACH.TXT` |

## The problem

Debugging a driver on a real XT means every try costs a floppy or CF-card swap, and a hang leaves no log. The emulator is fast to iterate in but does not always match the real machine, so changes need a way to be proven on both.

## What we built

| Tool | What it does | Where | Reusable by a visitor |
|---|---|---|---|
| Remote-control agent for DOS (`V9XAGNT.EXE`) | Runs programs, copies files and reads memory, I/O ports, screen and keyboard buffer on the XT over the network, and reboots it. A detached run unloads the agent so the program has the machine to itself. Built on Michael Dale's [V9x Remote Agent](https://github.com/michaeldale/V9x-Remote-Agent); our additions are in its [0.20.0](https://github.com/michaeldale/V9x-Remote-Agent/releases/tag/v0.20.0) release | [`dist/dos-agent/`](../dist/dos-agent/README.md) | Yes: any DOS PC with a packet driver |
| V9x agent for Windows 95 | The same agent's Windows 9x build: exec, files, screenshots and input over TCP. Runs the display-driver benches unattended | [upstream](https://github.com/michaeldale/V9x-Remote-Agent), [host notes](../docs/host_tools.md) | Yes; it is unauthenticated, so keep it off open networks |
| COMrade serial link | Reads and writes memory and ports and transfers files over a serial cable. Original by [@yyzkevin](https://github.com/yyzkevin) (Kevin Moonlight); the Windows 95 build `COMR95.EXE` is Ahmad Byagowi's port | [COMrade](https://github.com/yyzkevin/COMrade), [Open-Source-PC110](https://github.com/ahmadexp/Open-Source-PC110) | Yes |
| Emulator test beds and launcher (`tools/bed_launch.ps1`) | Starts one 86Box VM with pre-flight checks (refuses to launch rather than let Windows raise a dialog, and refuses a bed with leftover start-up fixtures); window scale, log capture, optional automation socket | [`tools/bed_launch.ps1`](../tools/bed_launch.ps1) | Partly: Windows and PowerShell; paths are ours |
| Driver test cycle (`tools/m8_card_cycle.ps1`) | One call per iteration on the real machine: install a display driver under its own name, reboot unattended, wait for it to go idle, run the benchmark, fetch the log and compare with a reference run | [`tools/m8_card_cycle.ps1`](../tools/m8_card_cycle.ps1) | Method yes, script no |
| Repo checker (`tools/repo_check.py`) | Read-only: every `dist/` folder has a README and is listed; every md5 in those READMEs matches a file; retired files are not linked as live; with `--issues`, open issues carry a current status | [`tools/repo_check.py`](../tools/repo_check.py) | Yes: `python tools/repo_check.py` from the repo root |
| Screen grabber and window list (`SHOT.EXE`, `WINLIST.EXE`) | `SHOT` saves the screen or the front window as a BMP, however slow the video card; `WINLIST` lists windows and presses their buttons. They took [the pictures of the 5160](windows95-on-xt.md#on-the-real-machine) | [`tools/winlist/`](../tools/winlist/) | Yes: any Windows 95 PC, no runtime files needed |
| Boot menu (`tools/bootmenu/`) | `CONFIG.SYS`/`AUTOEXEC.BAT` with FULL, LEAN, OFFLINE and SAFE choices | [`tools/bootmenu/`](../tools/bootmenu/) | Yes: copy the files |
| Host tools list | Compilers, disassemblers and utilities installed for the work, each with its limits | [`docs/host_tools.md`](../docs/host_tools.md) | Reference |

### Three Claude Code skills

[Claude Code](https://claude.com/claude-code) skills are written instructions the assistant loads when a task matches. These three are in [`.claude/skills/`](../.claude/skills/); each holds an approach that was already worked out the hard way, so a new session does not re-derive it.

| Skill | What it is for |
|---|---|
| [`inboard-hw-debug`](../.claude/skills/inboard-hw-debug/SKILL.md) | A numbered list of diagnostic techniques for emulator and real-hardware bugs (boot hangs, timing, device not found), including corrections to its own earlier conclusions |
| [`win9x-dma-driver-audit`](../.claude/skills/win9x-dma-driver-audit/SKILL.md) | Finding Windows 9x drivers whose DMA buffer is outside the machine's reach, the "works but the data is wrong" bug |
| [`repo-hygiene`](../.claude/skills/repo-hygiene/SKILL.md) | Keeping the repository legible: short commit messages, a clean status, current issues, every shipped fix published |

## Results

- The DOS agent 0.20.1 was tested on the real 5160 on 2026-11-30: [results](../docs/captures/2026-11-30_v9x_dos_0201_card/README.md).
- A tray-icon option from this project, `tray_flash=0`, is in the Windows agent: with it, 2 taskbar redraws in 20 s busy against 53 without ([README](../docs/archive/README_2026_12_06.md#other-projects)).
- COMrade measurements were how the LS-120 keyboard cause was proven on the live machine ([ledger](../docs/contributor_input_ledger.md)).

## Try it

Start with [`dist/dos-agent/`](../dist/dos-agent/README.md): it needs a DOS machine with a network packet driver and a host PC running the agent's control script. Other tools: read the header of the script first; most take parameters and refuse to run when a check fails.

## How it was done

- Open-source parts are credited and kept in step with upstream: a Watt-32 TCP/IP bug found here was [fixed upstream](https://github.com/gvanem/Watt-32/issues/133); the DOS agent changes went to Michael Dale's repository ([PR #2](https://github.com/michaeldale/V9x-Remote-Agent/pull/2)).
- Every driver change is checked on the real machine, with an idle check first so a benchmark is not run while start-up programs still work ([`m8_card_cycle.ps1`](../tools/m8_card_cycle.ps1) header).
- Sources and what each gave: [`docs/resources_and_sources.md`](../docs/resources_and_sources.md).

## Not done yet / not tested

- The scripts are not packaged for other machines; paths and addresses are this project's.

## Links

[`dist/dos-agent/`](../dist/dos-agent/README.md) | [`tools/`](../tools/) | [`.claude/skills/`](../.claude/skills/) | [host_tools.md](../docs/host_tools.md) | [resources_and_sources.md](../docs/resources_and_sources.md)
