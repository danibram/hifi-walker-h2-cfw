#!/bin/sh
set -eu

lab_dir="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"

if [ "$#" -gt 1 ]; then
    printf '%s\n' 'Usage: sh build-docker.sh [classic-ui.json]' >&2
    exit 2
fi

if [ "$#" -eq 1 ]; then
    design="$(CDPATH= cd -- "$(dirname -- "$1")" && pwd)/$(basename -- "$1")"
    test -f "$design"
    set -- --mount "type=bind,source=$design,target=/classic-ui.json,readonly" \
        --env H2_CLASSIC_LAYOUT=/classic-ui.json
fi

r11_source="${H2_R11_SOURCE:-$lab_dir/custom/source/r11-source}"
if [ ! -d "$r11_source" ]; then
    printf '%s\n' 'Set H2_R11_SOURCE to source/r11-source from the Valkavalhalla R12 source archive.' >&2
    exit 1
fi
r11_source="$(CDPATH= cd -- "$r11_source" && pwd)"
stock="${H2_STOCK_IMAGE:-$lab_dir/firmware/stock/H2-Firmware-V2.3.upt}"
if [ ! -f "$stock" ]; then
    printf '%s\n' 'Supply the stock V2.3 update at firmware/stock/H2-Firmware-V2.3.upt or set H2_STOCK_IMAGE.' >&2
    exit 1
fi
stock="$(CDPATH= cd -- "$(dirname -- "$stock")" && pwd)/$(basename -- "$stock")"
mkdir -p "$lab_dir/firmware/custom"
revision="$(git -C "$lab_dir" rev-parse --verify HEAD 2>/dev/null || printf 'unavailable')"
if [ "$revision" != unavailable ] && [ -n "$(git -C "$lab_dir" status --porcelain)" ]; then
    revision="$revision+dirty"
fi

docker run --rm "$@" \
    --mount "type=bind,source=$lab_dir,target=/lab,readonly" \
    --mount "type=bind,source=$r11_source,target=/inputs/r11-source,readonly" \
    --mount "type=bind,source=$stock,target=/inputs/stock.upt,readonly" \
    --mount "type=bind,source=$lab_dir/firmware/custom,target=/output" \
    --env H2_R11_SOURCE=/inputs/r11-source \
    --env H2_STOCK_IMAGE=/inputs/stock.upt \
    --env "H2_SOURCE_REVISION=$revision" \
    debian:bookworm-slim sh -eu -c '
        apt-get update
        apt-get install -y --no-install-recommends \
            ca-certificates fonts-dejavu-core mtd-utils patch python3-venv
        python3 -m venv /opt/h2-build
        export PATH="/opt/h2-build/bin:$PATH"
        python3 -m pip install ubi_reader pyelftools unicorn ziglang pillow

        work_dir="$(mktemp -d)"
        sh /lab/custom/source/classic/build.sh "$work_dir/classic"
        package="$work_dir/classic/deliverables/H2-V2.3-Classic-EXPERIMENTAL/H2-V2.3-Classic-EXPERIMENTAL.upt"
        version="$(cat /lab/VERSION)"
        output_dir="$(mktemp -d "/output/classic.$version.XXXXXX")"
        cp "$package" "$output_dir/"
        cd "$output_dir"
        sha256sum H2-V2.3-Classic-EXPERIMENTAL.upt > SHA256SUMS.txt
        sha256sum -c SHA256SUMS.txt
        printf "version=%s\nsource_revision=%s\n" "$version" "$H2_SOURCE_REVISION" > BUILD-INFO.txt
        if [ -n "${H2_CLASSIC_LAYOUT:-}" ]; then
            cp "$H2_CLASSIC_LAYOUT" classic-ui.json
            layout_checksum="$(sha256sum classic-ui.json)"
            printf "layout_sha256=%s\n" "${layout_checksum%% *}" >> BUILD-INFO.txt
        fi
        printf "\nOutput: firmware/custom/%s\n" "${output_dir##*/}"
    '
