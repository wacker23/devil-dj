# Releasing Devil-DJ (P8-11)

How a version goes from `main` to testers and then to 1.0. Releases live on GitHub: github.com/wacker23/devil-dj/releases. The app's update check (P8-08) and crash reports (P8-10) both use that repository, so it must stay public.

## Versions

- The number is `project(DevilDJ VERSION x.y.z)` in `CMakeLists.txt`. The pre-release label is `DEVILDJ_PRERELEASE` beside it: `rc.1`, `rc.2`, ... during the beta, empty for the final release.
- The app shows `1.0.0-rc.1`, the installer is `Devil-DJ-1.0.0-rc.1-setup.exe`, and the git tag is `v1.0.0-rc.1`. All three come from those two lines, so they always match.
- A release-candidate build also looks for newer **pre-releases** when it checks for updates, so testers get rc.2 when it's out. A final build only looks at final releases.

## Branches

- `main` keeps moving (new work).
- `release/1.0` is cut from `main` for the beta. **Only fixes** go there: each fix is made on `release/1.0` and then merged back into `main`, so nothing is fixed twice or lost.
- No new features, dependencies or settings on `release/1.0`. A feature found missing during the beta goes into the plan's Backlog.

## Making a release candidate

1. On `release/1.0`, set `DEVILDJ_PRERELEASE` (for example `rc.2`), commit "P8-11: 1.0.0-rc.2".
2. Run `tools\make_release.ps1`. It checks that the working tree is clean, builds Release, runs the tests and builds the installer. It writes into `build\release\<version>\`:
   - `Devil-DJ-<version>-setup.exe`, the installer;
   - `Devil-DJ-<version>-symbols.zip`, the exe and its PDB, which is needed to read crash files from that build (**keep it; don't attach it to the release**);
   - `SHA256SUMS.txt`;
   - `release-notes.md`, a draft made from the commits since the last tag.
3. Tag and push: `git tag v1.0.0-rc.2` then `git push origin release/1.0 v1.0.0-rc.2`.
4. On GitHub: **Releases > Draft a new release**.
   - Pick the tag and set the title to "Devil-DJ 1.0.0-rc.2".
   - Paste and edit the notes.
   - Attach the `-setup.exe`.
   - Tick **Set as a pre-release**, then **Publish release**.

## The beta (2 weeks)

- Send testers the release link and `docs/BETA.md`, which covers installing, what to try and how to report.
- Reports arrive as GitHub issues. Crash reports come with a zip: open the `.dmp` in Visual Studio with that version's `symbols.zip` unpacked next to it.
- Fix on `release/1.0` and merge into `main`. Each batch of fixes becomes the next rc. Testers' apps offer it within a day.
- The owner also runs `docs/TESTPLAN.md` on an rc. Its results come back as fixes.

## Version 1.0.0

When an rc has had no new serious issue for the agreed time and the 1.0 gate in `docs/PLAN.md` is met:

1. Set `DEVILDJ_PRERELEASE` empty, commit "P8-11: 1.0.0".
2. Run `tools\make_release.ps1`. Tag `v1.0.0` and push.
3. On GitHub, publish the release **without** "pre-release" ticked. Every installed copy, rc builds included, then offers it.
4. Merge `release/1.0` into `main` and raise `main`'s version (for example 1.1.0 with the label `dev`).

The 1.0 gate also asks for a **signed** installer (P8-07, still waiting on the owner's choice of certificate). Unsigned, testers see SmartScreen's "Windows protected your PC" and choose **More info > Run anyway**.
