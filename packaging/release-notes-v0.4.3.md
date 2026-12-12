<p align="center"><img src="https://raw.githubusercontent.com/nikh93/JamFoundry/main/packaging/icon/logo-wide.png" width="480" alt="JamFoundry"></p>

This version is about keeping the sound clean on slower computers. Recordings no longer run through the amp on every playback, a hidden cause of crackling is gone, and if something still sounds wrong, JamFoundry can now capture the problem in one file you can send. Also new: MIDI export.

## New in 0.4.3

- **Recordings are frozen right away.** Every recording is saved the way you heard it, with amp and effects, and plays back as a finished file (❄ in the track header). The sound is computed once, while you play. Next to it JamFoundry keeps your dry guitar signal; for the rig track it also remembers the rig sound you recorded with.
- **Change the sound afterwards.** Click ❄ to unfreeze: the dry original then plays through the track's effect chain, and you can change amp and effects. Freeze again and the track is rendered once with the new chain, or simply plays the recording again if nothing changed. Cutting, moving and takes do not unfreeze. Re-amping uses the dry original.
- **Tracks freeze by themselves.** Audio tracks with their own effect chain are rendered in the background once playback has rested for two seconds. You never hear it: playing, recording and editing interrupt it. Can be switched off under *Ordner & Programme*.
- **No more crackling after stopping a band.** With band guitars in a project, the CPU load could rise several times over after stopping or during guitar rests, and slower computers crackled constantly, even with a larger buffer. Fixed, without any change to the sound.
- **Problem reports.** The *Diagnose* window can record a sound problem (up to 3 minutes, with a marker for “now you can hear it”), save the last 30 seconds after the fact, or export only the log. The result is one ZIP file in *Dokumente/JamFoundry/Problemberichte* with what was heard, the dry input, per-block timings for every track, CPU load and a summary of the likely cause. Nothing is uploaded; send it by e-mail or messenger. While recording, a small overlay shows the time with *Abbrechen* and *Report speichern*.
- **Dropout counter.** *Aussetzer* in the status bar now also counts blocks that took longer to compute than they last, and the log names the cause.
- **MIDI export.** *Export → MIDI-Datei* writes a standard MIDI file with your MIDI and drum tracks, one track each with its name, including tempo and time signature. Drums use General MIDI notes on channel 10, with swing and humanize as played. Sound and effects are not part of the file.

**Note:** Recordings from older projects and imported audio have no dry original and play as before. Each new recording stores a second (mono) file for the original, so projects take more space.

## What it does

| | |
| --- | --- |
| Live rig | NAM amps and pedals, cabinet IRs, EQ, drive, wah, compressor, chorus, delay, reverb and pitch shifting in a chain you can reorder and route freely |
| Plugins | VST3 effects and instruments anywhere in the chain; a tuner and a few free reverbs and delays are included |
| Recording | Several tracks at once, loop recording with takes, punch-in, latency compensation |
| Editing | Cut, fade, time-stretch and transpose clips; sends, track freezing, MIDI piano roll |
| Backing | Chord generator, jam tracks, drum machine with sampled acoustic kits |
| Export | Mix, loop range, stems or MIDI |

## Download

| | |
| --- | --- |
| Windows, installer | `JamFoundry-v0.4.3-setup.exe` |
| Windows, portable | `JamFoundry-v0.4.3-win64.zip` |
| Linux x86_64 | `JamFoundry-v0.4.3-x86_64.AppImage` or `JamFoundry-v0.4.3-linux-x86_64.tar.gz` |

The Windows installer is not code-signed. At the SmartScreen warning choose *More info*, then *Run anyway*. On Linux, Windows-only plugins need Wine (Staging). The interface is in German.

**Coming from Ton of Able:** JamFoundry starts with fresh settings, and projects saved with Ton of Able do not open in it. The installer updates an existing Ton of Able installation in its folder, so if you still need old projects, keep the portable ZIP of Ton of Able 0.3.0 around.
