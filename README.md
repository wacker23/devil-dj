# Devil-DJ

A Windows DJ application in C++20 / JUCE 8: a full DJ engine (decks, library, analysis, cues, loops, FX, sampler, stems, recording, Automix), a built-in Beat Maker, and a live-coding Code Beat deck — all playable without a DJ controller.

- New here? Read `START_HERE.md`.
- Working on the code (human or Claude Code)? Read `CLAUDE.md`, then `docs/PLAN.md`.

| Document | Contents |
| --- | --- |
| `docs/PLAN.md` | Phased task list with acceptance criteria |
| `docs/ARCHITECTURE.md` | Threads, engine, DSP, analysis, database schema, budgets |
| `docs/CODEBEAT_SPEC.md` | Live-coding language and runtime |
| `docs/BEATMAKER_SPEC.md` | Beat Maker model, sequencer, synths |
| `docs/MATCHER_SPEC.md` | Track Matcher: what to play next, personal AI, Smart Sort |
| `docs/KEYMAP.md` | Default keyboard and mouse bindings |
| `docs/LICENSES.md` | Dependency licence policy |
| `docs/DEVLOG.md` | One entry per finished task |

Status: Phases 0-7 built (Phase 7: the core six for the 2026-11-29 deadline); Phase 8 (installable build) in progress.

## Installer (P8-06)

```powershell
tools\build_installer.ps1
```

Builds Release, writes `THIRD_PARTY_NOTICES.txt` and compiles `installer\DevilDJ.iss` with Inno Setup 6 into `build\windows-x64\installer\Devil-DJ-<version>-setup.exe`. Use `-SkipBuild` to skip the build step.

The installer:
- is per-user: no admin rights, installed to `%LOCALAPPDATA%\Programs\Devil-DJ`;
- adds a Start menu entry, and a desktop one if you tick it;
- opens `.ddjbeat` files in Devil-DJ.

The uninstaller asks before deleting the library and settings; a silent uninstall keeps them. `Documents\Devil-DJ` is never touched.

## User guide

[docs/user-guide](docs/user-guide/README.md): getting started, keys, the Beat Maker, a Code Beat tutorial, and a tour of the other features. `tools/make_user_guide.py` turns it into the HTML pages the installer ships, which Options > User guide opens.
