# DreamSettings

DreamSettings is a reusable game settings plugin for Unreal Engine 5.8 on Windows.
It ships a ready-to-use DreamGUI menu and a C++ API for connecting the same settings
to your game's own interface. Settings can be previewed, applied, reverted, and saved.

## Showcase · DreamGUIDemo CONFIG

[![DreamGUIDemo's custom CONFIG menu showing live master volume adjustment](Docs/Media/p3r-config-preview.jpg)](https://github.com/kisspread/DreamGUIDemo/releases/download/settings-showcase/p3r-config-full-60fps.mp4)

DreamGUIDemo's P3R-inspired CONFIG page uses its own layout, controls, and transitions.
DreamSettings handles the settings values, live previews, and apply and discard logic.
The 18-second recording shows the menu entrance, navigation, volume adjustment,
and discard confirmation. [1080p / 60 FPS video](https://github.com/kisspread/DreamGUIDemo/releases/download/settings-showcase/p3r-config-full-60fps.mp4) ·
[Example source and notes](https://github.com/kisspread/DreamGUIDemo/blob/077ac87241841efbb806d14d69b45536fb8c6a99/Docs/P3R.md)

## Try the example

Use Git, Python 3.11+, Visual Studio 2022 with the C++ game development workload,
and Unreal Engine 5.8.4. Clone this repository, then generate a standalone example
in a new directory.

```powershell
git clone https://github.com/kisspread/DreamSettings.git
cd DreamSettings
py -3 Examples/create_host.py --out "$env:USERPROFILE/Documents/Unreal Projects/DreamSettingsExample"
```

Open `DreamSettingsExample/SettingsHost.uproject`, build when prompted and press
**Play → Standalone Game**. The example uses the included menu, the verified
DreamGUI revision, and the bundled English and Simplified Chinese resources.
Press **F10** to reopen the menu. [Example guide](Examples/README.md)

## Add it to a game

Place DreamSettings and DreamGUI side by side in your project's `Plugins/` directory.
The verified DreamGUI revision is
[`03db9eb`](https://github.com/kisspread/DreamGUI/commit/03db9eb9ece8ba55abdb9fe36e3b1417e881472a)
from the `codex/dreamgui-integration` branch. From your project's root, a source
installation can use these commands:

```powershell
git clone https://github.com/kisspread/DreamSettings.git Plugins/DreamSettings
git clone --branch codex/dreamgui-integration https://github.com/kisspread/DreamGUI.git Plugins/DreamGUI
git -C Plugins/DreamGUI checkout --detach 03db9eb9ece8ba55abdb9fe36e3b1417e881472a
```

Enable both plugins and build the game.
The [integration guide](Docs/Integration.md#open-a-page-from-c) shows how the host opens
the included settings screen or binds its own UI to the same session. The default
screen, materials and effects are already saved as Unreal assets.

## Optional vendor upscaling

Native rendering, TAAU and TSR work with the base installation. For DLSS, FSR or
XeSS, install the corresponding companion and official vendor plugin into your
project. See [versions and installation](Extras/Upscalers/README.md).

## Capabilities

- **Display and graphics** — window mode, resolution, frame cap, VSync, HDR calibration,
  quality presets, render scale, and native or optional vendor upscaling.
- **Audio** — six configurable SoundClass channels, live volume previews, and
  audio output-device switching.
- **Input** — Enhanced Input key profiles, keyboard, mouse, and gamepad rebinding
  with conflict prompts, plus per-player controller button labels.
- **Accessibility and language** — UI and subtitle scaling, reduced motion, colour
  correction, and English and Simplified Chinese resources.
- **Safe changes** — apply, revert, per-option and category resets, confirmation
  for display changes, and recovery after an interrupted display change.

The host supplies game-specific bindings, camera behaviour, and the gameplay
benchmark workload. See the [C++ integration guide](Docs/Integration.md) and
[tested configurations](Docs/Delivery.md).

## Repository layout

```
Source/DreamSettings/    Runtime core, providers, storage, and automation tests
Source/DreamSettingsUI/  DreamGUI presenter
DUI/Settings/            Default page source
Content/UI/              Shipped settings UI assets
Content/Audio/           Reference SoundClasses
Examples/                Standalone example generator and host source
Extras/Upscalers/         Optional vendor adapters and installation instructions
```

DreamSettings is available under the [MIT License](LICENSE). DreamGUI, Unreal
Engine and vendor plugins are distributed separately under their respective terms.
