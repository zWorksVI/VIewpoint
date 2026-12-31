# v.1.1.5

## Camera and aiming

- Smoothed on-foot camera motion, sprint transitions and FOV changes. Reduced abrupt aim corrections when the target distance changes.
- Added adaptive clipping for nearby weapons and arms. Improved head visibility handling during pistol aim, reloads and the return to normal movement.
- Added experimental XeSS frame generation compatibility settings under General. Shadow flicker may still occur.

## Vehicles and controls

- Save separate cockpit settings for each vehicle model. Existing settings remain the fallback.
- Stabilized drive-by aiming. The camera moves forward to clear the head and can rise up to 12 cm to avoid an arm when aiming left. Seat position returns smoothly after firing.
- The default camera key is Delete and the default menu key is End to avoid runner shortcut conflicts. Existing controller bindings carry over.

## Update notifications

- Check GitHub in the background once per session. A newer stable release triggers a single notification. Installation is manual.
- General > Update check shows the result while the menu is open. To disable the check before starting the game, set CheckUpdates=0 under [V2] in Viewpoint.ini.
- Version checks accept both v.1.1.5 and v1.1.5.

## Upgrade

Replace Viewpoint.asi and Viewpoint.png in the mods folder. Keep your existing Viewpoint.ini. If you tested a v1.2.0 release candidate, install v.1.1.5 manually because the test builds have a higher version number.

# v1.1.0

- Added native first-person aiming in Down sights mode with adjustable FOV, position and transition time.
- Added optional aim alignment in First person mode.
- Added keyboard and controller rebinding for the camera and settings menu.
- Added controller navigation and support for two-button shortcuts.

- Fixed inactive timers after long Windows uptimes, controller input fallback and invalid aim settings.

**Upgrade**

Replace Viewpoint.asi and Viewpoint.png in the mods folder. Keep your existing Viewpoint.ini.

