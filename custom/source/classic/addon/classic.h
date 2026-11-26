enum {
    CLASSIC_PANEL_TOP = 25,
    CLASSIC_PANEL_RIGHT = 320,
    CLASSIC_PANEL_BOTTOM = 240,
    CLASSIC_MARGIN = 14,
    CLASSIC_CONTENT_RIGHT = CLASSIC_PANEL_RIGHT - CLASSIC_MARGIN,
    CLASSIC_ART_SIZE = 100,
    CLASSIC_ART_BACKDROP = 0x20484b,
    CLASSIC_INFO_X = 130,
    CLASSIC_TRANSPORT_SIZE = 13,
    CLASSIC_TITLE_HEIGHT = 24,
    CLASSIC_QUALITY_Y = 169,
};

typedef struct {
    int size;
    u32 pixels[CLASSIC_ART_SIZE * CLASSIC_ART_SIZE];
} ClassicThumbnail;

typedef struct {
    int elapsed_ms;
    int duration_ms;
    int transport_status;
    const char *track_label;
    const char *quality;
    const ClassicThumbnail *art;
} ClassicPlayback;

static u32 classic_mix(u32 color, u32 accent, unsigned weight)
{
    const unsigned base = 32 - weight;
    const u32 red_blue = ((color & 0xff00ff) * base + (accent & 0xff00ff) * weight) >> 5;
    const u32 green = ((color & 0xff00) * base + (accent & 0xff00) * weight) >> 5;
    return (red_blue & 0xff00ff) | (green & 0xff00);
}

static u32 classic_selection_color(int row, int height)
{
    if (row == height - 1)
        return classic_mix(CLASSIC_MENU_SELECTED, 0, 5);
    const unsigned sheen = (height - 2 - row) * 6 / (height - 2);
    return classic_mix(CLASSIC_MENU_SELECTED, 0xffffff, sheen + (row & 1));
}

static u32 classic_status_color(int row)
{
    if (row == 24)
        return CLASSIC_BAR_LINE;
    if (row == 0)
        return classic_mix(CLASSIC_BAR_BG, 0xffffff, 24);
    if (row < 11)
        return classic_mix(CLASSIC_BAR_BG, 0xffffff, 18 - row * 17 / 11);
    return classic_mix(CLASSIC_BAR_BG, 0, (row - 11) * 5 / 12);
}

static unsigned classic_glyph_index(unsigned character)
{
    return (character >= UI_GLYPH_FIRST && character <= UI_GLYPH_LAST ? character : '?') -
           UI_GLYPH_FIRST;
}

static int classic_text_width(const char *text)
{
    int width = 0;
    for (; *text; ++text) {
        const UiGlyph *glyph = &ui_glyphs[classic_glyph_index((u8)*text)];
        width += glyph->advance ? glyph->advance : 8;
    }
    return width;
}

static void classic_text(Surface *surface, int x, int y, int right, const char *text, u32 color)
{
    if (!text)
        return;

    for (; *text; ++text) {
        const unsigned index = classic_glyph_index((u8)*text);
        const UiGlyph *glyph = &ui_glyphs[index];
        const int advance = glyph->advance ? glyph->advance : 8;
        if (x + advance > right)
            break;
        if (glyph->advance) {
            for (int row = 0; row < UI_GLYPH_SIZE && y + row < surface->height; ++row) {
                if (y + row < 0)
                    continue;
                u32 *pixels = surface->pixels + (y + row) * surface->width;
                for (int col = 0; col < glyph->width && x + col < right &&
                                  x + col < surface->width; ++col) {
                    const unsigned weight = (glyph->alpha[row][col] + 4) >> 3;
                    if (weight && x + col >= 0)
                        pixels[x + col] = classic_mix(pixels[x + col], color, weight);
                }
            }
            x += advance;
            continue;
        }

        for (int row = 0; row < 16; ++row) {
            u8 bits = ascii_font[index][row];
            for (int column = 0; column < 8; ++column) {
                if (bits & (1u << column))
                    pixel(surface, x + column, y + row, color);
            }
        }
        x += advance;
    }
}

static void classic_art(Surface *surface, const ClassicThumbnail *art, int origin_x, int origin_y,
                        int size)
{
    const int width = surface->width - origin_x < size ? surface->width - origin_x : size;
    const int height = surface->height - origin_y < size ? surface->height - origin_y : size;
    if (width <= 0 || height <= 0)
        return;

    if (art) {
        for (int y = 0; y < height; ++y) {
            u32 *destination = surface->pixels + (origin_y + y) * surface->width + origin_x;
            if (art->size == size) {
                const u32 *source = art->pixels + y * size;
                for (int x = 0; x < width; ++x)
                    destination[x] = source[x];
            } else {
                const u32 *source = art->pixels + (y * art->size / size) * art->size;
                for (int x = 0; x < width; ++x)
                    destination[x] = source[x * art->size / size];
            }
        }
        return;
    }

    enum { DISC_RADIUS = 37, SPINDLE_RADIUS = 3 };
    const int center = CLASSIC_ART_SIZE / 2;
    for (int y = 0; y < height; ++y) {
        u32 *destination = surface->pixels + (origin_y + y) * surface->width + origin_x;
        const int dy = y - center;
        const int row_distance = dy * dy;
        for (int x = 0; x < width; ++x) {
            const int dx = x - center;
            const int radius_squared = dx * dx + row_distance;
            u32 color = 0x0f3035;
            if (radius_squared > DISC_RADIUS * DISC_RADIUS) {
                color = CLASSIC_ART_BACKDROP;
            } else if (radius_squared > SPINDLE_RADIUS * SPINDLE_RADIUS) {
                if (radius_squared <= 14 * 14) {
                    color = 0xd7b46a;
                } else if ((radius_squared >= 32 * 32 && radius_squared <= 33 * 33) ||
                           (radius_squared >= 26 * 26 && radius_squared <= 27 * 27)) {
                    color = 0x356265;
                }
            }

            destination[x] = color;
        }
    }
}

static void classic_transport_icon(Surface *surface, int x, int y, int size, int status, u32 alpha)
{
    if (status == 0) {
        const int middle = (size - 1) / 2;
        for (int row = 0; row < size; ++row) {
            const int distance = row <= middle ? row : size - 1 - row;
            const int width = 1 + (size - 1) * distance / middle;
            rect(surface, x, y + row, width, 1, alpha | CLASSIC_PROGRESS_FILL);
        }
        return;
    }

    const u32 color = alpha | CLASSIC_SECONDARY;
    if (status == 2) {
        rect(surface, x + 1, y + 1, size - 2, size - 2, color);
        return;
    }

    const int bar = size / 3;
    rect(surface, x + 1, y, bar, size, color);
    rect(surface, x + size - 1 - bar, y, bar, size, color);
}

static void classic_transport(Surface *surface, int status)
{
    const int x = CLASSIC_INFO_X;
    const int y = 68;
    const char *label = status == 0 ? "Playing" : status == 2 ? "Stopped" : "Paused";
    classic_transport_icon(surface, x, y, CLASSIC_TRANSPORT_SIZE, status, 0);
    classic_text(surface, x + 22, y - 1, CLASSIC_CONTENT_RIGHT, label, CLASSIC_TITLE_COLOR);
}

static int classic_clock(char out[10], int ms)
{
    if (ms < 0) {
        out[0] = '-';
        out[1] = '-';
        out[2] = ':';
        out[3] = '-';
        out[4] = '-';
        out[5] = '\0';
        return 5;
    }

    const int seconds = ms / 1000;
    const int hours = seconds / 3600;
    const int minutes = (seconds / 60) % 60;
    int length = 0;

    if (hours) {
        if (hours >= 100)
            out[length++] = (char)('0' + hours / 100);
        if (hours >= 10)
            out[length++] = (char)('0' + hours / 10 % 10);
        out[length++] = (char)('0' + hours % 10);
        out[length++] = ':';
    }
    out[length++] = (char)('0' + minutes / 10);
    out[length++] = (char)('0' + minutes % 10);
    out[length++] = ':';
    out[length++] = (char)('0' + seconds / 10 % 6);
    out[length++] = (char)('0' + seconds % 10);
    out[length] = '\0';
    return length;
}

static int classic_progress_width(int elapsed, int duration, int width)
{
    if (duration <= 0 || elapsed <= 0)
        return 0;
    if (elapsed >= duration)
        return width;

    // Search the pixel thresholds to avoid overflowing elapsed * width.
    const int whole = duration / width;
    const int remainder = duration % width;
    int left = 0;
    int right = width;
    while (left < right) {
        int middle = (left + right + 1) / 2;
        int minimum = middle * whole +
                      (middle * remainder + width - 1) /
                      width;
        if (elapsed >= minimum)
            left = middle;
        else
            right = middle - 1;
    }
    return left;
}

static void classic_progress(Surface *surface, int fill)
{
    const int x = CLASSIC_PROGRESS_X;
    const int y = CLASSIC_PROGRESS_Y;
    const int width = CLASSIC_PROGRESS_WIDTH;
    const int height = CLASSIC_PROGRESS_HEIGHT;
    const u32 track = CLASSIC_PROGRESS_TRACK;
    const u32 blue = CLASSIC_PROGRESS_FILL;
    rect(surface, x, y, width, height, track);
    if (height < 4) {
        rect(surface, x, y, fill, height, blue);
        return;
    }

    rect(surface, x, y, width, 1, classic_mix(track, 0, 9));
    rect(surface, x, y + 1, width, 1, classic_mix(track, 0xffffff, 12));
    rect(surface, x, y + height - 1, width, 1, classic_mix(track, 0, 7));

    rect(surface, x, y, fill, 1, classic_mix(blue, 0, 12));
    rect(surface, x, y + 1, fill, 1, classic_mix(blue, 0xffffff, 12));
    rect(surface, x, y + height - 1, fill, 1, classic_mix(blue, 0, 10));
    for (int row = 2; row < height - 1; ++row) {
        const u32 shade = row < height / 2 ? blue : classic_mix(blue, 0xffffff, 5);
        const u32 groove = classic_mix(shade, 0, 6);
        const u32 edge = classic_mix(shade, 0xffffff, 4);
        rect(surface, x, y + row, fill, 1, shade);
        // Recessed columns and narrow highlights repeat every eight pixels.
        for (int offset = 7; offset < fill; offset += 8) {
            rect(surface, x + offset, y + row, 1, 1, groove);
            if (offset + 1 < fill)
                rect(surface, x + offset + 1, y + row, 1, 1, edge);
        }
    }
}

static void classic_volume_controls(Surface *surface, const char *quality_text, int level);

static void classic_draw(Surface *surface, const ClassicPlayback *playback, int volume)
{
    if (!surface || !surface->pixels || surface->busy ||
        surface->width <= 0 || surface->width > CLASSIC_PANEL_RIGHT ||
        surface->height <= 0 || surface->height > CLASSIC_PANEL_BOTTOM)
        return;

    const int art_x = CLASSIC_ART_X;
    const int art_y = CLASSIC_ART_Y;
    const int art_right = art_x + CLASSIC_ART_SIZE;
    const int art_bottom = art_y + CLASSIC_ART_SIZE;
    const u32 background = CLASSIC_BACKGROUND;
    // The opaque artwork paints its own area on every surface.
    rect(surface, 0, CLASSIC_PANEL_TOP, CLASSIC_PANEL_RIGHT,
         art_y - CLASSIC_PANEL_TOP, background);
    rect(surface, 0, art_y, art_x, CLASSIC_ART_SIZE, background);
    rect(surface, art_right, art_y, CLASSIC_PANEL_RIGHT - art_right,
         CLASSIC_ART_SIZE, background);
    rect(surface, 0, art_bottom, CLASSIC_PANEL_RIGHT,
         CLASSIC_PANEL_BOTTOM - art_bottom, background);
    const int art_size = playback->art ? playback->art->size : CLASSIC_ART_SIZE;
    const int inset = (CLASSIC_ART_SIZE - art_size) / 2;
    if (!playback->art || art_size < CLASSIC_ART_SIZE)
        rect(surface, art_x + 2, art_y + 2, CLASSIC_ART_SIZE, CLASSIC_ART_SIZE, CLASSIC_DIVIDER);
    if (art_size < CLASSIC_ART_SIZE)
        rect(surface, art_x, art_y, CLASSIC_ART_SIZE, CLASSIC_ART_SIZE, CLASSIC_ART_BACKDROP);
    classic_art(surface, playback->art, art_x + inset, art_y + inset, art_size);

    classic_text(surface, CLASSIC_INFO_X, 42, CLASSIC_CONTENT_RIGHT,
                 playback->track_label, CLASSIC_SECONDARY);
    classic_transport(surface, playback->transport_status);
    rect(surface, CLASSIC_INFO_X, 89, CLASSIC_CONTENT_RIGHT - CLASSIC_INFO_X, 1, CLASSIC_DIVIDER);

    if (volume >= 0) {
        classic_volume_controls(surface, playback->quality, volume);
        return;
    }

    classic_text(surface, CLASSIC_MARGIN, CLASSIC_QUALITY_Y, CLASSIC_CONTENT_RIGHT,
                 playback->quality, CLASSIC_SECONDARY);

    const int fill = classic_progress_width(playback->elapsed_ms, playback->duration_ms, CLASSIC_PROGRESS_WIDTH);
    classic_progress(surface, fill);

    int elapsed = playback->elapsed_ms;
    if (elapsed < 0)
        elapsed = 0;
    if (playback->duration_ms > 0 && elapsed > playback->duration_ms)
        elapsed = playback->duration_ms;

    char time[11];
    classic_clock(time, elapsed);
    classic_text(surface, CLASSIC_MARGIN, CLASSIC_TIMES_Y, CLASSIC_CONTENT_RIGHT, time, CLASSIC_SECONDARY);
    if (playback->duration_ms > 0) {
        time[0] = '-';
        classic_clock(time + 1, playback->duration_ms - elapsed);
    } else {
        classic_clock(time, -1);
    }
    classic_text(surface, CLASSIC_CONTENT_RIGHT - classic_text_width(time),
                 CLASSIC_TIMES_Y, CLASSIC_CONTENT_RIGHT, time, CLASSIC_SECONDARY);
}
