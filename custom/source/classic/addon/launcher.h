/* Stock V2.3 launcher fields and LiteGUI methods. */
enum {
    LAUNCHER_GROUP = 0xf8,
    LAUNCHER_FOCUS_VIEW = 0x120,
    LAUNCHER_ICON_VIEW = 0x124,
    LAUNCHER_CAPTION_VIEW = 0x128,
    LAUNCHER_CAPTIONS = 0x130,
    LAUNCHER_CAPTION_STRIDE = 256,
    LAUNCHER_SELECTED = 0x560,
    LAUNCHER_ROWS = 0x564,
    LAUNCHER_ROW_COUNT = 4,
    LAUNCHER_LIST_TOP = 25,
    LAUNCHER_ROW_HEIGHT = 34,
    LAUNCHER_LIST_WIDTH = 208,
    LAUNCHER_MARKER_WIDTH = 3,
    LAUNCHER_TEXT_RIGHT = LAUNCHER_LIST_WIDTH - 20,
    LAUNCHER_TEXT_X = 14,
    LAUNCHER_TEXT_WIDTH = LAUNCHER_TEXT_RIGHT - LAUNCHER_TEXT_X,
    LAUNCHER_ART_X = 214,
    LAUNCHER_ART_Y = 76,
    LAUNCHER_TEXT_SIZE = 0x64,
    LAUNCHER_TEXT = 0x9c,
    LIST_TEXT_SIZE = 30,
    LIST_FOCUS_TEXT_SIZE = 31,
};

static void **launcher_rows(void *activity)
{
    return (void **)((u8 *)activity + LAUNCHER_ROWS);
}

static void launcher_clear_rows(void *group, void **rows)
{
    for (int row = 0; row < LAUNCHER_ROW_COUNT; ++row) {
        if (rows[row]) {
            if (group)
                ((int (*)(void *, void *))0x47db40)(group, rows[row]);
            ((Void1)0x45ee00)(rows[row]);
            rows[row] = 0;
        }
    }
}

static unsigned launcher_selected;
static const ClassicThumbnail *launcher_art;

static void classic_launcher_draw(void *view, Surface *surface)
{
    (void)view;
    if (!surface || !surface->pixels || surface->busy ||
        surface->width <= 0 || surface->width > 320 ||
        surface->height <= 0 || surface->height > 240)
        return;

    const int pane_height = 240 - LAUNCHER_LIST_TOP;
    rect(surface, 0, LAUNCHER_LIST_TOP, LAUNCHER_LIST_WIDTH, pane_height, CLASSIC_MENU_BG);
    rect(surface, LAUNCHER_LIST_WIDTH, LAUNCHER_LIST_TOP, 320 - LAUNCHER_LIST_WIDTH, pane_height,
         classic_mix(CLASSIC_MENU_BG, CLASSIC_MENU_TEXT, 4));
    rect(surface, LAUNCHER_LIST_WIDTH, LAUNCHER_LIST_TOP, 1, pane_height, CLASSIC_MENU_LINE);

    rect(surface, LAUNCHER_ART_X + 2, LAUNCHER_ART_Y + 3, CLASSIC_ART_SIZE,
         CLASSIC_ART_SIZE, classic_mix(CLASSIC_MENU_LINE, CLASSIC_MENU_TEXT, 12));
    classic_art(surface, launcher_art, LAUNCHER_ART_X, LAUNCHER_ART_Y, CLASSIC_ART_SIZE);

    for (unsigned row = 0; row < LAUNCHER_ROW_COUNT; ++row) {
        const int y = LAUNCHER_LIST_TOP + row * LAUNCHER_ROW_HEIGHT;
        const int selected = row == launcher_selected;
        const u32 text = selected ? CLASSIC_MENU_SELECTED_TEXT : CLASSIC_MENU_TEXT;
        if (selected) {
            for (int line = 0; line < LAUNCHER_ROW_HEIGHT; ++line)
                rect(surface, 0, y + line, LAUNCHER_LIST_WIDTH, 1,
                     classic_selection_color(line, LAUNCHER_ROW_HEIGHT));
            rect(surface, 0, y, LAUNCHER_MARKER_WIDTH, LAUNCHER_ROW_HEIGHT, CLASSIC_MENU_MARKER);
        } else {
            rect(surface, 0, y + LAUNCHER_ROW_HEIGHT - 1, LAUNCHER_LIST_WIDTH,
                 1, CLASSIC_MENU_LINE);
            continue;
        }
        for (int step = 0; step < 6; ++step) {
            rect(surface, LAUNCHER_LIST_WIDTH - 16 + step, y + 12 + step, 2, 1, text);
            rect(surface, LAUNCHER_LIST_WIDTH - 16 + step, y + 22 - step, 2, 1, text);
        }
    }
}

static int launcher_font_size(int config_id)
{
    int size = ((int (*)(int))0x420c80)(config_id);
    return size > 0 && size < LAUNCHER_ROW_HEIGHT ? size : 16;
}

void classic_launcher_refresh(void *activity)
{
    void **rows = launcher_rows(activity);
    if (!rows[0]) {
        ((Void1)0x444d80)(activity);
        return;
    }

    unsigned selected = *(u32 *)((u8 *)activity + LAUNCHER_SELECTED);
    if (selected >= LAUNCHER_ROW_COUNT)
        return;

    launcher_selected = selected;
    const int normal_size = launcher_font_size(LIST_TEXT_SIZE);
    const int selected_size = launcher_font_size(LIST_FOCUS_TEXT_SIZE);
    for (unsigned row = 0; row < LAUNCHER_ROW_COUNT; ++row) {
        void *label = rows[row];
        const int focused = row == selected;
        const int size = focused ? selected_size : normal_size;
        ((void (*)(void *, u32))0x485fa0)(
            label, focused ? CLASSIC_MENU_SELECTED_TEXT : CLASSIC_MENU_TEXT);
        if (*(const int *)((const u8 *)label + LAUNCHER_TEXT_SIZE) != size ||
            !field(label, LAUNCHER_TEXT)) {
            ((void (*)(void *, int, int))0x485f80)(label, size, size);
            // HiBy stores a pair of 128-byte captions for each destination.
            ((void (*)(void *, const void *))0x4868a0)(
                label, (u8 *)activity + LAUNCHER_CAPTIONS + row * LAUNCHER_CAPTION_STRIDE);
        }
    }

    /* Repaint the previous highlight's row as well as the new one. */
    ((Void1)0x47d0c0)(field(activity, LAUNCHER_GROUP));
}

void classic_launcher_setup(void *group, void *activity)
{
    ((void (*)(void *, void *))0x47d0e0)(group, activity);

    void *focus = field(activity, LAUNCHER_FOCUS_VIEW);
    if (!focus)
        return;

    void **rows = launcher_rows(activity);
    for (int row = 0; row < LAUNCHER_ROW_COUNT; ++row)
        rows[row] = 0;
    for (int row = 0; row < LAUNCHER_ROW_COUNT; ++row) {
        void *label = ((void *(*)(int, const char *))0x45ed20)(5, "lg_textview");
        if (!label) {
            launcher_clear_rows(0, rows);
            return;
        }
        rows[row] = label;
        // Use the focused list style: left-align and keep vertical centering.
        ((void (*)(void *, int))0x4865c0)(label, 0x02 | 0x04 | 0x80);
        range(label, LAUNCHER_TEXT_X, LAUNCHER_LIST_TOP + row * LAUNCHER_ROW_HEIGHT,
              LAUNCHER_TEXT_WIDTH, LAUNCHER_ROW_HEIGHT - 1);
    }

    launcher_art = classic_home_art();
    static const u16 title[] = u"H2 Classic";
    ((void (*)(int, const u16 *))0x45c920)(2, title);
    vis(field(activity, LAUNCHER_ICON_VIEW), 0);
    vis(field(activity, LAUNCHER_CAPTION_VIEW), 0);
    range(focus, 0, LAUNCHER_LIST_TOP, 320, 240 - LAUNCHER_LIST_TOP);
    playback_draw_callback(focus, classic_launcher_draw);
    vis(focus, 1);
    for (int row = 0; row < LAUNCHER_ROW_COUNT; ++row)
        ((int (*)(void *, void *))0x47da20)(group, rows[row]);
    classic_launcher_refresh(activity);
}

int classic_launcher_destroy(void *activity)
{
    launcher_clear_rows(field(activity, LAUNCHER_GROUP), launcher_rows(activity));
    launcher_art = 0;
    return ((int (*)(void *))0x444c60)(activity);
}
