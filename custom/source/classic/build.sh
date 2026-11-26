#!/bin/sh
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ] ||
   { [ "$#" -eq 2 ] && [ "$2" != "--prepare-only" ]; }; then
    printf '%s\n' 'Usage: sh build.sh NEW_BUILD_DIRECTORY [--prepare-only]' >&2
    exit 2
fi

layout_file="${H2_CLASSIC_LAYOUT:-}"
if [ -n "$layout_file" ]; then
    layout_file="$(CDPATH= cd -- "$(dirname -- "$layout_file")" && pwd)/$(basename -- "$layout_file")"
fi
source_dir="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
version="$(cat "$source_dir/../../../VERSION")"
r11_source="${H2_R11_SOURCE:-$source_dir/../r11-source}"
if [ ! -d "$r11_source" ]; then
    printf '%s\n' 'Set H2_R11_SOURCE to source/r11-source from the Valkavalhalla R12 source archive.' >&2
    exit 1
fi
r11_source="$(CDPATH= cd -- "$r11_source" && pwd)"
stock="${H2_STOCK_IMAGE:-$source_dir/../../../firmware/stock/H2-Firmware-V2.3.upt}"
if [ -n "${H2_STOCK_IMAGE:-}" ]; then
    stock="$(CDPATH= cd -- "$(dirname -- "$stock")" && pwd)/$(basename -- "$stock")"
fi

mkdir -- "$1"
cd -- "$1"

python3 - "$r11_source" "$source_dir/r11-source.sha256" <<'PY'
from hashlib import sha256
from pathlib import Path
import sys

source, manifest = map(Path, sys.argv[1:])
verified_files = []
for line in manifest.read_text(encoding="ascii").splitlines():
    expected, name = line.split("  ", 1)
    path = source / name
    try:
        content = path.read_bytes()
    except OSError as error:
        raise SystemExit(f"Cannot read the pinned R11 source file {path}: {error.strerror}") from error
    if sha256(content).hexdigest() != expected:
        raise SystemExit(f"R11 source hash mismatch: {path}")
    verified_files.append((Path(name), content))

for path, content in verified_files:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(content)
print(f"Verified {len(verified_files)} R11 source files from Valkavalhalla's R12 release.")
PY
while IFS= read -r patch_name; do
    printf 'Applying H2 Classic %s\n' "$patch_name"
    patch --batch --forward --fuzz=0 -p1 < "$source_dir/patches/$patch_name"
done < "$source_dir/patches/series"
cp "$source_dir"/fixes/*.h "$source_dir"/addon/*.h analysis28/addon/
cp "$source_dir/layout.py" "$source_dir/test_menu_palette.py" analysis28/
python3 "$source_dir/layout.py" "$source_dir/classic-ui.json" analysis28/addon/classic-layout.h
if [ -n "$layout_file" ]; then
    python3 "$source_dir/layout.py" "$layout_file" analysis28/custom-layout.h
fi
mkdir upload
ln -s "$stock" upload/H2-Firmware-V2.3.upt

if [ "${2:-}" = "--prepare-only" ]; then
    exit 0
fi

command -v mkfs.ubifs >/dev/null || {
    printf '%s\n' 'Install mtd-utils to make the UBIFS image.' >&2
    exit 1
}

python3 - <<'PY'
from hashlib import sha256
from pathlib import Path

source = Path("upload/H2-Firmware-V2.3.upt").read_bytes()
expected = "289394f23dbea6943d512fa8cf08b4a2361227def515f397d14b7d301d3a1d20"
if sha256(source).hexdigest() != expected:
    raise SystemExit("Stock H2 firmware does not match the supported V2.3 image.")
Path("analysis28/SYSTEM.UBI").write_bytes(source[51200:58714112])
PY
python3 -m ubireader.scripts.ubireader_extract_files -o analysis28/rootfs analysis28/SYSTEM.UBI
cp -a analysis28/rootfs analysis28/buildroot

compile_addon() {
    python3 -m ziglang cc -target mipsel-linux-musl -march=mips32r2 -msoft-float \
        -mno-abicalls -fno-pic -G0 -O2 -ffreestanding -fno-stack-protector \
        -fno-unwind-tables -nostdlib -Wl,-T,analysis28/addon/link.ld \
        -Wl,-e,cassette_tick -Wl,--build-id=none analysis28/addon/cassette.c \
        -o analysis28/addon/cassette.elf
}
compile_addon
python3 analysis28/build.py
python3 "$source_dir/theme.py" analysis28/buildroot "$version"
python3 run_tests.py

if [ -n "$layout_file" ]; then
    cp analysis28/custom-layout.h analysis28/addon/classic-layout.h
    mv analysis28/buildroot analysis28/default-buildroot
    cp -a analysis28/rootfs analysis28/buildroot
    compile_addon
    python3 analysis28/build.py
    python3 "$source_dir/theme.py" analysis28/buildroot "$version"
fi

python3 analysis28/test_menu_palette.py "${layout_file:-$source_dir/classic-ui.json}"

mkfs.ubifs -r analysis28/buildroot -m 2048 -e 126976 -c 1024 -x lzo -l 5 \
    -j 8388608 -D analysis28/device-table.txt -o analysis28/rebuilt.ubifs
python3 analysis28/finalize.py
python3 analysis28/verify.py
