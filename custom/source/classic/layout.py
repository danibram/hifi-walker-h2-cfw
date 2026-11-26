"""Validate a Classic design and emit the C constants used by its renderer."""

import json
from pathlib import Path
import re
import sys


FIELDS = {
    "art": (("x", 14, 0, 218), ("y", 42, 25, 138)),
    "title": (("x", 130, 0, 304), ("y", 98, 25, 216), ("width", 176, 16, 320)),
    "progress": (
        ("x", 14, 0, 319), ("y", 194, 25, 239),
        ("width", 292, 1, 320), ("height", 12, 1, 24),
    ),
    "times": (("y", 212, 25, 224),),
}
COLORS = {
    "background": "#f3efe4", "title_color": "#183d43",
    "secondary": "#465e59", "divider": "#d3dbcf",
    "progress_track": "#c6d0c5", "progress_fill": "#238fd0",
}


INTERFACE_COLORS = {
    "menu_bg": "#f3efe4", "menu_line": "#d3dbcf",
    "menu_text": "#183d43", "menu_selected": "#235c59",
    "menu_selected_text": "#fff4d9", "menu_marker": "#efc478",
    "bar_bg": "#152326", "bar_line": "#67847b",
}

BATTERY_FILL = "#75b649"

DEFAULT_INTERFACE = {
    **INTERFACE_COLORS,
    "menu_selected": "#225880", "menu_selected_text": "#fffaf2", "menu_marker": "#badfeb",
    "bar_bg": "#e4e8eb", "bar_line": "#a2aab0",
    "battery_fill": BATTERY_FILL,
}


def interface_colors(layout):
    values = layout.get("interface", INTERFACE_COLORS)
    if not isinstance(values, dict) or set(values) - {"battery_fill"} != set(INTERFACE_COLORS):
        raise ValueError("Campos incorrectos en interface")
    for key, value in values.items():
        if not isinstance(value, str) or not re.fullmatch(r"#[0-9a-fA-F]{6}", value):
            raise ValueError(f"interface.{key} debe tener formato #RRGGBB")
    return {"battery_fill": BATTERY_FILL, **values}


def constants(layout):
    if not isinstance(layout, dict) or set(layout) - {"interface"} != {*FIELDS, "colors"}:
        raise ValueError("Secciones esperadas: art, title, progress, times, colors e interface opcional")

    for section, fields in FIELDS.items():
        values = layout[section]
        if not isinstance(values, dict) or set(values) != {field[0] for field in fields}:
            raise ValueError(f"Campos incorrectos en {section}")
        for key, _, minimum, maximum in fields:
            value = values[key]
            if type(value) is not int or not minimum <= value <= maximum:
                raise ValueError(f"{section}.{key} debe estar entre {minimum} y {maximum}")
            yield f"CLASSIC_{section.upper()}_{key.upper()}", value

    for section in ("title", "progress"):
        values = layout[section]
        if values["x"] + values["width"] > 320:
            raise ValueError(f"{section} sobrepasa el borde derecho")
    if layout["progress"]["y"] + layout["progress"]["height"] > 240:
        raise ValueError("progress sobrepasa el borde inferior")

    colors = layout["colors"]
    if not isinstance(colors, dict) or set(colors) != set(COLORS):
        raise ValueError("Campos incorrectos en colors")
    for key, color in colors.items():
        if not isinstance(color, str) or not re.fullmatch(r"#[0-9a-fA-F]{6}", color):
            raise ValueError(f"colors.{key} debe tener formato #RRGGBB")
        yield f"CLASSIC_{key.upper()}", "0x" + color[1:]


    for key, color in interface_colors(layout).items():
        yield f"CLASSIC_{key.upper()}", "0x" + color[1:]


def main():
    mode = sys.argv[1]
    if mode == "--schema":
        print(json.dumps({"fields": FIELDS, "colors": COLORS, "interface": DEFAULT_INTERFACE,
                          "legacyInterface": INTERFACE_COLORS}, ensure_ascii=False))
        return
    source, target = map(Path, sys.argv[1:])
    try:
        entries = list(constants(json.loads(source.read_text(encoding="utf-8"))))
    except (ValueError, OSError) as error:
        raise SystemExit(str(error)) from error
    runtime_names = [
        *(f"CLASSIC_{section.upper()}_{key.upper()}"
          for section, fields in FIELDS.items() for key, *_ in fields),
        *(f"CLASSIC_{key.upper()}" for key in COLORS),
        "CLASSIC_BAR_BG", "CLASSIC_BAR_LINE",
    ]
    defaults = dict(entries)
    definitions = []
    for name, value in entries:
        if name not in runtime_names:
            definitions.append(f"#define {name} {value}")
    definitions.append("enum {")
    definitions.extend(f"    SLOT_{name}," for name in runtime_names)
    definitions.append("    CLASSIC_LAYOUT_COUNT")
    definitions.append("};")
    definitions.append("static u32 classic_layout[CLASSIC_LAYOUT_COUNT] = {")
    definitions.extend(f"    [SLOT_{name}] = {defaults[name]}," for name in runtime_names)
    definitions.append("};")
    definitions.extend(f"#define {name} ((int)classic_layout[SLOT_{name}])" for name in runtime_names)
    definitions.append("static const ClassicLayoutField classic_layout_fields[] = {")
    for section, fields in FIELDS.items():
        for key, _, minimum, maximum in fields:
            definitions.append(f'    {{"{section}.{key}", {minimum}, {maximum}, 0}},')
    for key in COLORS:
        definitions.append(f'    {{"colors.{key}", 0, 0xffffff, 1}},')
    for key in ("bar_bg", "bar_line"):
        definitions.append(f'    {{"interface.{key}", 0, 0xffffff, 1}},')
    definitions.append("};")
    target.write_text("\n".join(definitions) + "\n")


if __name__ == "__main__":
    main()
