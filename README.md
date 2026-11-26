# H2 Classic 0.1.0

Experimental firmware patches for the **HiFi Walker H2 USB-C** on the
supported HiBy V2.3 image. This snapshot keeps Valkavalhalla’s Cassette
interface and adds MP3 bitrate and VBR details and cached Recently Played
metadata. It displays `V2.3 C0.1.0` on the device.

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

[Changelog](CHANGELOG.md) · [Installation and rollback](CONTRIBUTING.md) ·
[Publication scope](docs/publishing.md)
