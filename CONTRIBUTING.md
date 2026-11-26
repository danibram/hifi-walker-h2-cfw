# Building H2 Classic 0.1.0

Follow the [input setup](README.md#supported-base-and-build-inputs) and
run `sh custom/build-docker.sh`. The builder stages the pinned R11 files,
applies the fixes and release patches, runs the inherited tests, and
verifies the rebuilt package.

## Install a test build

Keep the known-good official update and your device backups locally. Use
the exact output directory printed by the build. From that directory, check
`SHA256SUMS.txt` with `shasum -a 256 -c SHA256SUMS.txt` on macOS or
`sha256sum -c SHA256SUMS.txt` on Linux. Save any previous `update.upt` before
replacing it on the microSD. Copy the new image to the card root as
`update.upt`, compare that file against the build with `cmp`, and then eject
the card. On the H2, start the update from **System Settings → Firmware
Update**. Record the build hash in any hardware test result.
[HiFi Walker update guide](https://hifiwalker.com/blogs/hifi-walker-h2/h2-firmware-update-guide)

## Rollback

Keep the checked output directory of a build you have tried on your H2.
Use its saved update image and checksum to reinstall that exact build.
To rebuild these corrections, check out the `v0.1.0` tag and supply the
pinned stock and upstream source inputs again.
