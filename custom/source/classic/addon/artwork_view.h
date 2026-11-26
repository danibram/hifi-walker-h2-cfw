enum {
    ARTWORK_X = 100,
    ARTWORK_Y = 33,
    ARTWORK_SIZE = 120,
    ARTWORK_TITLE_Y = 160,
    ARTWORK_MARGIN = 14,
    ARTWORK_PROGRESS_WIDTH = 292,
    ARTWORK_BACKGROUND = 0x151e29,
    ARTWORK_PANEL = 0x253647,
    ARTWORK_TEXT = 0xffecc4,
    ARTWORK_DIM = 0xa4b7bf,
    ARTWORK_ACCENT = 0xf4b765,
};

static void artwork_cover(Surface *surface, const ClassicThumbnail *art)
{
    if (!art) {
        // Reserve the cover area while HiBy loads its bitmap.
        rect(surface, ARTWORK_X, ARTWORK_Y, ARTWORK_SIZE, ARTWORK_SIZE, ARTWORK_PANEL);
        for (int corner = 0; corner < 4; ++corner) {
            const int x = ARTWORK_X + (corner & 1 ? ARTWORK_SIZE - 12 : 4);
            const int y = ARTWORK_Y + (corner & 2 ? ARTWORK_SIZE - 8 : 4);
            rect(surface, x, y, 8, 4, ARTWORK_DIM);
        }
        return;
    }

    // Sample one color per 2×2 block to keep the original artwork recognizable.
    for (int y = 0; y < ARTWORK_SIZE; y += 2) {
        const u32 *row = art->pixels + (y * art->size / ARTWORK_SIZE) * art->size;
        for (int x = 0; x < ARTWORK_SIZE; x += 2)
            rect(surface, ARTWORK_X + x, ARTWORK_Y + y, 2, 2,
                 row[x * art->size / ARTWORK_SIZE]);
    }
}

static void artwork_draw(Surface *surface, const ClassicThumbnail *art)
{
    rect(surface, 0, 25, 320, 215, ARTWORK_BACKGROUND);
    rect(surface, ARTWORK_X - 2, ARTWORK_Y - 2, ARTWORK_SIZE + 4,
         ARTWORK_SIZE + 4, ARTWORK_DIM);
    artwork_cover(surface, art);

    classic_text(surface, ARTWORK_MARGIN, 182, 306, quality, ARTWORK_DIM);
    rect(surface, ARTWORK_MARGIN, 200, ARTWORK_PROGRESS_WIDTH, 6, ARTWORK_PANEL);
    rect(surface, ARTWORK_MARGIN, 200, classic_progress_width(elapsed, total, ARTWORK_PROGRESS_WIDTH), 6, ARTWORK_ACCENT);

    char time[10];
    classic_clock(time, elapsed);
    classic_text(surface, ARTWORK_MARGIN, 214, 306, time, ARTWORK_TEXT);
    classic_clock(time, total > 0 ? total : -1);
    classic_text(surface, 306 - classic_text_width(time), 214, 306, time, ARTWORK_TEXT);
}
