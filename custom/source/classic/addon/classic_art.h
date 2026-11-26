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
static ClassicThumbnail classic_thumbnail;

static void classic_invalidate_art(void)
{
    classic_cached_bitmap = 0;
}

int classic_publish_art(int slot, void *bitmap)
{
    // HiBy can copy new pixels into the same bitmap before publishing it.
    classic_invalidate_art();
    return ((int (*)(int, void *))0x421120)(slot, bitmap);
}

static const ClassicThumbnail *classic_sample_art(const ClassicBitmap *bitmap)
{
    // HiBy's playback context leaves this field unset while its blitter reads 32-bit pixels.
    if (!bitmap || !bitmap->pixels ||
        (bitmap->bytes_per_pixel != 4 && bitmap->bytes_per_pixel != 0) ||
        bitmap->width <= 0 || bitmap->width > 1024 ||
        bitmap->height <= 0 || bitmap->height > 1024 ||
        bitmap->size_bytes < (u32)(bitmap->width * bitmap->height * 4)) {
        classic_invalidate_art();
        return 0;
    }

    if (classic_cached_bitmap == bitmap && classic_cached_pixels == bitmap->pixels &&
        classic_cached_width == bitmap->width && classic_cached_height == bitmap->height)
        return &classic_thumbnail;

    const int side = bitmap->width < bitmap->height ? bitmap->width : bitmap->height;
    const int left = (bitmap->width - side) / 2;
    const int top = (bitmap->height - side) / 2;
    const int size = side < CLASSIC_ART_SIZE ? side : CLASSIC_ART_SIZE;
    for (int y = 0; y < size; ++y) {
        const u32 *row = bitmap->pixels + (top + y * side / size) * bitmap->width + left;
        for (int x = 0; x < size; ++x)
            classic_thumbnail.pixels[y * size + x] = row[x * side / size] & 0xffffff;
    }

    classic_cached_bitmap = bitmap;
    classic_cached_pixels = bitmap->pixels;
    classic_cached_width = bitmap->width;
    classic_cached_height = bitmap->height;
    classic_thumbnail.size = size;
    return &classic_thumbnail;
}

static const ClassicThumbnail *classic_current_art(void *state)
{
    if (!state)
        return 0;

    const ClassicBitmap *bitmap = 0;
    void *cover = field(state, 0x2c);
    if (cover) {
        const int alternate = *(const int *)((const u8 *)cover + 0x7c);
        bitmap = field(cover, alternate ? 0x78 : 0x74);
    }

    const ClassicBitmap *wallpaper = field(state, 0xe0);
    const u8 *plane = state;
    const int context_ready = *(const int *)(plane + 0x80) && !*(const int *)(plane + 0x520);
    if ((!context_ready && (!bitmap || bitmap == wallpaper)) ||
        ((int (*)(int))0x424860)(0x20) != 1) {
        classic_invalidate_art();
        return 0;
    }

    // HiBy publishes the decoded cover before it updates the image widget.
    if (context_ready) {
        const ClassicBitmap *published = ((const ClassicBitmap *(*)(int))0x4215a0)(20);
        if (published)
            bitmap = published;
    }
    if (!bitmap || bitmap == wallpaper) {
        classic_invalidate_art();
        return 0;
    }

    return classic_sample_art(bitmap);
}

static const ClassicThumbnail *classic_home_art(void)
{
    // Home can keep the last decoded cover after the playback view is destroyed.
    return classic_thumbnail.size && ((int (*)(int))0x424860)(0x20) == 1 ? &classic_thumbnail : 0;
}
