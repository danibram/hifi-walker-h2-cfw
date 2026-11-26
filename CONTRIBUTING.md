# Building and debugging H2 Classic

## Where changes go

| Change | Source |
| --- | --- |
| UI drawing, launcher, list styling, and presentation hooks | [UI patch](custom/source/classic/patches/ui.patch) and [add-on headers](custom/source/classic/addon/) |
| MP3 information and metadata reads outside menu scrolling | [Fixes patch](custom/source/classic/patches/fixes.patch) and [MP3 reader](custom/source/classic/fixes/mp3_quality.h) |
| Layout defaults and editor | [classic-ui.json](custom/source/classic/classic-ui.json), [layout.py](custom/source/classic/layout.py), and [editor.html](custom/source/classic/editor.html) |
| Order of downstream patches | [patches/series](custom/source/classic/patches/series) |
| Package checks and firmware version | [Release patch](custom/source/classic/patches/release.patch) and [VERSION](VERSION) |
| Inherited R11 baseline | Local `H2_R11_SOURCE` directory from the R12 source archive, verified against [r11-source.sha256](custom/source/classic/r11-source.sha256) |
| Current build entry points | [build.sh](custom/source/classic/build.sh) and [build-docker.sh](custom/build-docker.sh) |

The build verifies and copies the pinned R11 files into a fresh work
directory and applies the listed patches in order. Put independent
metadata behavior in the fixes layer. Changes that need the new UI
lifecycle, such as deferring playback metadata reads until after the first
frame, belong to the UI layer. When debugging a staged file, carry the
change back to its patch or source module and prepare another fresh tree.
Patch staging rejects reversed patches and disables fuzzy matching.

## Build and inspect

Run the commands from the directory containing the main README. Follow the
[input setup](README.md#supported-base-and-build-inputs) and set
`H2_R11_SOURCE` and `H2_STOCK_IMAGE` in your shell if using external paths.
Staging needs the R11 source and Python 3. It can run before supplying the
stock image, MIPS compiler, or UBIFS utilities:

```sh
work_dir=$(mktemp -d)
sh custom/source/classic/build.sh "$work_dir/staged" --prepare-only
```

This checks patch application and layout generation. A full build verifies
the official image's SHA-256, extracts stock UBIFS, compiles the add-on as
MIPS32r2 little-endian, verifies the original instruction at each patch site,
and injects the add-on into the stock ELF. It runs the MIPS regressions,
rebuilds the filesystem, and checks the final package against stock.

Use `sh custom/build-docker.sh` for a container build. Use a direct Linux
build to keep the staged tree and failure logs for inspection. Install
`mtd-utils` with LZO and DejaVu Sans, then use a Python
environment with `ubi_reader`, `pyelftools`, `unicorn`, `ziglang`, and `pillow`.
Capstone is optional for the disassembly script.

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install ubi_reader pyelftools unicorn ziglang pillow
work_dir=$(mktemp -d)
sh custom/source/classic/build.sh "$work_dir/classic"
```

If you pass a JSON design to the Docker build, the script first runs the
inherited suite against the default design. It then builds the requested
design from another clean rootfs copy and runs the native menu-palette test
against that build before packaging. Use the hardware checks below for its
complete visual behavior.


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

Keep the complete output directory of a build you have tested on the H2.
To reinstall that exact image, check its SHA-256 and follow the same SD
installation steps. Keep the compatible official image available as a
recovery option.

To rebuild an older source snapshot, check it out in a separate worktree
and supply the pinned inputs by absolute path. For example, from the main
repository run the following commands.

```sh
git worktree add --detach ../h2-classic-v0.1.0 v0.1.0
cd ../h2-classic-v0.1.0
H2_STOCK_IMAGE=/absolute/path/to/H2-Firmware-V2.3.upt \
H2_R11_SOURCE=/absolute/path/to/r11-source \
sh custom/build-docker.sh
```

When iterating on the UI, increment the development version in `VERSION` and
record the changes in `CHANGELOG.md` before tagging the next snapshot.
`BUILD-INFO.txt` records the source revision and marks builds made with local
changes. `SHA256SUMS.txt` identifies the exact binary regardless of version.

## Debug a change

1. Record the exact output directory and its SHA-256, the H2 hardware
   revision, the selected view or theme, and the steps that trigger the
   issue. When copying the update to a device, use the file from the output
   directory just printed by the build and compare it with `update.upt` on
   the card. Include the contents of `BUILD-INFO.txt` when available.
2. Reproduce the behavior on stock or on a known-good build with the same
   settings, track, and navigation steps. For a drawing glitch, distinguish
   the first frame, the focused row, and the row that loses focus. A short
   video at a higher frame rate can show which screen was drawn.
3. Find the native routine from the first operation that differs. Use the
   stock executable from `analysis28/rootfs/usr/bin/hiby_player`. Resolve
   virtual addresses through its ELF load segments, check the original
   instruction, and trace the next caller or redraw before changing code.
4. Add the smallest focused check that can reproduce the difference. The
   native tests model peripheral and UI dependencies where needed. A passing
   state or framebuffer assertion describes the tested path. Confirm actual
   screen transitions, wheel response, and sound on the H2.
5. Run a clean build and compare the package against stock. For firmware
   behavior, validate the exact file copied to the microSD.

From a full build's working directory, useful entries are:

| Path or command | Purpose |
| --- | --- |
| `analysis28/rootfs/usr/bin/hiby_player` | Original stock executable |
| `analysis28/buildroot/usr/bin/hiby_player` | Patched executable |
| `analysis28/addon/cassette.elf` | Compiled add-on and its symbols |
| `analysis28/patches.json` | Virtual addresses and original/replacement words written by the patcher |
| `validation/*-test-results.txt` | Logs from the inherited MIPS suite |
| `python3 analysis28/test_menu_palette.py /absolute/path/to/classic-ui.json` | Native color, alignment, and font-setting test for the design built into the current binary |
| `python3 analysis28/disasm.py 0x420c80 0x98` | Disassemble the stock configuration getter with Capstone |

For menu builds, test Home and the affected lists on the first frame, then
move the wheel in both directions. Check the selected row and the row it
leaves, and repeat at small and large font settings. For playback builds,
enter Now Playing from a list on a running track, then on a new track. Check
seek preview and commit, the four playback views, screen-off buttons, and
continuous audio. Keep the same test track and microSD when comparing against
stock.

See [verified stock observations](docs/stock-v2.3.md) before moving a native
hook. To port to a new official base, establish its hardware compatibility,
check its complete hash, rediscover the changed call sites and data layouts,
and repeat the package and hardware checks before adding support.
