# H2 Classic

![H2 Classic Now Playing screen](now-playing.png)

Custom firmware patches for the **HiFi Walker H2 USB-C** on HiBy V2.3,
building on Valkavalhalla's H2 Cassette.

[Download H2 Classic](https://github.com/danibram/hifi-walker-h2-cfw/releases/latest) ·
[Installation and rollback](CONTRIBUTING.md#install-a-test-build) ·
[All releases](https://github.com/danibram/hifi-walker-h2-cfw/releases)

## What H2 Classic adds

- **Split Home and restyled menus.** Home shows navigation and the last
  available album cover side by side, with a record illustration as a
  fallback. Library lists and settings share the new colors and selection
  styling. The status bar has updated playback, speaker, and battery icons.
- **Two new Now Playing layouts.** **Classic** shows square album art,
  track details, audio quality, and elapsed and remaining time. **Artwork**
  uses a dedicated cover panel. The view selector also offers **Cassette**
  and **Stock**.
- **Volume in the playback timeline.** In Classic, pressing a volume key
  shows the level beside the audio format and uses the progress bar as a
  volume meter until the dialog closes.
- **Custom fonts from the microSD card.** Copy your own font files to
  `fonts/` and switch between them on the player, without rebuilding the
  firmware. [Setup instructions](#custom-fonts)
- **Custom layouts.** Use the [visual editor](custom/source/classic/editor.html)
  to adjust supported colors and positions. Export `classic-ui.cfg` to the
  microSD and apply it from **Reload Classic UI**. [Customization guide](docs/ui.md)
- **Playback information fixes.** See MP3 bitrate and VBR, with a sample
  rate fallback when HiBy omits it. Recently Played reuses cached Album
  Artist metadata. The selected Now Playing view draws as soon as it opens.

Valkavalhalla's Cassette R12 supplies the cassette animation, screen-off
controls, seek preview, and folder track numbering. HiBy handles audio
playback and Bluetooth. [Upstream changes and credits](CHANGELOG.md#cassette-r12--valkavalhalla)

## Custom fonts

I've added the fonts that worked well for me on the H2 to the
[fonts folder](https://github.com/danibram/hifi-walker-h2-cfw/tree/main/fonts).

1. Create a `fonts` folder at the root of the microSD card.
2. Copy a `.ttf`, `.otf`, or `.ttc` file directly into that folder.
3. On the H2, open **Settings → UI font** and press the center button to
   cycle through **Classic**, **HiBy (stock)**, and the fonts on the card.
   The selected font applies immediately to menus, lists, and Now Playing.

Download [Pixel Operator Regular](fonts/PixelOperator.ttf?raw=true) by
Jayvee Enaguas from the 2018 CC0 1.0 release.
[License](fonts/PixelOperator-LICENSE.txt) · [Font family](https://www.dafont.com/pixel-operator.font)

## Releases

| Release | What it contains |
| --- | --- |
| [H2 Classic v0.3.0](https://github.com/danibram/hifi-walker-h2-cfw/releases/tag/v0.3.0) | Classic UI, custom fonts and layouts, and playback information fixes, with an installable `.upt`. |
| [Classic v0.1.0](https://github.com/danibram/hifi-walker-h2-cfw/releases/tag/v0.1.0) | Playback fixes on the Cassette interface, with source and build scripts. |
| [Cassette R12](https://github.com/danibram/hifi-walker-h2-cfw/releases/tag/r12-reference) | Valkavalhalla's R12 patch scripts and upstream download. |
| [Official V2.3](https://github.com/danibram/hifi-walker-h2-cfw/releases/tag/stock-v2.3) | HiFi Walker's stock firmware for the supported H2 USB-C revision. |

See the [changelog](CHANGELOG.md) for details. The Git tags identify source
snapshots. Each new build displays its Classic version in the firmware
information screen, for example `V2.3 C0.3.0`.

## Supported base and build inputs

| Input | Local path |
| --- | --- |
| HiBy V2.3 for the HiFi Walker H2 USB-C | `firmware/stock/H2-Firmware-V2.3.upt` |
| R11 source from Valkavalhalla's R12 patch source archive | `custom/source/r11-source/` |

Obtain the stock image from HiFi Walker. The accepted SHA-256 is
`289394f23dbea6943d512fa8cf08b4a2361227def515f397d14b7d301d3a1d20`.
Compatibility depends on the hardware revision and this exact image.
[HiFi Walker Download Center](https://hifiwalker.com/pages/download)

Extract `source/r11-source` from the R12 patch source archive. The build
checks each inherited file against its pinned hash.
[Valkavalhalla's release and source archive](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/)

Place the downloaded `.upt` and the extracted `source/r11-source` directory
at the paths in the table. Start Docker and run from the repository root.

```sh
./build
```

Set `H2_STOCK_IMAGE` and `H2_R11_SOURCE` to absolute paths to use inputs
stored elsewhere. To build with a custom UI design, run `./build /path/to/classic-ui.json`.
Each build creates a versioned directory under
`firmware/custom/` with the update image, `SHA256SUMS.txt`, and
`BUILD-INFO.txt`. Follow the installation steps to copy a specific build to
your microSD. [Install a test build](CONTRIBUTING.md#install-a-test-build)

## Stock V2.3 performance findings

- **Home creation.** Stock decodes nine PNGs and allocates about 464 KiB
  for their bitmaps per screen creation. The teardown freed all nine in
  20 emulated cycles. A Classic patch could avoid loading launcher assets
  that its Home screen does not use.
- **Explorer navigation.** Directory setup can run a music database scan
  synchronously. Its empty-directory check can also read every entry when
  a folder contains only unsupported files. This is a candidate for
  reducing time spent waiting on the SD card during navigation.
- **Explorer memory leak under allocation failure.** Scan setup can skip
  cleanup and leave up to 1,808 bytes of buffers and one allocated list
  live. A fix would release allocations that succeeded before returning
  the error.

These changes are candidates for future patches. The findings were
verified by emulating the stock player. Transition times and memory use
during normal operation still need measurement on the H2.
[Stock performance notes and verification details](docs/stock-v2.3.md#performance-and-memory)

## Credits and source release

**Valkavalhalla** created H2 Cassette and supplied the inherited R11 patches
in the R12 source archive. HiBy and HiFi Walker provide the stock firmware.
Published source archives can be checked against their exact tag and commit.
[Verify a GitHub release](docs/publishing.md#verify-a-github-release)
[Valkavalhalla's original release](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/)

[Planned feature — custom playlists](docs/custom-playlists.md)
