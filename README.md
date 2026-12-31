# VIewpoint

First-person camera mod for GTA VI (game build 1.0.2.1, ViceHook). For offline use only.

- First person on foot and in vehicles
- Separate camera settings per weapon
- In-game menu in 9 languages

## Install
1. Download the zip from **Releases**.
2. Copy `Viewpoint.asi` and `Viewpoint.png` into your runner's `mods` folder.

## Keys
| Key | Action |
|---|---|
| DELETE | First person on/off |
| END | Settings menu (arrows, Enter, Page Up/Down) |
|RS + left|Change Perspective|
|RS + Up|Open Menu.|

Don't use F7: the game's own first-person view can crash the game.

## Reporting bugs
Press **Numpad 0** when the problem happens, then open an issue and attach `Viewpoint.log`
(and `ViceHook-crash.txt` after a crash) **before restarting the game**, as the log is overwritten.
Say what you were doing: on foot or in a vehicle, which weapon, aiming or not.

## Build
Needs MinGW-w64 (x86_64, posix). Run `bash build.sh`.

## License and credits
GPL-3.0, see `LICENSE`.
- Camera and head technique ported from [vilaherba-design/gta6-vr](https://github.com/vilaherba-design/gta6-vr) (GPL-3.0)
- [MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu (BSD), see `src/minhook/LICENSE.txt`
- ViceHook SDK headers (MIT), see `sdk/LICENSE-ViceHook`

Not affiliated with Rockstar Games or Take-Two.
portwatch-verify-bsvphxkuunic
