/* LiteGUI loads these bitmaps when a menu opens or the resource cache fills. */
static int menu_path_ends_with(const char *path, const char *suffix)
{
    const char *end = path;
    const char *tail = suffix;
    while (*end)
        ++end;
    while (*tail)
        ++tail;
    while (tail != suffix) {
        if (end == path)
            return 0;
        const char c = *--end;
        const char expected = *--tail;
        if (c != expected && !(expected == '/' && c == '\\'))
            return 0;
    }
    return end == path || end[-1] == '/' || end[-1] == '\\';
}

enum { MENU_TOGGLE_WIDTH = 48, MENU_TOGGLE_HEIGHT = 23 };

static void classic_style_menu_toggle(u32 *pixels, const char *label)
{
    enum { COVERAGE_STRIDE = MENU_TOGGLE_WIDTH + 2 };
    u8 coverage[COVERAGE_STRIDE * (MENU_TOGGLE_HEIGHT + 2)] = {0};
    Surface sprite = { .pixels = pixels, .width = MENU_TOGGLE_WIDTH, .height = MENU_TOGGLE_HEIGHT };
    const int right = MENU_TOGGLE_WIDTH - 4;
    rect(&sprite, 0, 0, sprite.width, sprite.height, 0);
    classic_text(&sprite, right - classic_text_width(label), (sprite.height - UI_GLYPH_SIZE) / 2,
                 right, label, 0xffffff);

    // HiBy can use the same resource on both the light and selected rows.
    // A one-pixel edge keeps the letters legible when the background changes.
    for (int y = 0; y < sprite.height; ++y)
        for (int x = 0; x < sprite.width; ++x)
            coverage[(y + 1) * COVERAGE_STRIDE + x + 1] = (u8)pixels[y * sprite.width + x];

    for (int y = 0; y < sprite.height; ++y) {
        for (int x = 0; x < sprite.width; ++x) {
            const u8 *sample = coverage + (y + 1) * COVERAGE_STRIDE + x + 1;
            unsigned alpha = *sample;
            if (sample[-1] > alpha) alpha = sample[-1];
            if (sample[1] > alpha) alpha = sample[1];
            if (sample[-COVERAGE_STRIDE] > alpha) alpha = sample[-COVERAGE_STRIDE];
            if (sample[COVERAGE_STRIDE] > alpha) alpha = sample[COVERAGE_STRIDE];
            const u32 color = classic_mix(CLASSIC_MENU_SELECTED_TEXT, CLASSIC_MENU_TEXT, (*sample + 4) >> 3);
            pixels[y * sprite.width + x] = alpha ? (alpha << 24) | color : 0;
        }
    }
}

static void classic_style_menu_bitmap(const char *path, ClassicBitmap *bitmap)
{
    if (!path || !bitmap || !bitmap->pixels || bitmap->bytes_per_pixel != 4)
        return;

    const int width = bitmap->width;
    const int height = bitmap->height;
    if (width == MENU_TOGGLE_WIDTH && height == MENU_TOGGLE_HEIGHT &&
        bitmap->size_bytes >= (u32)(width * height * 4)) {
        if (menu_path_ends_with(path, "list/on.png"))
            classic_style_menu_toggle((u32 *)bitmap->pixels, "On");
        else if (menu_path_ends_with(path, "list/off.png"))
            classic_style_menu_toggle((u32 *)bitmap->pixels, "Off");
        return;
    }

    const int background = width == 320 && height == 240 &&
                           menu_path_ends_with(path, "list/bg.png");
    const int selection = width == 318 && height == 31 &&
                          menu_path_ends_with(path, "list/select.png");
    if ((!background && !selection) || bitmap->size_bytes < (u32)(width * height * 4))
        return;

    // The decoded bitmap is heap-owned by LiteGUI and is styled before sharing.
    u32 *pixels = (u32 *)bitmap->pixels;
    for (int y = 0; y < height; ++y) {
        u32 *row = pixels + y * width;
        u32 color;
        if (selection)
            color = y == height - 1 ? 0 : 0xff000000u | classic_selection_color(y, height - 1);
        else
            color = 0xff000000u | (y < 25 ? classic_status_color(y) : CLASSIC_MENU_BG);
        for (int x = 0; x < width; ++x)
            row[x] = color;

        if (selection && y < height - 1) {
            for (int x = 0; x < 3; ++x)
                row[x] = 0xff000000u | CLASSIC_MENU_MARKER;
        } else if (background && y >= 57 && (y - 57) % 30 == 0) {
            for (int x = 12; x < 308; ++x)
                row[x] = 0xff000000u | CLASSIC_MENU_LINE;
        }
    }
}

ClassicBitmap *classic_load_menu_bitmap(const char *path)
{
    ClassicBitmap *bitmap = ((ClassicBitmap *(*)(const char *))0x462b60)(path);
    classic_style_menu_bitmap(path, bitmap);
    return bitmap;
}

int classic_apply_list_colors(void)
{
    // HiBy's loaded config table holds one 12-byte record per ID.
    volatile u32 *const colors = (volatile u32 *)0x760750;
    colors[7 * 3 + 2] = 0xff000000u | CLASSIC_MENU_TEXT; // list_text_color
    colors[8 * 3 + 2] = 0xff000000u | CLASSIC_MENU_SELECTED_TEXT; // list_text_focus_color
    return 0;
}
