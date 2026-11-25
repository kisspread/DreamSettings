# Standalone example

This Windows example uses Unreal Engine 5.8.4 and the checked-in DreamSettings page. It opens the page when the game starts. Press **F10** to reopen it after closing it.

## Run the example

1. Install UE 5.8.4, the Visual Studio C++ toolchain for Unreal, Git, and Python 3.10 or newer.
2. From the root of the DreamSettings checkout, choose a new directory outside the checkout and outside any other project's `Plugins` folder:

   ```powershell
   py -3 Examples/create_host.py --out "$env:USERPROFILE/Documents/Unreal Projects/DreamSettingsExample"
   ```

   The script copies the current DreamSettings runtime files and fetches the verified [DreamGUI revision](https://github.com/kisspread/DreamGUI/commit/03db9eb9ece8ba55abdb9fe36e3b1417e881472a). These copies are isolated from the source checkout.

3. Open `DreamSettingsExample/SettingsHost.uproject` and rebuild when prompted. Use **Play → Standalone Game** to try the display settings. For a custom engine installation, select the 5.8.4 engine via **Switch Unreal Engine version**.

The example includes the input, audio, font, and packaging configuration for the shipped page. It uses the engine's Entry map. Game-specific features such as key mapping actions, camera sensitivity, and benchmark launching need integration with the consuming game's systems.

## Build and verify

Set `$ue` to the UE 5.8.4 installation directory and run these commands from the generated project:

```powershell
$project = (Resolve-Path SettingsHost.uproject).Path
& "$ue/Engine/Build/BatchFiles/Build.bat" SettingsHostEditor Win64 Development "-Project=$project" -WaitMutex
& "$ue/Engine/Binaries/Win64/UnrealEditor.exe" $project /Engine/Maps/Entry -game -windowed -ResX=1280 -ResY=720 -SettingsHostSmoke -culture=en
& "$ue/Engine/Binaries/Win64/UnrealEditor.exe" $project /Engine/Maps/Entry -game -windowed -ResX=1280 -ResY=720 -SettingsHostSmoke -culture=zh-Hans
```

The smoke test opens the shipped page, checks a host catalogue override, previews and reverts a real gamma change, and verifies text localization, the help image, and Enhanced Input initialization. The process exits with a status code and saves a JSON result and PNG under `Saved/Smoke` for each language.
