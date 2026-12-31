<div align="center">
  <img src="Viewpoint.png" alt="VIewpoint" width="420">
</div>

# VIewpoint v.1.1.5

A first-person camera mod for GTA VI that keeps third-person movement animations on foot. Adjust the camera for individual weapons, switch to the game's native sights while aiming, or use the cockpit view in vehicles.

**Offline story mode only.** Targets game build 1.0.2.1. Use ViceHook 0.33.0 or newer for the full feature set. Other game builds may have different camera and skeleton layouts.

## Installation

1. Get **VIewpoint_v.1.1.5.zip** from [Releases](https://github.com/zWorksVI/VIewpoint/releases).
2. Copy `Viewpoint.asi` and `Viewpoint.png` into your runner's `mods` folder. Keep your existing `Viewpoint.ini`.
3. Start the game, load a save and press **Delete**. Open **End** to adjust the camera.

## Update notifications

If you tested a v1.2.0 release candidate, replace the ASI manually. Those test builds have a higher version number than this release.

By default, VIewpoint checks GitHub once in the background when the mod starts. A newer stable release triggers a single in-game notification. Highlight General > Update check to see the result. If the check fails, the camera keeps working offline. The result is also written to Viewpoint.log.

The check sends an HTTPS HEAD request to https://github.com/zWorksVI/VIewpoint/releases/latest. GitHub receives the connection IP and a generic VIewpoint user agent. The mod sends no game data, settings or logs. It reads only response headers and never downloads or installs a release.

To disable the check, turn off General > Update check, or set CheckUpdates=0 under [V2] in Viewpoint.ini before starting the game. Keep your existing INI. To install an update, visit https://github.com/zWorksVI/VIewpoint/releases and follow the installation steps.

## Default controls

| Action | Keyboard | Xbox controller |
| --- | --- | --- |
| Toggle camera | Delete | Right stick click + D-pad left |
| Open or close settings | End | Right stick click + D-pad up |
| Select row / adjust value | Arrow keys | D-pad |
| Change tab | Page Up / Page Down | LB / RB |
| Confirm | Enter | A |
| Save and close | Backspace | B |
| Write diagnostics | Numpad 0 | — |

In **Controls**, select a binding, release the confirm button, then press and release a key or one or two controller buttons. Escape or Backspace cancels capture. Menu navigation takes priority over single-button shortcuts while the menu is open.

Delete toggles the camera and End opens the menu by default. F5 can force on-foot input while driving in Tequila and VODKA Continued, making the mouse buttons accelerate and brake. Tequila also uses F6 for mouse capture. Start a fresh session and use the new keys. If you choose F5 or F6 manually, rebind the conflicting runner shortcuts first.

Your existing profiles and controller bindings carry over. VIewpoint reads older keyboard bindings except F5 and F6 and stores keyboard edits under ViewKeyV2 and MenuKeyV2 in [Controls]. Reset the Controls page to restore the new defaults without losing camera profiles.

## Aiming

- **Game view** hands aiming back to the game.
- **First person** keeps the mod camera. Optional aim alignment centers the view on the gameplay ray hit. Recoil and weapon spread still apply.
- **Down sights** switches to native first person. Enable **Custom aim FOV** to set 25–105°, or leave it off for the native field of view. Adjust eye height, forward offset, side offset and transition duration (0–500 ms, default 160 ms). These offsets apply across weapons. Sniper scopes remain under game control.

For weapon-specific settings, equip the weapon and enable **Own camera per weapon** on the Camera tab. Close the menu to save.

## Per-vehicle camera

During a drive-by, the game controls aim. VIewpoint moves the cockpit camera forward along the aiming direction to clear the head as the character leans out. When aiming left, the camera can rise by up to 12 cm to avoid a nearby arm. The lift depends on the arm pose and your seat position. It eases off when the view clears. The near plane uses CloseNearClip to keep nearby hands and weapons visible. VIewpoint bridges gaps between shots for up to 240 ms, then eases back to your saved seat position. Free look resumes from the last viewing angle before normal recentering begins. Your vehicle profiles carry over.

Enter a vehicle, open End > Vehicle and enable Per-vehicle camera. The first time you enable it, the profile starts with your shared vehicle settings. Adjust cockpit view, field of view, seat height, forward and side position, tilt, mouse sensitivity and recenter time. Close the menu to save.

Vehicles of the same model share one profile. The scope line shows the model name when available from ViceHook, otherwise the 64-bit model key. The INI section is named Vehicle_ followed by that key in hexadecimal. Changing vehicles saves pending profile changes.

Turn the option off to use and edit shared settings without losing the saved profile. Reset with the option on copies the current shared values into that model only. Reset with it off restores shared defaults. Existing INI files work unchanged.

## On-foot camera

In Camera, Adaptive near clip is enabled by default. It estimates weapon depth and the visible edge of the head from the current pose. When both overlap, the face takes priority and very close weapon parts may still clip. The mod leaves head bones untouched while aiming or reloading on foot. It hides the head again after the weapon lowers, including when a pistol stays equipped.

Keep your current Viewpoint.ini. New settings under [V2] are optional.

- AdaptiveFootClip=1 enables the adjustment on foot.
- CloseNearClip=0.008 sets the minimum in metres (0.003 to 0.05).
- HeadReleaseDelayMs=2 sets the minimum delay from the first released pose (2 to 250 ms). After a reload or pistol aim, the mod also waits 220 to 700 ms for the hand to lower. The actual time depends on animation updates.

## Aim stability and XeSS FG

First-person aim alignment confirms large range changes with a second script sample and filters the correction separately from camera input. This can briefly delay alignment after switching between near and distant targets. Game recoil and the native HUD remain under game control.

General > XeSS FG mode is an experimental compatibility setting for on-foot shadows. It reduces small near-plane changes during aiming. All modes respect HairFix, so the camera adjustment for hair and clothing remains enabled by default. The setting does not enable frame generation.

- Auto (XeSSFGCompatibility=0 in [V2]) applies the workaround in tequila.exe when libxess_fg.dll is loaded. A loaded DLL does not prove that frame generation is active.
- On (1) forces the workaround. Off (2) restores the normal camera path. No runner settings are changed.
- To compare, leave XeSS FG enabled in Tequila. In the same scene compare Off and On in VIewpoint. Press Numpad 0 once in each state. If possible repeat with frame generation disabled in Tequila. Send Viewpoint.log before restarting, plus the weapon, aim mode and whether the shadows and crosshair changed separately.

## Reporting problems

Press Numpad 0 when the issue occurs. Before restarting the game, save `Viewpoint.log` and, after a crash, `ViceHook-crash.txt` if available. Include the game build, ViceHook version, weapon, aim mode and steps to reproduce in your [issue](https://github.com/zWorksVI/VIewpoint/issues).

## Publishing a release

Use a stable GitHub tag such as v.1.1.5 or v1.1.5 and mark that release as latest. Use three numeric components. The checker accepts both spellings and ignores preview tags. A stable release supersedes an RC with the same version number. Set the installed version in src/updates.h before building. The menu, log and version comparison share that value.

## Building from source

The source includes the ViceHook headers and MinHook. The game and ViceHook runtime are separate.

- **Windows x64** — Run `build-msvc.cmd` with Visual Studio 2022 Build Tools and the Windows SDK installed in the default location. The output is `obj/Viewpoint.asi`. See `obj/imports-msvc.txt` for the import table.
- **MinGW-w64 POSIX** — Run `bash build.sh` with the x86_64-w64-mingw32 toolchain, MSVCRT and binutils available. Output is `Viewpoint.asi` in the repository root.

## Credits and license

VIewpoint is distributed under [GPL-3.0](LICENSE). Camera and head techniques were ported from [gta6-vr](https://github.com/vilaherba-design/gta6-vr). See the [ViceHook SDK license](sdk/LICENSE-ViceHook) and [MinHook license](src/minhook/LICENSE.txt) for bundled components.

## Offline regression tests

From the repository root, run `test-msvc.cmd` with the same Visual Studio tools. The tests simulate pose updates, arm protection, clipping, controller input, camera transitions at 30, 60 and 144 Hz, settings persistence, tick-counter wraparound and the menu in all nine languages. Update tests simulate GitHub redirects, timeouts, an offline session and version comparisons. They use local files under `obj/` and do not launch the game.

## File verification

The v.1.1.5 Windows build is unsigned. Compare the SHA-256 of Viewpoint.asi with SHA256SUMS.txt in the project repository. If security software flags a file, keep it quarantined and report the exact detection name, affected filename, mod version and SHA-256 if available.
