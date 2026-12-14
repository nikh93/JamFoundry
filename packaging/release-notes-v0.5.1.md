<p align="center"><img src="https://raw.githubusercontent.com/nikh93/JamFoundry/main/packaging/icon/logo-wide.png" width="480" alt="JamFoundry"></p>

0.5.1 finds new plugins by itself, lets you go straight on to the next tutorial and makes sure only one JamFoundry runs at a time.

## New

- **New plugins are found at start.** JamFoundry now checks plugin files it does not know yet in its search folders every time it starts, quietly in the background. Plugins that come with an update or the installer, or that you copy into a search folder, show up without *Alle neu suchen*. Files it already knows or reported as faulty are not checked again.
- **One JamFoundry at a time.** If JamFoundry is already open, a second start asks *JamFoundry läuft bereits*. *Alte Instanz beenden* closes the running one and starts again; it saves your project and sound as on every quit. *Abbrechen* brings the running one to the front.
- **Straight on to the next tutorial.** At the end of a tutorial in a practice project, *Als Nächstes* now asks *Weiter zum nächsten Tutorial?* *Ja, weiter* is preselected and starts it. *Zurück zu meinem Projekt* brings back your project and sound.

## Fixed

- After installing over an earlier version, the plugin manager listed only some of the included plugins (for example no BYOD, Dragonfly or Ton Tuner) until you clicked *Alle neu suchen*.
- Plugins in a *plugins* folder next to the program were listed twice in the plugin manager. *Alle neu suchen* tidies up the list once.
- A tutorial goal that needs a plugin was skipped when the plugin was installed but not searched for yet. Now JamFoundry searches first and skips the goal only if the plugin is really missing.
- *Als Nächstes* at the end of a tutorial showed *Übung verlassen* while the next tutorial was already starting. You had to press *Später* to go on.

## Download

| | |
| --- | --- |
| Windows, installer | `JamFoundry-v0.5.1-setup.exe` |
| Windows, portable | `JamFoundry-v0.5.1-win64.zip` |
| macOS 11 or later (Apple Silicon and Intel) | `JamFoundry-v0.5.1-macos.dmg` |
| Linux x86_64 | `JamFoundry-v0.5.1-x86_64.AppImage` or `JamFoundry-v0.5.1-linux-x86_64.tar.gz` |

`JamFoundry-v0.5.1-macos.zip` is used by the update function on the Mac; to install by hand, take the DMG.

The Windows installer is not code-signed. At the SmartScreen warning choose *More info*, then *Run anyway*. On the Mac, JamFoundry is not notarised: on the first start after the update, confirm *Open Anyway* under *System Settings → Privacy & Security*. On Linux, Windows-only plugins need Wine (Staging). The interface is in German.

Updating from 0.4.1 or later: *Einstellungen → Updates* installs 0.5.1 with one click. Settings, projects, models, presets and plugins stay untouched.
