# DreamSettings

Reusable game settings for Windows PC and Unreal Engine 5.8. DreamSettings ships a
DreamGUI settings page and a C++ registry and session API for games with their own UI.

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
**Play → Standalone Game**. The example installs the verified DreamGUI revision and uses the
included English and Simplified Chinese resources. See the [example guide](Examples/README.md)
for command-line builds and smoke checks.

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

The C++ registry/session/store now supports typed choices, composite presets, safe display confirmation,
recovery journals, six audio routes, asynchronous output-device transactions, per-player camera/input preferences and native Enhanced Input key profiles. A generated DreamGUI reference page presents display, graphics, audio, gameplay and controls
categories with apply, revert, per-row/category/global default reset, automatic quality detection, unsaved-close confirmation and keyboard/mouse/gamepad rebinding with swap/replace conflict prompts. Xbox, PlayStation and Nintendo button labels are a per-player previewable preference. See [integration](Docs/Integration.md)
for contracts and limitations.

Implemented behaviour and validation boundaries:

- **Display** - HDR controls/calibration, monitor capabilities and interrupted-process display recovery are implemented and verified in the available environment. Physical HDR output and refresh-interval presentation timing remain hardware acceptance work.
- **Graphics** - engine scalability, automatic quality, render scale and upscaling with optional DLSS, FSR and XeSS adapters.
- **Audio** - physical unplug/replug and cold-start device restoration acceptance
- **Controls** - scrolling edges, keyboard/gamepad profiles across cold starts, optional secondary keys, category/context grouping, configurable menu shortcuts and modal focus restoration are verified. Sensitivity, inversion, FOV, dead zone and vibration gate use a native host adapter. Physical-device combinations remain a separate acceptance boundary.
- **Accessibility** - native colour correction, independent DreamGUI subtitles, interface scale, subtitle size and reduced motion support preview/revert/persistence. Both reference themes consume these preferences; custom themes must do the same. Details support long content, optional automatic scrolling and manual-reader ownership.
- **Language** - Simplified Chinese/English resources, CJK fonts, current-page glyph preparation and language restoration across native processes are implemented. The independent default-theme package has passed bilingual resource verification; each consuming host must validate its own cooked resources.
- **Host integration** - configurable scene preview and a separate gameplay benchmark entry/confirmation/interface. The host supplies the benchmark level, workload and results. The module never silently saves before handing control to it.

Layout:

```
Source/DreamSettings     Runtime core, providers, storage and automation tests
Source/DreamSettingsUI   Runtime DreamGUI FieldNotify presenter
DUI/Settings/           Default page source
Content/UI/             Generated layout asset
Content/Audio/          Optional six-channel reference SoundClasses
Docs/Integration.md     C++ integration and persistence contracts
Resources/Icon128.png
Examples/                Standalone example generator and host source
Extras/Upscalers/        Optional vendor adapters and installation instructions
```

DreamSettings is available under the [MIT License](LICENSE). DreamGUI, Unreal
Engine and vendor plugins are distributed separately under their respective terms.
