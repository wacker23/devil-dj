# Devil-DJ beta: for testers

Thanks for testing Devil-DJ before version 1.0. This page covers installing it, what to try, and how to tell us what went wrong.

## Install

1. Download `Devil-DJ-<version>-setup.exe` from the release page you were sent (github.com/wacker23/devil-dj/releases).
2. Run it. Windows may say "Windows protected your PC", because the beta installer isn't signed yet. Choose **More info > Run anyway**.
3. Devil-DJ installs for your Windows user only, so it needs no administrator rights. The setup guide at the first start helps you pick your sound output and your music folder.

New beta versions are offered inside the app within a day: the status line says so, and **Options > Download Devil-DJ ...** appears. Close Devil-DJ, then run the new installer over the old one. Your library and settings stay.

## What to try

Use it the way you'd really DJ, for at least one long session. Everything works from the keyboard, the mouse or a touchscreen; no controller is needed.

- Import a folder of your own music and let it analyse (BPM, key, waveforms).
- Mix two decks: sync, hot cues, loops, effects. Hold **Ctrl + /** to see every key.
- Try Automix, the Track Matcher's next-track suggestions, the sampler and recording.
- If you make music: the Beat Maker and Code Beat tabs.

The user guide is in **Options > User guide**.

## When something goes wrong

- **Devil-DJ closes by itself:** at the next start it asks to send a report.
  1. Choose **Send a report...**. Devil-DJ makes a zip, shows it in Explorer, and opens a new GitHub issue in your browser.
  2. Write what you were doing, drag the zip into the box, and press **Create**.
  3. You need a free GitHub account. You can open the zip first to see what it holds.
- **Anything else** (wrong BPM, a glitch, a confusing screen): **Options > Report a problem...** does the same, without a crash file. A screenshot helps a lot.
- Sound crackles? Press **F12**. The overlay shows CPU use and dropouts, so include a screenshot of it.

Please also say what's good. Knowing what to keep matters as much as knowing what to fix.

## Privacy

Devil-DJ never sends anything by itself:

- Once a day it asks GitHub whether there's a newer version. You can turn that off in the Options menu.
- Reports go out only when you post the issue yourself.
- The report's log names the tracks you loaded. Your Windows user name is taken out of it.
