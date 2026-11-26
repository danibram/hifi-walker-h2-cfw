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
| `0.2.0-dev.3` | Development build with volume controls in the Classic Now Playing timeline. |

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

Run from the repository root with Docker running.

```sh
sh custom/build-docker.sh
```

Set `H2_STOCK_IMAGE` and `H2_R11_SOURCE` to absolute paths to use inputs
stored elsewhere. Each build creates a versioned directory under
`firmware/custom/` with the update image, `SHA256SUMS.txt`, and
`BUILD-INFO.txt`. Keep that directory if you want to reinstall the exact
build later.

## Using Classic

- **Home** puts the native destinations on the left and the last cover
  available in memory on the right. The record illustration is the fallback.
- **Now Playing view** cycles through Classic, Artwork, Cassette, and Stock.
  Classic puts the current cover inside the record and shows elapsed and
  remaining time below the progress bar.
- **UI font** cycles through Classic, HiBy, and fonts in `fonts/` on the
  microSD. The choice applies immediately. Classic uses your local
  `fonts/Helvetica.ttc` when available.
- **Reload Classic UI** applies supported colors and positions from
  `classic-ui.cfg` on the microSD.

[Install and roll back a test build](CONTRIBUTING.md#install-a-test-build) ·
[Customize the interface](docs/ui.md)

## Credits and source release

**Valkavalhalla** created H2 Cassette and supplied the inherited R11 patches
in the R12 source archive. HiBy and HiFi Walker provide the stock firmware.
See [publication scope](docs/publishing.md) for the planned source release and
the permissions to confirm. Published source archives can be checked against
their exact tag and commit. [Verify a GitHub release](docs/publishing.md#verify-a-github-release)
[Valkavalhalla's original release](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/)
