# Optional Win64 upscalers

DreamSettings already supports Unreal's native, TAAU and TSR modes. Install a
companion to add the matching vendor method and hardware-dependent quality modes.
This directory holds the adapter source and pins the official UE 5.8 archive
versions tested with DreamSettings. Get those archives from the vendors and
follow their terms, including any terms covering distribution of your game.

| Vendor | Companion | Official plugin package tested |
| --- | --- | --- |
| NVIDIA | DreamSettingsDLSS | [DLSS 8.9.0 for UE 5.8](https://developer.nvidia.com/rtx/dlss), including StreamlineNGXCommon |
| AMD | DreamSettingsFSR | [FSR 4.1.2 for UE 5.8](https://gpuopen.com/learn/ue-fsr/) |
| Intel | DreamSettingsXeSS | [XeSS 3.2.0 for UE 5.8](https://github.com/GameTechDev/XeSSUnrealPlugin/releases/tag/v3.2.0) |

## Install

Close the consuming project's editor. From the DreamSettings checkout, use
Python 3.11 or later and pass the path to the consuming project's `.uproject`.

```powershell
python Extras/Upscalers/install.py --project "C:/Games/MyGame/MyGame.uproject" --vendor dlss
```

Use `fsr` or `xess` for another vendor. Repeat `--vendor` to install more than
one. The command puts the selected adapter and official vendor plugin under the
consuming project's `Plugins/`, beside DreamSettings.
It includes the DreamSettings MIT notice with the adapter source. If copying the
adapter manually, include the repository's [LICENSE](../../LICENSE).

- Matching installations are reused as they are. The installer checks existing
  SDK descriptors and required files, and compares existing adapter sources to
  the bundled sources. It only needs an archive for a missing SDK directory.
- ZIP downloads are size and SHA-256 checked and cached in
  `%LOCALAPPDATA%/DreamSettings/Upscalers` by default. Use `--cache-dir <folder>`
  for a different cache, including a directory containing the locked ZIP names.
  If the download requires a vendor sign-in or license acceptance, download
  the locked archive from the official site and pass `--archive <file.zip>`
  with a single `--vendor`.
- Existing plugin folders are preserved, including older or changed versions.
  For an intentional upgrade, move the old folder out of Unreal's plugin search
  paths and rerun the installer. Development symbols and vendor intermediate
  files are skipped. Vendor license files and runtime binaries are kept.

Enable the installed vendor and its matching companion in your project
(`DLSS` and `DreamSettingsDLSS`, `FSR` and `DreamSettingsFSR`, or `XeSS` and
`DreamSettingsXeSS`). The DLSS plugin requires `StreamlineNGXCommon` as well.
Enable that dependency if the project explicitly disabled it. The installer
leaves your `.uproject` and renderer configuration as they are. Rebuild the
project and test **Upscaling method** and **Upscaling quality** in Standalone
Game on supported hardware. The companions register at startup and expose
super resolution and supported native-AA modes. Configure any separately
enabled vendor features according to the vendor's instructions.

Use the tested UE 5.8.4 and SDK combinations above when building these
companions. The FSR adapter uses a vendor interface that includes private UE
renderer headers, so retest it when updating either dependency.

Keep downloaded ZIPs and installed vendor directories out of your repository.
For an SDK-free checkout, keep optional vendor and companion refs disabled in
the shared project descriptor, or leave those refs out entirely.
