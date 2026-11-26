enum {
    VOLUME_MAX = 100,
    VOLUME_ICON_SIZE = 16,
    VOLUME_DIALOG_OWNER = 0x20,
    VOLUME_DIALOG_GROUP = 0x28,
    VOLUME_DIALOG_ID = 0x34,
    VOLUME_DIALOG_CONTENT = 0x44,
    VOLUME_DIALOG_BAR = 0x0c,
    VOLUME_DIALOG_TEXT = 0x10,
    PLAYBACK_OWNER = 0x04,
    VIEW_BACKGROUND = 0x40,
    TOPBAR_SPEAKER = 0x98,
    TOPBAR_MUTE = 0x9c,
};

static int classic_volume_dialog_id = -1;

static int classic_volume_level(void)
{
    if (classic_volume_dialog_id < 0)
        return -1;
    if (!((int (*)(int))0x47e700)(classic_volume_dialog_id)) {
        classic_volume_dialog_id = -1;
        return -1;
    }

    const int level = ((int (*)(void))0x4232a0)();
    return level < 0 ? 0 : level > VOLUME_MAX ? VOLUME_MAX : level;
}

static void classic_volume_icon(Surface *surface, const ClassicBitmap *icon, int left, int top)
{
    if (!icon || !icon->pixels || icon->bytes_per_pixel != 4 ||
        icon->width != VOLUME_ICON_SIZE || icon->height != VOLUME_ICON_SIZE ||
        icon->size_bytes < VOLUME_ICON_SIZE * VOLUME_ICON_SIZE * sizeof(u32))
        return;

    for (int y = 0; y < VOLUME_ICON_SIZE && top + y < surface->height; ++y) {
        u32 *destination = surface->pixels + (top + y) * surface->width;
        const u32 *source = icon->pixels + y * VOLUME_ICON_SIZE;
        for (int x = 0; x < VOLUME_ICON_SIZE && left + x < surface->width; ++x) {
            const unsigned opacity = ((source[x] >> 24) + 4) >> 3;
            if (opacity)
                destination[left + x] = classic_mix(destination[left + x], 0, opacity);
        }
    }
}

static void classic_volume_controls(Surface *surface, const char *quality_text, int level)
{
    char label[8] = "Vol ";
    append_num(label, 4, level);
    const int label_x = CLASSIC_CONTENT_RIGHT - classic_text_width(label);
    classic_text(surface, CLASSIC_MARGIN, CLASSIC_QUALITY_Y, label_x - 10,
                 quality_text, CLASSIC_SECONDARY);
    classic_text(surface, label_x, CLASSIC_QUALITY_Y, CLASSIC_CONTENT_RIGHT, label, CLASSIC_SECONDARY);
    classic_progress(surface, classic_progress_width(level, VOLUME_MAX, CLASSIC_PROGRESS_WIDTH));

    void *topbar = ((void *(*)(void))0x4797c0)();
    if (!topbar)
        return;

    const ClassicBitmap *mute = field(topbar, TOPBAR_MUTE);
    const ClassicBitmap *speaker = field(topbar, TOPBAR_SPEAKER);
    const int left = CLASSIC_MARGIN;
    const int right = CLASSIC_CONTENT_RIGHT - VOLUME_ICON_SIZE;
    const int top = CLASSIC_TIMES_Y;
    // The mute bitmap supplies the solid speaker body. The speaker bitmap adds the waves.
    classic_volume_icon(surface, mute, left, top);
    classic_volume_icon(surface, speaker, right, top);
    classic_volume_icon(surface, mute, right, top);
}

int classic_volume_refresh(void *dialog)
{
    if (*(const int *)((const u8 *)dialog + VOLUME_DIALOG_ID) == classic_volume_dialog_id) {
        ((Void1)0x47d0c0)(field(dialog, VOLUME_DIALOG_GROUP));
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

    // Classic renders the footer. The native dialog keeps input, dismissal and timeout.
    classic_volume_dialog_id = *(const int *)((const u8 *)dialog + VOLUME_DIALOG_ID);
    *(void **)((u8 *)group + VIEW_BACKGROUND) = 0;
    vis(field(content, VOLUME_DIALOG_BAR), 0);
    vis(field(content, VOLUME_DIALOG_TEXT), 0);
    ((Void1)0x47d0c0)(group);
    return dialog;
}
