# Classic implementation

Use the [main README](../../../README.md) for the supported stock image.
The [contributor guide](../../../CONTRIBUTING.md) covers Docker and Linux
builds, staging, debugging, and the tests to run before changing the firmware.
This directory contains the Classic source layer applied to the
locally supplied V2.3 R11 source. [r11-source.sha256](r11-source.sha256)
pins the required files from Valkavalhalla's R12 source archive.

- [patches/series](patches/series) lists the downstream patches in build
  order. [fixes.patch](patches/fixes.patch) adds MP3 display details and
  changes how Recently Played looks up metadata. Its reader lives in
  [fixes/mp3_quality.h](fixes/mp3_quality.h).
- [release.patch](patches/release.patch) names the output and verifies the
  packaged changes. [theme.py](theme.py) writes the version from
  [VERSION](../../../VERSION) to the firmware information label.
- [ui.patch](patches/ui.patch) connects the native UI hooks.
  [addon](addon/) contains the Home renderer, list styling, playback
  views, and layout reload. Carry changes from generated staging trees
  back to the relevant source or patch before rebuilding.
- [classic-ui.json](classic-ui.json) contains the build defaults.
  [layout.py](layout.py) validates those values and writes the generated
  C header. [editor.html](editor.html) can also export the device CFG.
- [test_menu_palette.py](test_menu_palette.py) exercises the native
  configuration and row paths for both the stock and patched executables.

[Customize the UI](../../../docs/ui.md) for the editable fields and the
on-device reload workflow. [Stock V2.3 findings](../../../docs/stock-v2.3.md)
describes the native interfaces used by the patch.
