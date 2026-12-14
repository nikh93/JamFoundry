# Bundled third-party plugins

The release workflows take these files from here, so deleting an old GitHub release loses nothing.

- `windows/`: everything in it goes next to `JamFoundry.exe` in the Windows package (ZIP and installer). Today that is BYOD, Valhalla Supermassive and its factory presets (`Supermassive-Presets`, which the installer copies to ProgramData). To bundle another Windows VST3, drop it in this folder.
- The Linux package takes `ValhallaSupermassive.vst3` and `Supermassive-Presets` from `windows/` and runs Supermassive through yabridge.
- `macos/` (create it when needed): every `.vst3` in it goes into `JamFoundry.app/Contents/PlugIns` of the macOS package (`tools/mac/bundle.sh`). Only for Mac plugins the makers do not offer as a plain download and allow to redistribute - Valhalla Supermassive for the Mac is not in it until Valhalla agrees; the Mac read-me points to its download page instead.
- The macOS package downloads the Mac builds of BYOD and TONE3000 from their GitHub releases and builds Dragonfly Reverb from its source for Apple Silicon and Intel (its Mac release is Intel only) - `tools/mac/fetch-plugins.sh`, same versions as Linux. A plugin without a Mac download is reported as a warning in the workflow and left out.
- Licence texts that cannot be downloaded at build time are in `packaging/licenses/`. `QUELLCODE.txt` there names each bundled plugin with its version, licence and source link (required for the GPL ones): update it with every version change.

Dragonfly Reverb, TONE3000 and FFmpeg are still downloaded from their own upstream releases at pinned versions.
The workflow adds the VC++ runtime DLLs that BYOD needs (it links the runtime dynamically).
