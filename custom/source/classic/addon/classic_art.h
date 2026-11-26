typedef struct {
    const u32 *pixels;
    u32 size_bytes;
    int bytes_per_pixel;
    int width;
    int height;
} ClassicBitmap;

static const ClassicBitmap *classic_cached_bitmap;
static const u32 *classic_cached_pixels;
static int classic_cached_width;
static int classic_cached_height;
static u32 classic_thumbnail[CLASSIC_ART_SIZE * CLASSIC_ART_SIZE];
static int classic_has_thumbnail;

static void classic_invalidate_art(void)
{
    classic_cached_bitmap = 0;
}

static const u32 *classic_sample_art(const ClassicBitmap *bitmap)
{
    if (!bitmap || !bitmap->pixels || bitmap->bytes_per_pixel != 4 ||
        bitmap->width <= 0 || bitmap->width > 1024 ||
        bitmap->height <= 0 || bitmap->height > 1024 ||
        bitmap->size_bytes < (u32)(bitmap->width * bitmap->height * 4)) {
        classic_invalidate_art();
        return 0;
    }

    if (classic_cached_bitmap == bitmap && classic_cached_pixels == bitmap->pixels &&
        classic_cached_width == bitmap->width && classic_cached_height == bitmap->height)
        return classic_thumbnail;

    const int side = bitmap->width < bitmap->height ? bitmap->width : bitmap->height;
    const int left = (bitmap->width - side) / 2;
    const int top = (bitmap->height - side) / 2;
    for (int y = 0; y < CLASSIC_ART_SIZE; ++y) {
        const u32 *row = bitmap->pixels + (top + y * side / CLASSIC_ART_SIZE) * bitmap->width + left;
        for (int x = 0; x < CLASSIC_ART_SIZE; ++x)
            classic_thumbnail[y * CLASSIC_ART_SIZE + x] = row[x * side / CLASSIC_ART_SIZE] & 0xffffff;
    }

    classic_cached_bitmap = bitmap;
    classic_cached_pixels = bitmap->pixels;
    classic_cached_width = bitmap->width;
    classic_cached_height = bitmap->height;
    classic_has_thumbnail = 1;
    return classic_thumbnail;
}

static const u32 *classic_current_art(void *state)
{
    if (!state)
        return 0;

    void *cover = field(state, 0x2c);
    const ClassicBitmap *bitmap = cover ? field(cover, 0x74) : 0;
    if (!bitmap || bitmap == field(state, 0xe0) || ((int(*)(int))0x424860)(0x20) != 1) {
        classic_invalidate_art();
        return 0;
    }

    return classic_sample_art(bitmap);
}

static const u32 *classic_home_art(void)
{
    // Home can keep the last decoded cover after the playback view is destroyed.
    return classic_has_thumbnail && ((int (*)(int))0x424860)(0x20) == 1 ? classic_thumbnail : 0;
}
