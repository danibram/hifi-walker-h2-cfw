"""Exercise native row selection and decoded status resources on the patched player."""

import json
from pathlib import Path
import struct
import sys

from elftools.elf.elffile import ELFFile
from unicorn import UC_ARCH_MIPS, UC_HOOK_CODE, UC_MODE_LITTLE_ENDIAN, UC_MODE_MIPS32, Uc
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3, UC_MIPS_REG_PC,
    UC_MIPS_REG_RA, UC_MIPS_REG_S0, UC_MIPS_REG_S1, UC_MIPS_REG_S2, UC_MIPS_REG_S3,
    UC_MIPS_REG_S4, UC_MIPS_REG_SP, UC_MIPS_REG_T9, UC_MIPS_REG_V0,
)

from layout import interface_colors

STOP = 0x1000000
STACK = 0x10ff000
CONTEXT = 0x1010000
WIDGET = 0x1011000
CAPTION = 0x1012000
RECT = 0x1013000
BITMAP = 0x1014000
PIXELS = 0x1015000
RESOURCE_PATH = 0x101d000
TOPBAR = 0x101e000
STUB = STOP + 0x10
STORE_VIEW_FLAGS = STOP + 0x20
CONFIG = 0x760750
PRESERVED = (UC_MIPS_REG_S0, UC_MIPS_REG_S1, UC_MIPS_REG_S2, UC_MIPS_REG_S3, UC_MIPS_REG_S4)


def verify_player(path, expected, palette=None):
    cpu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_LITTLE_ENDIAN)
    cpu.mem_map(0x400000, 0x600000)
    cpu.mem_map(STOP, 0x200000)
    with path.open("rb") as source:
        for segment in ELFFile(source).iter_segments():
            if segment["p_type"] == "PT_LOAD":
                cpu.mem_write(segment["p_vaddr"], segment.data())

    def write(address, value):
        cpu.mem_write(address, struct.pack("<I", value))

    def read(address):
        return struct.unpack("<I", cpu.mem_read(address, 4))[0]

    # Model the view hierarchy and geometry. Execute the real color getter,
    # row formatters, text color setter and config-init epilogue.
    dependencies = {
        0x420180: CONTEXT,
        0x421d00: BITMAP,
        0x424860: 1,
        0x462b60: BITMAP,
        0x47d2c0: 0,
        0x47d380: 0,
        STUB: 0,
    }
    status_loads = []

    def native_boundary(emu, address, size, user_data):
        if address == 0x421d00:
            status_loads.append(emu.reg_read(UC_MIPS_REG_A0))
        emu.reg_write(UC_MIPS_REG_V0, dependencies[address])
        emu.reg_write(UC_MIPS_REG_PC, emu.reg_read(UC_MIPS_REG_RA))

    for address in dependencies:
        cpu.hook_add(UC_HOOK_CODE, native_boundary, begin=address, end=address)

    for offset in (0x74, 0x78):
        write(WIDGET + offset, STUB)
    write(WIDGET + 0x7c, 0x485fa0)
    # Record the native row formatter's flags without running text timers.
    cpu.mem_write(STORE_VIEW_FLAGS, struct.pack("<3I", 0xac850090, 0x03e00008, 0))
    write(WIDGET + 0x80, STORE_VIEW_FLAGS)
    write(WIDGET + 0x2c, 292)
    write(CONTEXT + 0x0c, 14)
    write(CAPTION, ord("A"))

    def call(entry, *args, limit=1000):
        for register, value in zip(
            (UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_A3), args
        ):
            cpu.reg_write(register, value)
        for i, value in enumerate(args[4:]):
            write(STACK + 16 + i * 4, value)
        cpu.reg_write(UC_MIPS_REG_T9, entry)
        cpu.reg_write(UC_MIPS_REG_SP, STACK)
        cpu.reg_write(UC_MIPS_REG_RA, STOP)
        cpu.emu_start(entry, STOP, count=limit)
        assert cpu.reg_read(UC_MIPS_REG_PC) == STOP, hex(entry)
        return cpu.reg_read(UC_MIPS_REG_V0)

    unaffected = {6: 0x123456, 9: 0x223344, 30: 17, 31: 19}
    # Simulate values the stock parser has just loaded from a theme.
    for index, value in {7: 0xffffff, 8: 0xedb72b, **unaffected}.items():
        write(CONFIG + index * 12 + 8, value)
    write(STACK + 0x2bc, STOP)
    for i in range(5):
        write(STACK + 0x2a8 + i * 4, 0x110 + i)

    assert call(0x420c5c) == 0
    assert cpu.reg_read(UC_MIPS_REG_SP) == STACK + 0x2c0
    assert [cpu.reg_read(reg) for reg in PRESERVED] == list(range(0x110, 0x115))
    assert tuple(call(0x420c80, index) for index in (7, 8)) == expected
    for index, value in unaffected.items():
        assert read(CONFIG + index * 12 + 8) == value

    # The native getter adjusts both list font sizes using the device setting.
    for font_setting in (0, 1, 2):
        dependencies[0x424860] = font_setting
        sizes = tuple(call(0x420c80, index) for index in (30, 31))
        adjustment = 2 * font_setting - 2
        assert sizes == (17 + adjustment, 19 + adjustment)
    dependencies[0x424860] = 1

    def assert_alignment(expected_x):
        # Check the flag supplied by the row formatter. The native renderer
        # uses it to center the glyph vertically within the row.
        flags = read(WIDGET + 0x90)
        assert flags & 0x80, (path, "missing vertical centering", hex(flags))
        call(0x486060, WIDGET, CONTEXT, RECT, 80)
        assert read(RECT) == expected_x

    for selected in (0, 1, 0, 1, 0):
        for entry, args, expected_x in (
            (0x421e80, (WIDGET, 0, CAPTION, selected), 14),
            (0x4aea20, (WIDGET, 0, CAPTION, selected, RECT), 14),
            (0x4aea20, (WIDGET, 4, CAPTION, selected, RECT), 226),
        ):
            write(WIDGET + 0x6c, 0xaabbcc)
            call(entry, *args)
            actual = read(WIDGET + 0x6c)
            assert actual == expected[selected], (path, hex(entry), selected, hex(actual))
            assert_alignment(expected_x)

    if palette is None:
        return

    def patched_call(site):
        instruction = read(site)
        assert instruction >> 26 == 3
        return (instruction & 0x03ffffff) << 2

    status_loader = patched_call(0x478ea4)
    status_foreground = patched_call(0x478684)
    assert patched_call(0x4787c4) == patched_call(0x4795d4) == status_foreground
    red, green, blue = bytes.fromhex(palette["bar_bg"][1:])
    ink = 0xff202327 if 3 * red + 6 * green + blue >= 1350 else 0xfff3efe4
    assert call(status_foreground) == ink
    call(patched_call(0x479334), WIDGET, 0x00ffffff)
    assert read(WIDGET + 0x6c) == ink

    # Follow the actual topbar load loop with a stub decoder. Each returned
    # bitmap must be stored where the vendor background and icon views use it.
    cpu.mem_write(BITMAP, struct.pack("<5I", PIXELS, 4, 4, 1, 1))
    assert call(0x478e60, TOPBAR, limit=10000) == 0
    assert status_loads == [1, 2, 3, 9, 10, 11, 12, 13, 21, 22, 23, 24]
    assert [read(TOPBAR + 0x94 + 4 * slot) for slot in range(12)] == [BITMAP] * 12

    def style(resource, width, height, *, format_size=4):
        size = 4 * width * height
        cpu.mem_write(BITMAP, struct.pack("<5I", PIXELS, size, format_size, width, height))
        cpu.mem_write(PIXELS, b"\x77" * (size + 4))
        assert call(status_loader, resource, limit=100000) == BITMAP
        assert status_loads[-1] == resource
        assert read(PIXELS + size) == 0x77777777
        return struct.unpack(f"<{width * height}I", cpu.mem_read(PIXELS, size))

    bar = style(1, 320, 25)
    assert bar[0] >= bar[320 * 12] >= bar[320 * 23] and bar[0] > bar[320 * 23]
    assert bar[-1] == 0xff000000 | int(palette["bar_line"][1:], 16)
    shell = style(10, 24, 13)
    low = style(11, 24, 13)
    assert shell[0] == shell[22] == 0 and shell[5 * 24 + 22] == 0xffa5b8ad
    assert shell[1] > shell[12 * 24 + 1] and low[2 * 24 + 3] != shell[2 * 24 + 3]
    capacity = style(9, 17, 13)
    assert capacity[2 * 17] > capacity[10 * 17]
    for row in range(13):
        for column in range(17):
            visible = 2 <= row <= 10 and column % 3 != 2
            assert (capacity[row * 17 + column] >> 24) == (255 if visible else 0)
    assert set(style(3, 16, 16)) == {(ink & 0xffffff) | 0x77000000}
    for inactive, active, width, height in ((21, 22, 8, 16), (24, 23, 13, 12)):
        assert set(style(active, width, height)) == {(ink & 0xffffff) | 0x77000000}
        inactive_pixels = set(style(inactive, width, height))
        assert len(inactive_pixels) == 1
        muted_ink = inactive_pixels.pop()
        assert muted_ink >> 24 == 0x77 and muted_ink & 0xffffff != ink & 0xffffff
    assert set(style(10, 24, 13, format_size=2)) == {0x77777777}

    # Status recoloring is specific to the native topbar loader.
    cpu.mem_write(RESOURCE_PATH, b"z:\\litegui\\theme1\\topbar\\topbar_bg.png\0")
    cpu.mem_write(BITMAP, struct.pack("<5I", PIXELS, 320 * 25 * 4, 4, 320, 25))
    cpu.mem_write(PIXELS, b"\x77" * (320 * 25 * 4))
    assert call(patched_call(0x421d50), RESOURCE_PATH, limit=100000) == BITMAP
    assert read(PIXELS) == 0x77777777


verify_player(Path("analysis28/rootfs/usr/bin/hiby_player"), (0xffffff, 0xedb72b))
palette = interface_colors(json.loads(Path(sys.argv[1]).read_text(encoding="utf-8")))
expected = tuple(
    0xff000000 | int(palette[key][1:], 16) for key in ("menu_text", "menu_selected_text")
)
verify_player(Path("analysis28/buildroot/usr/bin/hiby_player"), expected, palette)
print("PASS: native list colors and alignment, status bar, battery sprite bounds and capacity mask")
