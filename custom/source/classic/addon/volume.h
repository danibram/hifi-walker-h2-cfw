enum {
    VOLUME_MAX = 100,
    VOLUME_SPEAKER_SIZE = 11,
    VOLUME_PANEL_PADDING = 6,
    VOLUME_DIALOG_GROUP = 0x28,
    VOLUME_DIALOG_CONTENT = 0x44,
    VOLUME_DIALOG_BAR = 0x0c,
    VOLUME_DIALOG_TEXT = 0x10,
    VOLUME_DIALOG_OWNER = 0x20,
    PLAYBACK_OWNER = 0x04,
    VIEW_DRAW_CALLBACK = 0x50,
};

static void classic_volume_speaker(Surface *surface, int x, int y, int filled)
{
    static const u16 speaker[VOLUME_SPEAKER_SIZE] = {
        0x400, 0x600, 0x700, 0x7ff, 0x7ff, 0x7ff,
        0x7ff, 0x7ff, 0x700, 0x600, 0x400,
    };
    for (int row = 0; row < VOLUME_SPEAKER_SIZE; ++row) {
        unsigned ink = speaker[row];
        if (!filled && row > 0 && row + 1 < VOLUME_SPEAKER_SIZE) {
            const unsigned interior = (ink << 1) & (ink >> 1) &
                                      speaker[row - 1] & speaker[row + 1];
            ink &= ~interior;
        }
        for (int col = 0; col < VOLUME_SPEAKER_SIZE; ++col) {
            if (ink & (1u << col))
                pixel(surface, x + col, y + row, 0);
        }
    }
}

static void classic_volume_panel(Surface *surface, const char *quality_text, int level)
{
    const int progress_right = CLASSIC_PROGRESS_X + CLASSIC_PROGRESS_WIDTH;
    const int progress_bottom = CLASSIC_PROGRESS_Y + CLASSIC_PROGRESS_HEIGHT;
    const int rows_top = CLASSIC_QUALITY_Y < CLASSIC_TIMES_Y ? CLASSIC_QUALITY_Y : CLASSIC_TIMES_Y;
    const int rows_bottom = (CLASSIC_QUALITY_Y > CLASSIC_TIMES_Y ? CLASSIC_QUALITY_Y : CLASSIC_TIMES_Y)
                          + UI_GLYPH_SIZE;
    const int left = (CLASSIC_MARGIN < CLASSIC_PROGRESS_X ? CLASSIC_MARGIN : CLASSIC_PROGRESS_X)
                   - VOLUME_PANEL_PADDING;
    const int top = (rows_top < CLASSIC_PROGRESS_Y ? rows_top : CLASSIC_PROGRESS_Y)
                  - VOLUME_PANEL_PADDING;
    const int right = (CLASSIC_CONTENT_RIGHT > progress_right ? CLASSIC_CONTENT_RIGHT : progress_right)
                    + VOLUME_PANEL_PADDING;
    const int bottom = (rows_bottom > progress_bottom ? rows_bottom : progress_bottom)
                     + VOLUME_PANEL_PADDING;
    const int panel_top = top > CLASSIC_PANEL_TOP ? top : CLASSIC_PANEL_TOP;
    rect(surface, left, panel_top, right - left, bottom - panel_top, 0xffffff);
    rect(surface, left, panel_top, right - left, 1, CLASSIC_DIVIDER);

    if (level < 0)
        level = 0;
    else if (level > VOLUME_MAX)
        level = VOLUME_MAX;
    char label[8] = "Vol ";
    append_num(label, 4, level);
    const int label_x = CLASSIC_CONTENT_RIGHT - classic_text_width(label);
    classic_text(surface, CLASSIC_MARGIN, CLASSIC_QUALITY_Y, label_x - 10,
                 quality_text, CLASSIC_SECONDARY);
    classic_text(surface, label_x, CLASSIC_QUALITY_Y, CLASSIC_CONTENT_RIGHT, label, 0);

    classic_progress(surface, classic_progress_width(level, VOLUME_MAX, CLASSIC_PROGRESS_WIDTH));
    const int icon_y = CLASSIC_TIMES_Y + (UI_GLYPH_SIZE - VOLUME_SPEAKER_SIZE) / 2;
    classic_volume_speaker(surface, CLASSIC_MARGIN, icon_y, 0);
    classic_volume_speaker(surface, CLASSIC_CONTENT_RIGHT - VOLUME_SPEAKER_SIZE, icon_y, 1);
}

static void classic_volume_draw(void *view, Surface *surface)
{
    (void)view;
    if (!surface || !surface->pixels || surface->busy ||
        surface->width <= 0 || surface->width > CLASSIC_PANEL_RIGHT ||
        surface->height <= 0 || surface->height > CLASSIC_PANEL_BOTTOM)
        return;

    // The native button and wheel listeners both update this system value.
    const int level = ((int (*)(void))0x4232a0)();
    classic_volume_panel(surface, quality, level);
}

int classic_volume_refresh(void *dialog)
{
    void *group = field(dialog, VOLUME_DIALOG_GROUP);
    if (group && *(void (**)(void *, Surface *))((u8 *)group + VIEW_DRAW_CALLBACK) == classic_volume_draw) {
        ((Void1)0x47d0c0)(group);
        return 0;
    }
    return ((int (*)(void *))0x4b4c80)(dialog);
}

void *classic_volume_open(void *owner)
{
    void *dialog = ((void *(*)(void *))0x4b58e0)(owner);
    if (!dialog || !active || playback_view != VIEW_CLASSIC ||
        field(active, PLAYBACK_OWNER) != owner || field(dialog, VOLUME_DIALOG_OWNER) != owner)
        return dialog;

    void *group = field(dialog, VOLUME_DIALOG_GROUP);
    void *content = field(dialog, VOLUME_DIALOG_CONTENT);
    if (!group || !content)
        return dialog;

    // Replace the group background and hide the stock widgets. Keep the native
    // listeners, dismiss action and timeout on the same group.
    vis(field(content, VOLUME_DIALOG_BAR), 0);
    vis(field(content, VOLUME_DIALOG_TEXT), 0);
    playback_draw_callback(group, classic_volume_draw);
    ((Void1)0x47d0c0)(group);
    return dialog;
}
