# Miszacopter Mods

Sights, a fire lock, a radar and working cockpit screens for the WCS combat helicopters in Arma Reforger: Mi-24, Ka-52, AH-1S and AH-64D.

![Ka-52 cockpit at dusk, with marked targets on the moving map](pictures/cockpit.jpg)

**[Pictures and film](https://misza.one/mods/#sight)** · Version 0.9.9 · **[Download from the Workshop](https://reforger.armaplatform.com/workshop/6469A303B9334678)** (test version, not listed in the search yet)

## What it does

- **The sight shows where your rockets and shells will land if you fire now.** Speed, nose angle, wind, terrain, buildings and trees are taken into account. You see it where the real helicopter has it: on the glass of the Mi-24 and AH-1S, on the HUD of the Ka-52, in front of the eye in the AH-64D (with a pilot helmet on).
- **Fire lock:** hold the trigger, and the weapon waits until the shot would hit your target. It is off at the start.
- **Ka-52:** a radar shared by pilot and gunner, marks for hostile, unknown and own targets, and cockpit screens with radar, moving map, nose camera (television and thermal), defence page and systems page.
- **Map page of the Ka-52:** shows what your paper map shows, with the same icons: bases, marks of your team, squads, tasks and names of places. Each group has its own button to switch it on or off.
- **Targets for the team:** what the crew marks shows on the paper maps of its side, with the time it was seen last. The button ПРД on the map page switches that off for the helicopter, `shareMarksWithTeam` in `RIS_Server.json` (in the profile of the server) for everybody.
- **Warnings in the Ka-52:** when a missile is in the air, the defence page opens by itself, with a tone and a Russian voice that names direction and type (Igla, Stinger). A server decides whether directions are told: with `"missionHeader": {"m_WCS_Armament_Settings": {"m_eMWSWarningMode": 3}}` under `game`, `gameProperties` in its `config.json` every player gets them. Air defence mods can also report a radar that follows you and missiles from any distance (`RIS_Radar.Register`, `SCR_HelicopterControllerComponent.RIS_SetThreat`, both called by name). My own ones are not released yet.
- **Gunner:** the cannon sets range and lead by itself. The fire lock works for the gunner too.
- **Smooth zoom:** when a strong zoom costs too many frames, the picture of the gunner's camera is drawn at half resolution until you zoom out. The symbols stay sharp, and your saved graphics settings do not change. Only on screens with more than 1080 lines. `"fewerPixelsInSlowZoom": false` in `RIS_Settings.json` (profile folder of the game) switches it off.

| | |
|---|---|
| ![Ka-52 HUD in its night colour](pictures/ka52-hud.jpg) | ![Ka-52 screens](pictures/ka52-screens.jpg) |
| ![Mi-24 sight](pictures/mi24-sight.jpg) | ![Ka-52 gunner](pictures/ka52-gunner.jpg) |

![AH-64D sight](pictures/ah64-sight.jpg)

## Good to know

- You need the helicopters of the WCS mods. This mod works with them, but does not load them for you.
- In multiplayer the server has to run this mod.
- Nothing changes in the UH-1H, Mi-8 and AH-6M. The real ones have no such computer.
- The displays follow photos, films and manuals. Where no source exists, as for the look of the radar page, it is my own design.
- Tested on PC only. On Xbox and PlayStation the Ka-52 starts with the map in place of the nose camera, to save performance. A button on the screen brings the camera.

## Keys

All of them can be changed in Settings, Controls.

| Key | What it does |
|---|---|
| Left Shift + B | fire lock on or off |
| Trigger twice quickly | fires past the lock |
| Left Shift + , and . | sight darker or brighter |
| Left Shift + M | moving map (Mi-24) |
| Left Shift + R | radar on, then its range; hold: off (Ka-52) |
| Left Shift + C | next target; hold: none (Ka-52) |
| Left Shift + H | amount of data on the HUD (Ka-52) |
| Numpad 0 | look straight at the screens (Ka-52) |
| Numpad 7, 5 and 9 | next page on the left, middle and right screen (Ka-52) |
| Numpad 1, 3 and / | mark the target as hostile, own or unknown (Ka-52) |

## Report a bug

[Open an issue](https://github.com/misza-one/miszacopter-mods/issues/new/choose) and tell which helicopter, which weapon, and whether you were alone or on a server. A picture helps.

## Work on it

1. Install Arma Reforger Tools from Steam.
2. Open `RocketImpactSight/addon.gproj` in the Workbench. The folder still has the first name of the mod.
3. Red lines about actions with `WCS_` in their name are normal when WCS is not loaded.

The mod has no dependency on WCS. It finds the classes of WCS by name while the game runs (`RIS_WcsLink`, `RIS_WcsSeeker`). Where to start reading in `Scripts/Game/RIS`:

| File | What it is |
|---|---|
| `RIS_ImpactSight.c` | the centre: one per helicopter, solves the flight and fills `RIS_SightState` |
| `RIS_RocketSimulator.c`, `RIS_Obstacles.c` | flight of rockets and shells against terrain, buildings and trees |
| `RIS_Trigger.c`, `RIS_GunnerLock.c` | the fire lock of pilot and gunner |
| `RIS_Display.c` and the displays below it | what each helicopter shows; they only read `RIS_SightState` |
| `RIS_Radar.c`, `RIS_RadarMemory.c` | radar of the Ka-52 and what it remembers |
| `RIS_Screens.c`, `RIS_ScreenPage.c` | the cockpit screens and their pages |

Please do not send files of WCS or other mods, or code copied from them.

## Credits and licence

Made for the helicopters by Worst Case Scenario (WCS). This repository contains none of their files. Unofficial, not affiliated with WCS or Bohemia Interactive.

Voice warnings of the Ka-52 (`RocketImpactSight/Sounds/RIS_*.wav`): synthetic speech made with [Pokka](https://github.com/bgub/pokka) (Apache 2.0), after a voice of [FLEURS-R](https://huggingface.co/datasets/google/fleurs-r) by Min Ma, Yuma Koizumi, Shigeki Karita, Heiga Zen, Jason Riesa, Haruko Ishikawa and Michiel Bacchiani (Google) ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)), modified.

Licence: [Arma Public License Share Alike (APL-SA)](LICENSE.md). You may change and share it for Arma games, free of charge, if you name the author (misza.one) and keep the same licence.
