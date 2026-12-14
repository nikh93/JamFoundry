<p align="center"><img src="https://raw.githubusercontent.com/nikh93/JamFoundry/main/packaging/icon/logo-wide.png" width="480" alt="JamFoundry"></p>

0.5.0 brings JamFoundry to the Mac, adds interactive tutorials that teach the whole app step by step, saves your sound with each project and shows which pentatonic scale fits the key you are jamming in.

## New

- **JamFoundry for macOS.** A single app for Apple Silicon and Intel, from macOS 11 on, as a DMG. Everything that comes with the other versions is included: all models, IRs and samples, Ton Tuner (also as an Audio Unit for Logic and GarageBand) and the free plugins. The setup assistant knows Core Audio, menus and shortcuts use ⌘, ⌥ and ⇧, and `.tonproj` files open with a double-click.
- **Aggregate devices (Mac).** The setup assistant explains how to send the sound to headphones on another device (for example USB-C headphones while the guitar goes into the interface), opens *Audio MIDI Setup* for you and selects the new device.
- **Tutorials.** A new *Tutorial* button opens a sidebar with a task and its goals. JamFoundry ticks goals off by itself as you work. *Tipp* gives hints one at a time, *Zeig es mir* lights up the controls to use, one after another, and switches views and windows for you. F2, F3 and F4 do the same from the keyboard.
- **22 tutorials included.** From the tour of the app through your sound (amp, pedalboard, plugins, BYOD and Dragonfly), the library and the way from the first loop and the best take to mixing and export, up to groove, practising to a song, keys and MIDI. A new chapter *Weiterführend* covers signal paths beside the chain, compressor and EQ, custom jam tracks, working faster, managing projects, saving CPU and *Modal jammen*. The arrangement tutorials share one song that grows from tutorial to tutorial.
- **Practice without risk.** Tutorials can run in their own practice project with a plain sound. Your project and sound are kept aside and come back afterwards, even if you close the app in between. If you recorded something during practice, JamFoundry offers to save it as a project.
- **Pick up where you left off.** A tutorial that was still open when you quit is offered again on the next start. *Zurück zum letzten Ziel* returns the practice project to the state after the last goal, and *Tutorial neu beginnen* starts over.
- **Share tutorials.** Tutorials are JSON files with text formatting, pictures, animated GIFs, videos and sound examples. Several of them fit in one `.tutorial.zip` package, which you import from the tutorial menu or by dropping it on the window. JamFoundry checks every package before it installs anything. The format is described in `docs/Tutorial-Format.md`.
- **Projects keep their sound.** A project now saves the whole live sound (amp, cabinet, EQ, effect chain and plugins) as well as play position, zoom, scroll position, track height, grid and selected track. Opening it brings all of that back.
- **Save with all files.** *Projekt → Projekt mit allen Dateien speichern unter …* also copies imported audio into the project folder, so you can move or pass it on in one piece.
- **Key display above the tracks.** The toolbar always shows the key at the play position with a matching pentatonic, for example *D Dorisch · A-Moll-Pentatonik im 5. Bund*. When the song moves into a part in another key, the display changes and flashes. A click opens the chord progression editor in that key.
- **Pentatonic tip for church modes.** The chord progression editor and *Jam-Track erstellen* show which minor pentatonic has the same notes as the chosen mode and the fret of its root on the low E string.
- **Drop files into the plugin manager and the library.** Both accept dropped files and `.vst3` folders. The library recognises files by their content, so the same file is never added twice.
- **Plugins found on other computers.** Projects and presets find their VST3 plugins again when they sit in a different folder or on another system.
- **Remote control for AI agents.** Started with `--mcp`, JamFoundry offers an MCP server on your own computer (127.0.0.1 only). Agents such as Claude Code can then use the running app like a person: read its state, click, type, open and save projects, change the sound and answer questions from the manual. See `docs/Automation.md`.

## Fixed

- Switching auto-wah, chorus, delay or reverb on or off with the light in the chain was lost when saving the sound or project, and did not mark the project as changed.
- Projects now find their amp models on another computer as well. If one of your own models is missing, the status bar names it.
- The jam track changes the tempo only in an empty project.
- *+ Songteil* no longer overwrites an intro.
- The drum machine opens the pattern of the selected clip.
- *FX* in the track header selects the track.
- *PITCH* switches only via its light.

## Good to know

- **Mac:** JamFoundry is not notarised by Apple. On the first start, close the warning, then click *Open Anyway* at the bottom of *System Settings → Privacy & Security* (only once). macOS asks for microphone access; allow it, otherwise no guitar signal arrives. Because the app is not signed, macOS asks again after each update. Your own plugins go into `~/Library/Audio/Plug-Ins/VST3`.
- Opening a project now also loads the sound saved with it. Projects from older versions have none and leave your current sound as it is.

## Download

| | |
| --- | --- |
| Windows, installer | `JamFoundry-v0.5.0-setup.exe` |
| Windows, portable | `JamFoundry-v0.5.0-win64.zip` |
| macOS 11 or later (Apple Silicon and Intel) | `JamFoundry-v0.5.0-macos.dmg` |
| Linux x86_64 | `JamFoundry-v0.5.0-x86_64.AppImage` or `JamFoundry-v0.5.0-linux-x86_64.tar.gz` |

`JamFoundry-v0.5.0-macos.zip` is used by the update function on the Mac; to install by hand, take the DMG.

The Windows installer is not code-signed. At the SmartScreen warning choose *More info*, then *Run anyway*. On Linux, Windows-only plugins need Wine (Staging). The interface is in German.

Updating from 0.4.x: *Einstellungen → Updates* installs 0.5.0 with one click. Settings, projects, models, presets and plugins stay untouched.
