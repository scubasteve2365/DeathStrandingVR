# Death Stranding VR: Death Stranding Director's Cut in VR

<img src="docs/images/cover.png" alt="Death Stranding VR" width="60%">

True stereo VR for Death Stranding Director's Cut. Both eyes are drawn from the same game moment, so the world is solid 3D with no alternate eye wobble. You play in third person with a gamepad, seated, in a world that stays level around you; there are no motion controls. DLSS works in both eyes. The HUD, the game's menus and its videos sit on panels fixed in the room.

**Download:** see [Releases](../../releases).

**Support:** Death Stranding VR is free. If you enjoy it, you can [buy me a coffee](https://buymeacoffee.com/scubasteve2365).

## What you need

- The Steam version of **Death Stranding Director's Cut** (game version 1.0.0.4). The original Death Stranding and other stores are not supported.
- A PC VR headset with a 64-bit OpenXR runtime. Two have been tested:
  - SteamVR, set as your OpenXR runtime (SteamVR settings, OpenXR)
  - Virtual Desktop's VDXR, for headsets like the Meta Quest 3
- A gamepad. Xbox style pads are tested. PS5 DualSense support for the mod menu is added but not tested: see [Good to know](#good-to-know). Keyboard and mouse have not been tested.
- For DLSS in both eyes, an NVIDIA RTX card. Without DLSS the eyes draw at full size, which costs more.

## Install

1. Extract the whole zip first: right-click it, choose Extract All, then Extract. Do not run the bat from inside the zip.
2. Open the extracted folder, where `Install Death Stranding VR.bat` and the `files` folder sit side by side. Double click the bat there and type 1. Do not copy anything into the game folder yourself. It finds the game through Steam, copies two files into the game folder (`winhttp.dll` and `openxr_loader.dll`) and checks them. It changes no game files.
3. Start SteamVR or connect Virtual Desktop, then start the game from Steam. VR starts by itself.
4. The start-up logos show in the headset. Press A to skip each one.
5. Turn on NVIDIA DLSS (Quality) in the game's Graphics menu if you have an RTX card. A fresh install starts with DLSS off.

To uninstall, run the same bat file and type 2. It removes the two files, and puts back the game's window size and the camera settings the mod changed (see [Game settings](#game-settings)). It asks whether to put back all your graphics settings from before the mod as well. If the bat cannot find the game, run it from a command prompt with the game folder in double quotes after its name.

If another mod already has a `winhttp.dll` in the game folder (ReShade or an ASI loader, for example), the bat keeps it as `winhttp_chain.dll` and Death Stranding VR loads it. Uninstall puts it back.

The mod is not signed, so Windows may warn you about the bat file. It is plain text, so you can read it first. Windows Smart App Control can block unsigned mod files; if it is on and the game stays flat, that is the likely cause. The bat tells you if it is on.

**Offline only.** The mod blocks the game's network connections, so online features (other players' structures, likes, the online map) do not appear. Your progress saves as normal.

## Settings

Click and hold both thumbsticks for half a second to open the menu in the headset. The game does not see your gamepad while it is open. Every change is saved straight away and takes effect at once, unless it says next launch. The bottom of the menu explains the setting you are on.

No gamepad at hand? Press **Insert** on the keyboard to open and close the menu (`[Menu] Key` in `DeathStrandingVR.ini` picks another key, as a Windows virtual key code). Arrow keys choose and change, Enter selects, Page Up and Page Down switch section, Esc, Backspace or Insert closes.

| Control | In the menu |
|---|---|
| LB / RB | Change section |
| D-pad or left stick up / down | Choose a setting |
| D-pad or left stick left / right, or A | Change it |
| B, or both thumbsticks | Close |

### General

<img src="docs/images/menu-general.png" alt="The General section of the mod menu" width="70%">

| Setting | What it does |
|---|---|
| Recenter | Puts the view, the HUD and the menu in front of you as you sit now. The headset's own recenter does the same |
| View | Third person (the default) follows Sam as in the flat game. First person puts you in Sam's head, with world scale held at 100% |
| World scale | How big the world feels. 100% is real size. Higher makes the world look smaller around you |
| Decoupled pitch | On (the default) keeps the world level when the game camera tilts; you look up and down with your head. Off lets the camera's tilt move your view |
| Resolution | Picture size per eye. 100% is what your headset asks for. Next launch |
| Stereo | Native (the default) draws both eyes every frame, the best picture. Rebuilt Stereo draws one eye each frame and rebuilds the other from its last picture and depth, for about 3 ms less GPU time; fast moving things may show faint edges. Needs DLSS |

### Graphics

<img src="docs/images/menu-graphics.png" alt="The Graphics section of the mod menu" width="70%">

| Setting | What it does |
|---|---|
| Cloud sharpening | Draws the clouds at full detail every frame instead of a soft low resolution picture. Costs about 2 ms of GPU time |
| High-res textures | On (the default) gives sharper textures: 16x texture filtering, textures picked for your headset's resolution when DLSS is on, and at least 3 GB for streaming textures. Next launch |
| Load best VR performance | Press A twice. Sets the game's graphics for the highest frame rate in VR: shadows Low, model detail Low, DLSS Quality |
| Load VR baseline settings | Press A twice. Puts the game's graphics back to what the mod sets on install |

### HUD

<img src="docs/images/menu-hud.png" alt="The HUD section of the mod menu" width="70%">

| Setting | What it does |
|---|---|
| HUD | Fixed (the default) keeps the HUD in place in the room. Follows head keeps it in front of your face. Hidden turns it off |
| HUD size, left / right, up / down, distance | Size and place of the HUD panel |
| Markers in the world | On (the default) puts marker icons (your map markers, routes, cargo, delivery targets) at their real place in the 3D world. Off shows them on the HUD panel, as the flat game places them |
| Picture | How the HUD and menus reach your headset. Auto (the default) uses Steady on Virtual Desktop and Panel everywhere else. Panel is sharpest. Steady draws them into each eye, for headsets where panels stretch when you turn your head |

### Menu

<img src="docs/images/menu-menu.png" alt="The Menu section of the mod menu" width="70%">

| Setting | What it does |
|---|---|
| Menu size, left / right, up / down, distance | Size and place of this menu. It stays where you opened it |
| Close menu | Closes the menu |

### Developer

<img src="docs/images/menu-developer.png" alt="The Developer section of the mod menu" width="70%">

| Setting | What it does |
|---|---|
| Take snapshot | Saves what both eyes see, side by side, into `vrlab_snaps` in the game folder, 3 seconds after you press A. Handy for reporting a problem |
| Snapshot series | 10 pictures, one every half second, for things that happen too fast for one snapshot |

## Game settings

The mod sets these for you every time the game starts, because they look wrong or cost too much in a headset:

- **Off:** HDR, VSync, depth of field, motion blur, ambient occlusion, screen space reflections, chromatic aberration, bloom, film grain, lens distortion, story scene vignette, light shafts, the game's own anti-aliasing and the other upscalers (FSR, NIS, XeSS).
- **Off in your profile** (once, the old file kept as `game_settings.cfg.vrbak`): camera sway, camera turn easing, and Login Upon Launch (the mod blocks the network, and with it on the game keeps showing its connecting box).
- **Render size and window:** in VR the game renders both eyes side by side in a window. Your own size and window mode are kept as `settings.cfg.vrbak` and put back at every start, so the flat game still starts.

The rest are yours to set in the game's own Graphics menu:

| Game setting | Set to | Why |
|---|---|---|
| NVIDIA DLSS | On, Quality, on RTX cards | DLSS works in both eyes and is the fastest way to a sharp picture. Rebuilt Stereo needs it |
| Shadows | To taste. Low if you need speed | Each eye is drawn in full, so this costs twice |
| Model detail | To taste. Low if you need speed | As above |
| Frame rate limit | Off | Your headset sets the frame rate |

Tested on an RTX 5090 with a Pimax Dream Air at 72 Hz and a Meta Quest 3 through Virtual Desktop.

## Performance tips

- **SteamVR throttling:** in SteamVR settings, Video, Per-Application Video Settings, set this game's Throttling Behavior to Fixed at your headset's refresh rate, and Motion Smoothing off. On Auto, SteamVR can drop the game to half rate.
- **Resolution** on the mod's General page is the biggest lever. If lowering it does not raise the frame rate, your CPU is the limit, not your graphics card.
- **Load best VR performance** on the Graphics page, then Cloud sharpening Off.
- **Stereo: Rebuilt Stereo** saves about 3 ms of GPU time a frame, with DLSS on.
- The game always runs at its normal speed, whatever your headset's rate.

## Good to know

- Death Stranding has a lot of cutscenes, scripted moments and one-of-a-kind effects, and it was never made for VR. Most of it plays well in the headset, but not everything will be perfect. If something looks wrong, a snapshot from the Developer page and your log help a lot.
- Keyboard and mouse have not been tested. The mod is made for a gamepad.
- Tested in real headsets on two setups: Pimax Dream Air through SteamVR, and Meta Quest 3 through Virtual Desktop's VDXR, with an RTX 5090. Other headsets and graphics cards should work through OpenXR but have not been tried. Reports are welcome.
- Cutscenes play in 3D. Full-screen videos and the game's menus (map, Codec, delivery terminal, pause) show on a flat screen in front of you.
- Cutscenes run at your headset's rate: the mod smooths the game's 60 Hz cutscene animation and camera so they do not judder at 72, 90 or 120 Hz.
- Online is blocked by the mod. Other players' structures and signs do not appear.
- In VR the game runs in a window on your monitor.
- If the game sits on a black screen after the first logo the first time you start it in VR, close it and start it again. This happened once in testing, right after a fresh install, and not again.
- Marker icons stand in the 3D world. As in the flat game, the markers you place on the map only show while you hold LB and for a moment after, and icons show through hills and walls. A marker outside your view is an arrow at the edge of the HUD panel.
- Known issues: in the rain cutscene the right eye's sky can show a hard edge. Some reflections, water, smoke and glow can look a little different between your eyes. A small lit patch on the ground near Sam during a scan shows in the left eye only. In Rebuilt Stereo, a wall in the Capital Knot City garage exit tunnel can turn black from some angles; Native is fine. The visor zoom does not zoom. The private room mirror stutters a little as Sam walks up to it.
- If holding both thumbsticks does not open the menu, update to 1.1 or later. On 1.0, Steam Input turned on for the game hid the pad from the mod: set Steam, Death Stranding, Properties, Controller to "Disable Steam Input", or press Insert.
- **PS5 DualSense:** support is added but **not tested**; I do not test with one. From 1.1.1 the mod reads the DualSense itself, over USB or Bluetooth, so holding both sticks (L3 and R3) should open the mod menu, with L1 / R1 to change section, Cross to select and Circle to close. This is for the mod menu only: haptics and triggers are the game's own business. If it gives you trouble, turn Steam Input on for the game (right click it in Steam, Properties, Controller), or press Insert. Reports with your log are welcome.
- Insert opens and closes the mod menu whichever window is active, so pressing Insert in another program while you play also toggles it. The other keys (arrows, Enter, Page Up and Down, Esc) only work while the game's window on your monitor is the active one: click it once if they do nothing.
- If VR cannot start (no headset, or no OpenXR runtime set), the mod says so in a message box and the game carries on flat on your monitor.
- If something goes wrong, the log is `DeathStrandingVR.log` in the game folder. Please attach it to an issue, with a snapshot from the Developer page if you can.

## Support

Death Stranding VR is free. If you enjoy it and want to support more VR mods, you can
[buy me a coffee](https://buymeacoffee.com/scubasteve2365). Thank you!

## Building from source

You need Visual Studio's C++ tools with CMake, the Khronos [OpenXR loader](https://github.com/KhronosGroup/OpenXR-SDK-Source/releases) for Windows (1.1.65 is tested), and the `include` folder of the NVIDIA [DLSS SDK](https://github.com/NVIDIA/DLSS).

```
cmake -S mod -B build\cmake -A x64 -DOPENXR_DIR=<OpenXR loader folder> -DDLSS_INCLUDE=<DLSS SDK>\include
cmake --build build\cmake --config Release
```

`winhttp.dll` and `openxr_loader.dll` land in `build`.

## Credits

Built with [MinHook](https://github.com/TsudaKageyu/minhook) (BSD 2-Clause) and the Khronos [OpenXR loader](https://github.com/KhronosGroup/OpenXR-SDK-Source) (Apache-2.0). Thanks to Lyall's [DeathStrandingDCFix](https://github.com/Lyall/DeathStrandingDCFix) (MIT), whose Intro Skip and Force Entity Updates fixes showed where the start-up logos and the entity update timer live. DLSS comes from the game's own files.

Death Stranding VR is MIT licensed, by scubasteve2365. This is a fan mod, not made or approved by Kojima Productions or the game's publishers. It contains no game files.
