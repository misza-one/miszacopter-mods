# Miszacopter Mods

Sights, a fire lock, a radar and working cockpit screens for the WCS combat helicopters in Arma Reforger: Mi-24, Ka-52, AH-1S and AH-64D.

![Ka-52 cockpit at dusk, with marked targets on the moving map](pictures/cockpit.jpg)

**[Pictures and film](https://misza.one/mods/#sight)** · Version 0.13.2 · **[Download from the Workshop](https://reforger.armaplatform.com/workshop/6469A303B9334678)** (test version, not listed in the search yet)

## What it does

- **The sight shows where your rockets and shells will land if you fire now.** Speed, nose angle, wind, terrain, buildings and trees are taken into account. You see it where the real helicopter has it: on the glass of the Mi-24 and AH-1S, on the HUD of the Ka-52, in front of the eye in the AH-64D (with a pilot helmet on).
- **Fire lock:** hold the trigger, and the weapon waits until the shot would hit your target. It is off at the start.
- **Ka-52:** a radar shared by pilot and gunner, marks for hostile, unknown and own targets, and cockpit screens with radar, moving map, nose camera (television and thermal), defence page and systems page. The thermal picture is steady, its greys follow sun and weather.
- **Map page of the Ka-52:** shows what your paper map shows, with the same icons: bases, marks of your team, squads, tasks and names of places. Each group has its own button.
- **Targets for the team:** what the crew marks shows on the paper maps of its side, with the time it was seen last. The button ПРД on the map page switches that off for the helicopter, `shareMarksWithTeam` in `RIS_Server.json` (in the profile of the server) for everybody.
- **Warnings in the Ka-52:** when a missile is in the air, the defence page opens by itself, with a tone and a Russian voice that names direction and type (Igla, Stinger). A server decides whether directions are told: with `"missionHeader": {"m_WCS_Armament_Settings": {"m_eMWSWarningMode": 3}}` under `game`, `gameProperties` in its `config.json` every player gets them. Air defence mods can also report a radar that follows you and missiles from any distance (`RIS_Radar.Register`, `SCR_HelicopterControllerComponent.RIS_SetThreat`, both called by name).
- **AH-64D:** screens after the real ones, two for the pilot and three for the gunner: weapons (WPN), warnings (ASE), radar (FCR), flight (FLT), a map with your nose always up (TSD), and the gunner's sight (TADS, thermal or television). The radar sits in the dome above the rotor, so you can hide behind a hill and let only the dome look over it. When a radar follows you or a missile comes, the pilot's left screen turns to ASE by itself and an English voice warns, with the hour on the clock when the server tells directions. Pilot and gunner each have a target of their own and see that of the other.
- **VIDEO, the picture of the gunner's sight for the AH-64D pilot:** button VID or the last page of Numpad 7 and 9, with three zooms (W, N, Z), thermal (FLIR) or television (DTV). TRACK takes what lies under the cross as target. While the gunner's seat is empty, the pilot turns the sight: 8 4 6 2 on the numpad while looking at that screen, or AHEAD, HEAD and TADS.
- **Thermal picture in the pilot's helmet** for the night, after the real PNVS: the camera on the nose looks where you look, up to 90 degrees to the side, 20 up and 45 down. It does not work together with night vision goggles, nor on a server that forbids thermal imaging.
- **Fly-to point for the crew of the AH-64D** (W01, W02 and so on): by key, or right click on the map, Fly-to point. The helmet and the map page show way, distance and time.
- **Helmet display of the AH-64D pilot** after the real one, in place of that of WCS: heading, speed, heights, climb, horizon, flight path, hover marks, the target, where your rockets land and the seconds until they hit. It changes with speed and hover. The HMD switch in the cockpit turns it on and off. When you take the pilot helmet off or get out, the switch goes back to where it was, unless you used it yourself.
- **Helmet display of the AH-64D gunner** (with a pilot helmet on): where the sight looks, where the pilot looks, and the fly-to point. It shows fewer symbols than the real one, because the middle screen already has the rest.
- **Pilot helmets lie ready in every AH-64D:** two SPH-4 in its trunk, because both helmet displays need one. In your seat open the inventory (Tab), right click your own helmet first (it goes into the trunk with its goggles), then the SPH-4. Back the same way: first the SPH-4, then your own. From outside the action at the side of the helicopter opens the same trunk. When helmets were carried away, new ones come about a minute later. `"pilotHelmetsInTrunk": false` in `RIS_Server.json` (in the profile of the server) switches it off.
- **Not on the real AH-64D, my additions:** the red arc and MISSILE, the yellow arc and LAUNCH, the number of flares, memory and colours of the radar, bases, tasks and squads on the map, the Stinger circle in the helmet, FIRE and the target frames in the gunner's camera. The rocket cursor lies where the rockets land, the real one tells where to turn. The flight page has no engine torque, because the game does not tell it.
- **Gunner:** the cannon sets range and lead by itself. The fire lock works for the gunner too.
- **Smooth zoom:** when a strong zoom costs too many frames, the picture of the gunner's camera is drawn at half resolution until you zoom out. The symbols stay sharp, and your saved graphics settings do not change. Only on screens with more than 1080 lines. `"fewerPixelsInSlowZoom": false` in `RIS_Settings.json` (profile folder of the game) switches it off.

| | |
|---|---|
| ![Ka-52 HUD in its night colour](pictures/ka52-hud.jpg) | ![Ka-52 screens](pictures/ka52-screens.jpg) |
| ![Mi-24 sight](pictures/mi24-sight.jpg) | ![Ka-52 gunner](pictures/ka52-gunner.jpg) |

![Helmet display of the AH-64D](pictures/ah64-sight.jpg)

![The three screens of the AH-64D gunner](pictures/ah64-gunner.jpg)

## Good to know

- You need the helicopters of the WCS mods. This mod works with them, but does not load them for you.
- In multiplayer the server has to run this mod.
- Nothing changes in the UH-1H, Mi-8 and AH-6M. The real ones have no such computer.
- The displays follow photos, films and manuals, those of the AH-64D also guides to a flight simulator. Where no source exists, as for the radar page of the Ka-52, it is my own design.
- Tested on PC only. On Xbox and PlayStation the screens start without a camera picture, to save performance. A button on them brings it.
- The camera pictures of the AH-64D pilot cost frames: on my computer 75 a second become 66 with one of them and 60 with both (4K, night, low over a town). Both are off at the start.

## Keys

All of them can be changed in Settings, Controls.

| Key | What it does |
|---|---|
| Left Shift + B | fire lock on or off |
| Trigger twice quickly | fires past the lock |
| Left Shift + , and . | sight darker or brighter |
| Left Shift + M | moving map (Mi-24) |
| Left Shift + R | radar on, then its range; hold: off (Ka-52, AH-64D) |
| Left Shift + C | next target; hold: none (Ka-52, AH-64D) |
| Left Shift + U | next fly-to point; hold: none (AH-64D) |
| Left Shift + N | thermal picture in the pilot's helmet on or off; hold: swap warm and cold (AH-64D) |
| Left Shift + K | camera on the screens: television or thermal (Ka-52, AH-64D gunner) |
| Left Shift + H | fewer symbols on the HUD and in the helmet (Ka-52, AH-64D) |
| Numpad 0 | look straight at the screens (Ka-52, AH-64D) |
| Numpad 7, 5 and 9 | next page on the left, middle (Ka-52, AH-64D gunner) and right screen (Ka-52, AH-64D) |
| Numpad 1, 3 and / | mark the target as hostile, own or unknown (Ka-52, AH-64D) |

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
| `RIS_Radar.c`, `RIS_RadarMemory.c` | radar of the Ka-52 and the AH-64D and what it remembers |
| `RIS_Screens.c`, `RIS_ScreenPage.c` | the cockpit screens and their pages; `RIS_Ka52Screens.c` and `RIS_Ah64Screens.c` know the two cockpits |
| `RIS_Ihadss*.c`, `RIS_Ah64Display.c` | the helmet display of the AH-64D |

Please do not send files of WCS or other mods, or code copied from them.

## Credits and licence

Made for the helicopters by Worst Case Scenario (WCS). This repository contains none of their files. Unofficial, not affiliated with WCS or Bohemia Interactive.

Voice warnings of the Ka-52 (`RocketImpactSight/Sounds/RIS_*.wav` without `Apache` in the name): synthetic speech made with [Pokka](https://github.com/bgub/pokka) (Apache 2.0), after a voice of [FLEURS-R](https://huggingface.co/datasets/google/fleurs-r) by Min Ma, Yuma Koizumi, Shigeki Karita, Heiga Zen, Jason Riesa, Haruko Ishikawa and Michiel Bacchiani (Google) ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)), modified.

Voice warnings of the AH-64D (`RocketImpactSight/Sounds/RIS_Apache*.wav`): synthetic speech made with [Pokka](https://github.com/bgub/pokka) (Apache 2.0), after a voice of the [CSTR VCTK Corpus](https://doi.org/10.7488/ds/2645) by Christophe Veaux, Junichi Yamagishi and Kirsten MacDonald, University of Edinburgh, (c) 2019 ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). The recordings were modified: cleaned by Kyutai, turned into a synthetic voice, filtered like an intercom.

Licence: [Arma Public License Share Alike (APL-SA)](LICENSE.md). You may change and share it for Arma games, free of charge, if you name the author (misza.one) and keep the same licence.
