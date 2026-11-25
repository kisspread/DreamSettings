# DreamSettings public delivery

Accept this release from the perspective of a developer with access to the public
DreamSettings and DreamGUI repositories, a supported Unreal Engine installation,
and any official vendor download they choose to install.

## Implementation

1. License project-owned code and assets under MIT. Keep the notices and terms
   of independently distributed dependencies with those dependencies.
2. Ship the existing default settings page, supporting assets, and English and
   Simplified Chinese resources with the core plugin. Document the exact DreamGUI
   revision verified with UE 5.8.4 on Windows. Consumers can run the saved UI
   assets directly. The authoring tools are needed when regenerating them.
3. Put a minimal C++ SettingsHost and its setup command in the public repository.
   It demonstrates opening the default page, input and settings lifecycle and
   project configuration. It must work with no DreamMenus project or vendor SDK.
4. Maintain the Win64 DLSS, FSR and XeSS adapters as companion plugins in this
   repository. Install the selected adapter and official vendor plugins as
   siblings under the consuming project's `Plugins/` directory. Pin verified
   archive versions and SHA-256 values. Keep archives, SDK binaries and download
   caches outside version control.
5. Make DreamMenus a consumer of the same adapter sources. Keep its baseline
   project configuration usable without the three SDKs. Explicitly enable the
   companions for vendor validation.

## Acceptance

- Generate the example from clean source. Build with UE 5.8.4 and run the English
  and Simplified Chinese smoke checks against the shipped page.
- Validate selecting one adapter and installing all three in a separate host
  using the pinned packages. Verify registration and actual rendering on the
  test GPU. Record hardware limits alongside the results.
- Commit the public plugin changes and update the DreamMenus submodule pin.

## Verification on Windows

The generated standalone example built with UE 5.8.4 and the pinned DreamGUI
revision. Both `-SettingsHostSmoke -culture=en` and `-SettingsHostSmoke -culture=zh-Hans`
passed with only the two project plugins installed. Checks covered the saved UI,
catalogue customization, live gamma preview and revert, help art, localized text
and Enhanced Input initialization.

The installer was exercised with the official ZIPs for XeSS alone and for all
three vendors. It reused a matching installation offline and rejected a modified
archive and a locally changed adapter while preserving existing files.

In DreamMenus, a Win64 Development editor build and Standalone rendering tests
passed with no vendor plugin enabled, with only XeSS enabled, and with all three
enabled. The tests verified registration, applied Native AA and Balanced modes
one at a time, read back render scale, and reverted the settings. Validation used
DX12 on an RTX 3090 Ti, where the FSR 4.1.2 package selected its 3.1.6 fallback.
This establishes source integration and runtime super resolution on that GPU.
AMD and Intel hardware, ML FSR, frame generation and Shipping builds require
separate validation.
