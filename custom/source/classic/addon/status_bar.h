enum {
    STATUS_BACKGROUND = 1,
    STATUS_SPEAKER = 2,
    STATUS_MUTE = 3,
    STATUS_CAPACITY = 9,
    STATUS_BATTERY = 10,
    STATUS_BATTERY_LOW = 11,
    STATUS_PAUSE = 12,
    STATUS_PLAY = 13,
    STATUS_BLUETOOTH_IDLE = 21,
    STATUS_BLUETOOTH_ACTIVE = 22,
    STATUS_HIBYLINK_IDLE = 24,
    STATUS_BITMAP_COUNT = 12,
    STATUS_MEDALLION_SIZE = 13,
    STATUS_VOLUME_ICON_SIZE = 16,
};

static u8 classic_native_volume_alpha[2][STATUS_VOLUME_ICON_SIZE * STATUS_VOLUME_ICON_SIZE];

u32 classic_status_foreground(void)
{
    const u32 background = CLASSIC_BAR_BG;
    const unsigned lightness = 3 * (background >> 16) + 6 * ((background >> 8) & 255) +
                               (background & 255);
    return lightness >= 1350 ? 0xff202327 : 0xfff3efe4;
}

void classic_set_status_text_color(void *view)
{
    if (view)
        ((void (*)(void *, u32))field(view, 0x7c))(view, classic_status_foreground());
}

static u32 classic_battery_cell(u32 fill, int row)
{
    if (row == 2)
        return classic_mix(fill, 0xffffff, 13);
    if (row < 6)
        return classic_mix(fill, 0xffffff, 4);
    return classic_mix(fill, 0, row == 10 ? 13 : 4);
}

static u32 classic_battery_shell(int x, int y, int low)
{
    if (x == 0)
        return 0;
    if (x > 21)
        return y == 5 ? 0xffa5b8ad : y == 6 ? 0xff718a80 : y == 7 ? 0xff435c58 : 0;
    if (y == 0)
        return 0xffc4d5ca;
    if (y == 12)
        return 0xff526d65;
    if (x == 1 || x == 21)
        return y < 6 ? 0xff96aca0 : 0xff637e73;
    if (low && x >= 3 && x <= 4 && y >= 2 && y <= 10)
        return 0xff000000 | classic_battery_cell(0xd94d39, y);
    return y == 1 ? 0xff122023 : y >= 9 ? 0xff314845 : 0xff243735;
}

static void classic_status_medallion(u32 *pixels, int width, int height, int resource)
{
    static const char *const bluetooth[] = {
        "   #   ", "   ##  ", "#  # # ", " # #  #", "  ## # ", "   ##  ",
        "  ## # ", " # #  #", "#  # # ", "   ##  ", "   #   ",
    };
    static const char *const speaker[] = {
        "   ##    ", "  # #  # ", "##  # # #", "#   # # #",
        "##  # # #", "  # #  # ", "   ##    ",
    };
    const int is_speaker = resource == STATUS_SPEAKER || resource == STATUS_MUTE;
    const int glyph_height = is_speaker ? 7 : 11;
    const int glyph_top = height / 2 - glyph_height / 2;
    const int glyph_left = width / 2 - (is_speaker ? 4 : 3);
    const u32 ink = resource == STATUS_BLUETOOTH_IDLE ? 0xffb8dce9 : 0xfff3f8ef;
    const u32 rim = is_speaker ? 0xffa3aaa8 : 0xff7db2c6;
    const u32 highlight = is_speaker ? 0xff727c7a : 0xff478aa2;
    const u32 face = is_speaker ? 0xff555f5e : 0xff346f85;
    const u32 shadow = is_speaker ? 0xff394342 : 0xff23576d;

    for (int y = 0; y < height; ++y) {
        const int dy = y - height / 2;
        const int gy = y - glyph_top;
        for (int x = 0; x < width; ++x) {
            const int dx = x - width / 2;
            const int distance = dx * dx + dy * dy;
            const int gx = x - glyph_left;
            u32 color = 0;
            if (distance <= 40)
                color = dy <= -5 ? rim : dy >= 5 ? shadow : dy < 0 ? highlight : face;
            if (color && gx >= 0 && gy >= 0 && gy < glyph_height) {
                if (is_speaker && gx < 9 && speaker[gy][gx] == '#')
                    color = ink;
                if (!is_speaker && gx < 7 && bluetooth[gy][gx] == '#')
                    color = ink;
            }
            *pixels++ = color;
        }
    }
}

static void classic_style_status_bitmap(int resource, ClassicBitmap *bitmap)
{
    if (!bitmap || !bitmap->pixels || bitmap->bytes_per_pixel != 4)
        return;

    const int width = bitmap->width;
    const int height = bitmap->height;
    if (width <= 0 || width > 320 || height <= 0 || height > 25 ||
        bitmap->size_bytes < (u32)(width * height * 4))
        return;

    u32 *pixels = (u32 *)bitmap->pixels;
    if (resource == STATUS_SPEAKER || resource == STATUS_MUTE ||
        resource == STATUS_BLUETOOTH_IDLE || resource == STATUS_BLUETOOTH_ACTIVE) {
        if (width >= STATUS_MEDALLION_SIZE && height >= STATUS_MEDALLION_SIZE) {
            classic_status_medallion(pixels, width, height, resource);
            return;
        }
    }
    if ((resource == STATUS_PLAY || resource == STATUS_PAUSE) &&
        ((width == CLASSIC_TRANSPORT_SIZE && height == CLASSIC_TRANSPORT_SIZE) ||
         (width == 8 && height == 16))) {
        Surface surface = { .pixels = pixels, .width = width, .height = height };
        rect(&surface, 0, 0, width, height, 0);
        classic_transport_icon(&surface, 0, (height - width) / 2, width, resource == STATUS_PAUSE, 0xff000000);
        return;
    }

    u32 ink = classic_status_foreground() & 0xffffff;
    if (resource == STATUS_BLUETOOTH_IDLE || resource == STATUS_HIBYLINK_IDLE)
        ink = classic_mix(ink, CLASSIC_BAR_BG, 10);
    for (int y = 0; y < height; ++y) {
        if (resource == STATUS_BACKGROUND) {
            const u32 color = 0xff000000 | classic_status_color(y);
            for (int x = 0; x < width; ++x)
                *pixels++ = color;
        } else if (resource == STATUS_CAPACITY) {
            // The stock battery animation crops this segmented fill by width.
            const u32 color = 0xff000000 | classic_battery_cell(CLASSIC_BATTERY_FILL, y);
            for (int x = 0; x < width; ++x)
                *pixels++ = y >= 2 && y <= 10 && x % 3 != 2 ? color : 0;
        } else if (resource == STATUS_BATTERY || resource == STATUS_BATTERY_LOW) {
            for (int x = 0; x < width; ++x)
                *pixels++ = classic_battery_shell(x, y, resource == STATUS_BATTERY_LOW);
        } else {
            // Keep the native indicator shapes and their antialiased edges.
            for (int x = 0; x < width; ++x, ++pixels) {
                const u32 alpha = *pixels & 0xff000000;
                *pixels = alpha ? alpha | ink : 0;
            }
        }
    }
}

ClassicBitmap *classic_load_status_bitmap(int resource)
{
    ClassicBitmap *bitmap = 0;
    if (resource == STATUS_PLAY || resource == STATUS_PAUSE) {
        // LiteGUI uses the bitmap dimensions to lay out the transport view.
        bitmap = ((ClassicBitmap *(*)(int, int, int))0x461c20)(
            CLASSIC_TRANSPORT_SIZE, CLASSIC_TRANSPORT_SIZE, 0);
    } else if (resource == STATUS_BLUETOOTH_IDLE || resource == STATUS_BLUETOOTH_ACTIVE) {
        bitmap = ((ClassicBitmap *(*)(int, int, int))0x461c20)(
            STATUS_MEDALLION_SIZE, STATUS_MEDALLION_SIZE, 0);
    }
    if (!bitmap)
        bitmap = ((ClassicBitmap *(*)(int))0x421d00)(resource);
    // Keep the original masks for the volume controls before styling the topbar.
    if ((resource == STATUS_SPEAKER || resource == STATUS_MUTE) &&
        bitmap && bitmap->pixels && bitmap->bytes_per_pixel == 4 &&
        bitmap->width == STATUS_VOLUME_ICON_SIZE && bitmap->height == STATUS_VOLUME_ICON_SIZE &&
        bitmap->size_bytes >= STATUS_VOLUME_ICON_SIZE * STATUS_VOLUME_ICON_SIZE * sizeof(u32)) {
        u8 *alpha = classic_native_volume_alpha[resource - STATUS_SPEAKER];
        for (int i = 0; i < STATUS_VOLUME_ICON_SIZE * STATUS_VOLUME_ICON_SIZE; ++i)
            alpha[i] = ((const u32 *)bitmap->pixels)[i] >> 24;
    }
    classic_style_status_bitmap(resource, bitmap);
    return bitmap;
}

static void classic_refresh_status_bar(void)
{
    void *bar = ((void *(*)(void))0x4797c0)();
    if (!bar)
        return;

    // The native loader and theme reload fill this array in resource table order.
    const int *const resources = (const int *)0x6b55e0;
    for (int i = 0; i < STATUS_BITMAP_COUNT; ++i)
        classic_style_status_bitmap(resources[i], field(bar, 0x94 + 4 * i));

    if (*(const int *)((const u8 *)bar + 0xd0) < 1000)
        classic_set_status_text_color(field(bar, 0x70));
    classic_set_status_text_color(field(bar, 0x74));
    classic_set_status_text_color(field(bar, 0x7c));
    ((Void1)0x47d0c0)(bar);
}
