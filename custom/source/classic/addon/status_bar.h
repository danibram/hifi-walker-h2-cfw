enum {
    STATUS_BACKGROUND = 1,
    STATUS_CAPACITY = 9,
    STATUS_BATTERY = 10,
    STATUS_BATTERY_LOW = 11,
    STATUS_BLUETOOTH_IDLE = 21,
    STATUS_HIBYLINK_IDLE = 24,
    STATUS_BITMAP_COUNT = 12,
};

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
    ClassicBitmap *bitmap = ((ClassicBitmap *(*)(int))0x421d00)(resource);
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
