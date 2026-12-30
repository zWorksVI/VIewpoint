<div align="center">
  <img src="Viewpoint.png" alt="VIewpoint" width="420">
</div>

# VIewpoint v1.1.0

A first-person camera mod for GTA VI that keeps third-person movement animations on foot. Adjust the camera for individual weapons, switch to the game's native sights while aiming, or use the cockpit view in vehicles.

**Offline story mode only.** Targets game build 1.0.2.1. Use ViceHook 0.33.0 or newer for the full feature set. Other game builds may have different camera and skeleton layouts.

## Installation

1. Get **VIewpoint_v1.1.0.zip** from [Releases](https://github.com/zWorksVI/VIewpoint/releases).
2. Copy `Viewpoint.asi` and `Viewpoint.png` into your runner's `mods` folder. Keep your existing `Viewpoint.ini`.
3. Start the game, load a save and press **F5**. Open **F6** to adjust the camera.

## Default controls

| Action | Keyboard | Xbox controller |
| --- | --- | --- |
| Toggle camera | F5 | Right stick click + D-pad left |
| Open or close settings | F6 | Right stick click + D-pad up |
| Select row / adjust value | Arrow keys | D-pad |
| Change tab | Page Up / Page Down | LB / RB |
| Confirm | Enter | A |
| Save and close | Backspace | B |
| Write diagnostics | Numpad 0 | — |

In **Controls**, select a binding, release the confirm button, then press and release a key or one or two controller buttons. Escape or Backspace cancels capture. Menu navigation takes priority over single-button shortcuts while the menu is open.

## Aiming

- **Game view** hands aiming back to the game.
- **First person** keeps the mod camera. Optional aim alignment centers the view on the gameplay ray hit. Recoil and weapon spread still apply.
- **Down sights** switches to native first person. Enable **Custom aim FOV** to set 25–105°, or leave it off for the native field of view. Adjust eye height, forward offset, side offset and transition duration (0–500 ms, default 160 ms). These offsets apply across weapons. Sniper scopes remain under game control.

For weapon-specific settings, equip the weapon and enable **Own camera per weapon** on the Camera tab. Close the menu to save.

## Reporting problems

Press Numpad 0 when the issue occurs. Before restarting the game, save `Viewpoint.log` and, after a crash, `ViceHook-crash.txt` if available. Include the game build, ViceHook version, weapon, aim mode and steps to reproduce in your [issue](https://github.com/zWorksVI/VIewpoint/issues).

## Building from source

The source includes the ViceHook headers and MinHook. The game and ViceHook runtime are separate.

- **Windows x64** — Run `build-msvc.cmd` with Visual Studio 2022 Build Tools and the Windows SDK installed in the default location. The output is `obj/Viewpoint.asi`. See `obj/imports-msvc.txt` for the import table.
- **MinGW-w64 POSIX** — Run `bash build.sh` with the x86_64-w64-mingw32 toolchain, MSVCRT and binutils available. Output is `Viewpoint.asi` in the repository root.

## Credits and license

VIewpoint is distributed under [GPL-3.0](LICENSE). Camera and head techniques were ported from [gta6-vr](https://github.com/vilaherba-design/gta6-vr). See the [ViceHook SDK license](sdk/LICENSE-ViceHook) and [MinHook license](src/minhook/LICENSE.txt) for bundled components.

## Offline regression tests

From the repository root, run `test-msvc.cmd` with the same Visual Studio tools. The tests simulate controller input, camera transitions at 30, 60 and 144 Hz, settings persistence, tick-counter wraparound and the menu in all nine languages. They use local files under `obj/` and do not launch the game.
