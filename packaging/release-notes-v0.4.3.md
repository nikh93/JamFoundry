<p align="center"><img src="https://raw.githubusercontent.com/nikh93/JamFoundry/main/packaging/icon/logo-wide.png" width="480" alt="JamFoundry"></p>

0.4.3 makes JamFoundry run more smoothly on slower computers, adds problem reports for sound issues and adds MIDI export.

## Fixed

- **Crackling after stopping a band.** In projects with band guitars, CPU load rose several times over after stopping and during guitar rests, and slower computers crackled constantly, even with a larger buffer. Fixed. The sound is unchanged.
- **Dropout counter.** *Aussetzer* in the status bar now also counts audio blocks that took longer to compute than they last, and the log names the track that caused it.

## New

- **Recordings are frozen as you record.** A recording is saved with amp and effects, as you heard it, and plays back as a finished file (❄ in the track header). The amp no longer runs for it on every playback. JamFoundry also keeps the dry guitar signal next to it.
- **Change the sound afterwards.** Click ❄ to unfreeze the track. The dry signal then plays through the track's effect chain, and you can change amp and effects. Freeze it again and the new sound is rendered once. Re-amping also uses the dry signal.
- **Background freezing.** Imported audio on a track with its own effect chain is rendered automatically after playback has been stopped for two seconds. Playing, recording or editing cancels the render. You can turn this off under *Ordner & Programme → Spuren einfrieren*.
- **Problem reports.** In the *Diagnose* window you can record a sound problem (up to 3 minutes, with a marker for the moment it happens), report the last 30 seconds, or export only the log. JamFoundry saves one ZIP file in *Dokumente/JamFoundry/Problemberichte* with the audio, the dry input, the processing time of every track, CPU load and a likely cause. Nothing is uploaded automatically.
- **MIDI export.** *Export → MIDI-Datei* saves your MIDI and drum tracks as a standard MIDI file with tempo and time signature. Drums use General MIDI notes on channel 10. Instruments and effects are not included.
- **Export menu explained.** Each export option (mix, stems, MIDI, selected track) now has a short description of what it contains and what it is for.

## Good to know

- Each new recording also saves its dry signal as a second (mono) file, so projects take more disk space.
- Recordings from older projects and imported audio have no dry signal and play back as before.

## Download

| | |
| --- | --- |
| Windows, installer | `JamFoundry-v0.4.3-setup.exe` |
| Windows, portable | `JamFoundry-v0.4.3-win64.zip` |
| Linux x86_64 | `JamFoundry-v0.4.3-x86_64.AppImage` or `JamFoundry-v0.4.3-linux-x86_64.tar.gz` |

The Windows installer is not code-signed. At the SmartScreen warning choose *More info*, then *Run anyway*. On Linux, Windows-only plugins need Wine (Staging). The interface is in German.

**Coming from Ton of Able:** JamFoundry starts with fresh settings, and projects saved with Ton of Able do not open in it. The installer updates an existing Ton of Able installation in its folder. If you still need old projects, keep the portable ZIP of Ton of Able 0.3.0.
