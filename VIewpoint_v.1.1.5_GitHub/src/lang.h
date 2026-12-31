// Texte des Menues in allen Sprachen (UTF-8). Reihenfolge der Spalten = kLangNames.
#pragma once

namespace vp::lang {
enum Id {
    TabCamera, TabAim, TabCar, TabGeneral,
    AppliesTo, AllWeapons, CurrentWeapon,
    OwnCam, OwnCamHelp, Fov, FovHelp, Height, HeightHelp, Forward, ForwardHelp, Side, SideHelp, HeadCut, HeadCutHelp,
    AimMode, AimModeHelp, AimGame, AimEgo, AimSight, Zoom, ZoomHelp, SightUp, SightSide, SightDist, SightHelp,
    Cockpit, CockpitHelp, CarFov, SeatUp, SeatFwd, SeatSide, SeatHelp, Tilt, TiltHelp, Mouse, MouseHelp, Recenter, RecenterHelp,
    Language, LanguageHelp, Profile, ProfileHelp, Standard, Realistic, Cinematic,
    Smooth, SmoothHelp, SpeedFx, SpeedFxHelp, Turn, TurnHelp,
    Reset, ResetHelp, On, Off, Unavailable, Keys, TabHint, Saved, Restored, EgoOn, EgoOff,
    Inputs, KeyView, KeyMenu, PadView, PadMenu, BindHelp, AlignEgo, AlignHelp,
    CustomZoom, CustomZoomHelp, AimDelta, Blend, BlendHelp,
    Adaptive, AdaptiveHelp,
    FgMode, FgHelp,
    VehicleOwn, VehicleOwnHelp, AllVehicles, VehicleMissing, VehicleReset,
    UpdateCheck, UpdateHelp, UpdateChecking, UpdateCurrent, UpdateAvailable, UpdateFailed,
    Count
};
constexpr int kLangs = 9;
extern const char* const kLangNames[kLangs];
const char* tr(Id id);        // Text in der eingestellten Sprache
int current();                // 0..kLangs-1 (ohne Einstellung: Sprache von Windows)
}  // namespace vp::lang
