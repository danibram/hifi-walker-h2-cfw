# H2 Classic

Experimental firmware patches for the **HiFi Walker H2 USB-C** with the
supported HiBy V2.3 image. H2 Classic builds on Valkavalhalla's Cassette mod
and adds an alternative Home, configurable Now Playing views, and playback
display fixes. HiBy handles playback and Bluetooth.

## Versions

| Reference | What it contains |
| --- | --- |
| Cassette R12 | Valkavalhalla's upstream release. R12 changes the displayed version and retains the R11 features. |
| `v0.1.0` | H2 Classic fixes for MP3 information and Recently Played, with the inherited Cassette interface. |
| `v0.2.0-dev.1` | Experimental UI with a cover on Home, four Now Playing views, and font switching on the device. |
| `v0.2.0-dev.3` | Classic UI with updated cover art, status icons, and volume controls in the Now Playing timeline. |

See the [changelog](CHANGELOG.md) for details. The Git tags identify source
snapshots. Each new build displays its Classic version in the firmware
information screen, for example `V2.3 C0.2.0-dev.3`.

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

## Using Classic

- **Home** puts the native destinations on the left and the last cover
  available in memory on the right. The record illustration is the fallback.
- **Now Playing view** cycles through Classic, Artwork, Cassette, and Stock.
  Classic puts the current cover in a square and shows elapsed and
  remaining time below the progress bar.
- **UI font** cycles through Classic, HiBy, and fonts in `fonts/` on the
  microSD. The choice applies immediately. Classic uses your local
  `fonts/Helvetica.ttc` when available.
- **Reload Classic UI** applies supported colors and positions from
  `classic-ui.cfg` on the microSD.

[Install and roll back a test build](CONTRIBUTING.md#install-a-test-build) ·
[Customize the interface](docs/ui.md) ·
[Custom playlists plan](docs/custom-playlists.md)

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
See [publication scope](docs/publishing.md) for the planned source release and
the permissions to confirm. Published source archives can be checked against
their exact tag and commit. [Verify a GitHub release](docs/publishing.md#verify-a-github-release)
[Valkavalhalla's original release](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/)
