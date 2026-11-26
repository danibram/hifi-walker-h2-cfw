/* An empty selection uses Classic. A dash represents the native HiBy face. */
enum { UI_FONT_NAME_SIZE = 128 };
static const u16 ui_font_dir[] = u"/mnt/sd_0/fonts/";
static const u16 ui_font_classic[] = u"Helvetica.ttc";
static const u16 ui_font_setting[] = u"/data/classic-ui-font.cfg";
static const u16 ui_font_temp[] = u"/data/classic-ui-font.tmp";
static const u16 ui_font_label[] = u"UI font";
static u16 ui_font_name[UI_FONT_NAME_SIZE];
static u16 ui_font_cursor[UI_FONT_NAME_SIZE];
static void *ui_font_native;
static int ui_font_loaded, ui_font_error;

static int ui_font_filename(const u16 *name)
{
    if (!name[0] || name[0] == '.')
        return 0;
    const u16 *ext = 0;
    for (int i = 0; i < UI_FONT_NAME_SIZE; ++i) {
        const u16 c = name[i];
        if (!c)
            return ext && (ext_is(ext, "ttf") || ext_is(ext, "otf") || ext_is(ext, "ttc"));
        if (c < 32 || c == '/' || c == '\\' || c == ':' || (c >= 0xd800 && c <= 0xdfff))
            return 0;
        if (c == '.')
            ext = name + i + 1;
    }
    return 0;
}

static void load_ui_font(void)
{
    if (ui_font_loaded)
        return;
    ui_font_loaded = 1;
    void *file = file_open(ui_font_setting);
    if (!file)
        return;
    u16 name[UI_FONT_NAME_SIZE + 1] = {0};
    const int bytes = ((int (*)(void *, int, int, void *))0x4910a0)(
        name, 1, sizeof(name), file);
    file_close(file);
    if (bytes < 2 || bytes > (int)sizeof(ui_font_name) || bytes % 2 || name[bytes / 2 - 1])
        return;
    if (name[0] && !wide_equal(name, u"-") && !ui_font_filename(name))
        return;
    wide_copy(ui_font_name, name, UI_FONT_NAME_SIZE);
    wide_copy(ui_font_cursor, name, UI_FONT_NAME_SIZE);
}

static int save_ui_font(const u16 *name)
{
    void *file = ((void *(*)(const u16 *, const char *))0x491000)(ui_font_temp, "wb");
    if (!file)
        return 0;
    int length = 0;
    while (name[length])
        ++length;
    const int bytes = 2 * (length + 1);
    const int written = ((int (*)(const void *, int, int, void *))0x4910e0)(name, 1, bytes, file);
    const int closed = ((int (*)(void *))0x491080)(file);
    return written == bytes && !closed &&
           ((int (*)(const u16 *, const u16 *))0x491300)(ui_font_temp, ui_font_setting) == 0;
}

typedef struct {
    void *library;
    void *face;
} UiFont;

static int ui_font_open_file(UiFont *font, const u16 *name)
{
    enum { PREFIX = sizeof(ui_font_dir) / sizeof(*ui_font_dir) - 1 };
    u16 path[PREFIX + UI_FONT_NAME_SIZE];
    char utf8[3 * (PREFIX + UI_FONT_NAME_SIZE)];
    wide_copy(path, ui_font_dir, PREFIX + 1);
    wide_copy(path + PREFIX, name, UI_FONT_NAME_SIZE);
    ((int (*)(const u16 *, char *))0x47a840)(path, utf8); // UnicodeToUtf8
    int (*new_face)(void *, const char *, int, void **) = (void *)0x63a080;
    if (new_face(font->library, utf8, 0, &font->face))
        return 0;
    // A collection can contain several weights. Prefer bold upright.
    const int *info = font->face;
    const int count = info[0] < 32 ? info[0] : 32;
    if ((info[3] & 3) != 2) {
        for (int index = 1; index < count; ++index) {
            void *candidate = 0;
            if (new_face(font->library, utf8, index, &candidate))
                continue;
            if ((((const int *)candidate)[3] & 3) == 2) {
                ((int (*)(void *))0x639920)(font->face);
                font->face = candidate;
                break;
            }
            ((int (*)(void *))0x639920)(candidate);
        }
    }
    return 1;
}

static int ui_font_unicode(void *face)
{
    return ((int (*)(void *, u32))0x632ce0)(face, 0x756e6963) == 0;
}

static int ui_font_order(const u16 *a, const u16 *b)
{
    while (*a && lower16(*a) == lower16(*b)) {
        ++a;
        ++b;
    }
    return lower16(*a) - lower16(*b);
}

static void next_ui_font_name(u16 *next)
{
    next[0] = 0;
    if (!ui_font_cursor[0]) {
        wide_copy(next, u"-", UI_FONT_NAME_SIZE);
        return;
    }
    const int first = wide_equal(ui_font_cursor, u"-");
    u32 find[144] = {0};
    if (((int (*)(const u16 *, void *))0x4914c0)(ui_font_dir, find) == 0) {
        do {
            const u16 *name = (const u16 *)((const u8 *)find + 0x1a);
            if (!(find[4] & 16) && ui_font_filename(name) &&
                ui_font_order(name, ui_font_classic) != 0 &&
                (first || ui_font_order(ui_font_cursor, name) < 0) &&
                (!next[0] || ui_font_order(name, next) < 0))
                wide_copy(next, name, UI_FONT_NAME_SIZE);
        } while (((int (*)(void *))0x491400)(find) >= 0);
        ((int (*)(void *))0x4915e0)(find);
    }
}

static const u16 *ui_font_value(void)
{
    if (!ui_font_name[0])
        return u"Classic";
    return wide_equal(ui_font_name, u"-") ? u"HiBy (stock)" : ui_font_name;
}

enum { UI_GLYPH_SIZE = 16, UI_GLYPH_FIRST = 32, UI_GLYPH_LAST = 126 };

typedef struct {
    u8 advance, width;
    u8 alpha[UI_GLYPH_SIZE][UI_GLYPH_SIZE];
} UiGlyph;

static UiGlyph ui_glyphs[UI_GLYPH_LAST - UI_GLYPH_FIRST + 1];

static void cache_ui_glyphs(void *face)
{
    memset(ui_glyphs, 0, sizeof(ui_glyphs));
    if (!face)
        return;
    void *original = field(face, 0x58); // FT_FaceRec.size
    void *size = 0;
    if (!original || ((int (*)(void *, void **))0x637c40)(face, &size))
        return;
    int (*activate)(void *) = (void *)0x633960;
    if (!activate(size) && !((int (*)(void *, unsigned, unsigned))0x632a00)(face, 0, 14)) {
        const int *metrics = size;
        const int baseline = (UI_GLYPH_SIZE + metrics[0x18 / 4] / 64 + metrics[0x1c / 4] / 64) / 2;
        for (unsigned character = UI_GLYPH_FIRST; character <= UI_GLYPH_LAST; ++character) {
            const unsigned index = ((unsigned (*)(void *, unsigned))0x632e00)(face, character);
            if (!index || ((int (*)(void *, unsigned, int))0x634d80)(face, index, 4))
                continue;
            const int *slot = field(face, 0x54); // FT_FaceRec.glyph
            const int rows = slot[0x4c / 4], width = slot[0x50 / 4], pitch = slot[0x54 / 4];
            // The MIPS32 FT_Bitmap ends with a palette pointer at 0x60.
            const int left = slot[0x64 / 4], top = slot[0x68 / 4], advance = slot[0x40 / 4] / 64;
            const u8 *pixels = field((void *)slot, 0x58);
            const int gray = ((const u8 *)slot)[0x5e] == 2;
            if (advance <= 0 || advance > UI_GLYPH_SIZE || width < 0 || width > UI_GLYPH_SIZE ||
                rows < 0 || rows > UI_GLYPH_SIZE || left < -16 || left > 16 || top < -32 || top > 32 ||
                (width && rows && (!pixels || !gray || pitch < width || pitch > 512)))
                continue;
            UiGlyph *glyph = &ui_glyphs[character - UI_GLYPH_FIRST];
            glyph->advance = advance;
            for (int row = 0; row < rows && width; ++row) {
                const int y = baseline - top + row;
                if (y < 0 || y >= UI_GLYPH_SIZE)
                    continue;
                for (int col = 0; col < width; ++col) {
                    const int x = left + col;
                    if (x >= 0 && x < UI_GLYPH_SIZE)
                        glyph->alpha[y][x] = pixels[row * pitch + col];
                }
            }
            if (width && left + width > 0)
                glyph->width = left + width < UI_GLYPH_SIZE ? left + width : UI_GLYPH_SIZE;
        }
    }
    activate(original);
    ((int (*)(void *))0x6320e0)(size); // FT_Done_Size
}

/* The font table, options and glyph cache belong to the stock V2.3 lg_font_ft2 object. */
enum {
    NATIVE_FONT_OPTIONS = 0x60,
    NATIVE_FT_CONTEXT = 0x84,
    NATIVE_FONT_RECORDS = 0xac,
    NATIVE_FONT_COUNT = 0xf54,
    NATIVE_FONT_CURRENT = 0xf58,
    NATIVE_GLYPH_CACHE = 0xf5c,
    NATIVE_FONT_CAPACITY = 14,
    CUSTOM_FONT_CACHE_ID = NATIVE_FONT_CAPACITY,
};

typedef struct {
    void *face;
    int charmap;
    char name[256];
    int cache_id;
} NativeFontRecord;

_Static_assert(sizeof(NativeFontRecord) == 268, "V2.3 font record size");

typedef enum { UI_FONT_INVALID, UI_FONT_APPLIED, UI_FONT_SAVE_FAILED } UiFontResult;

static UiFontResult apply_ui_font(void *native, const u16 *name, int persist)
{
    if (!native)
        return UI_FONT_INVALID;

    ((Void1)0x471d80)(native); // Lock the same font object used for measuring and painting.
    int *count_field = (int *)((u8 *)native + NATIVE_FONT_COUNT);
    int count = *count_field;
    NativeFontRecord *records = (NativeFontRecord *)((u8 *)native + NATIVE_FONT_RECORDS);
    UiFont candidate = { field(native, NATIVE_FT_CONTEXT), 0 };
    UiFontResult result = UI_FONT_INVALID;
    int custom = -1;

    if (count < 1 || count > NATIVE_FONT_CAPACITY)
        goto done;
    for (int i = 0; i < count; ++i)
        if (records[i].cache_id == CUSTOM_FONT_CACHE_ID)
            custom = i;

    void (*copy_bytes)(void *, const void *, unsigned) = (void *)0x746770;
    NativeFontRecord new_record;
    if (!wide_equal(name, u"-")) {
        if ((custom < 0 && count == NATIVE_FONT_CAPACITY) || !candidate.library ||
            !ui_font_open_file(&candidate, name[0] ? name : ui_font_classic) ||
            !ui_font_unicode(candidate.face))
            goto done;
        static const char tag[] = "h2-ui-font";
        memset(&new_record, 0, sizeof(new_record));
        copy_bytes(new_record.name, tag, sizeof(tag));
        new_record.cache_id = CUSTOM_FONT_CACHE_ID;
        new_record.face = candidate.face;
        new_record.charmap = ((int (*)(void *))0x632d80)(field(candidate.face, 0x5c));
        if (new_record.charmap < 0 || ((int (*)(void *, void *, NativeFontRecord *))0x470160)(
                (u8 *)native + NATIVE_FT_CONTEXT, (u8 *)native + NATIVE_FONT_OPTIONS, &new_record))
            goto done;
    }

    if (persist && !save_ui_font(name)) {
        result = UI_FONT_SAVE_FAILED;
        goto done;
    }

    // Keep the original stock order and give the custom face first choice for each glyph.
    void *replaced = custom < 0 ? 0 : records[custom].face;
    if (custom >= 0) {
        --count;
        for (int i = custom; i < count; ++i)
            copy_bytes(&records[i], &records[i + 1], sizeof(*records));
        memset(&records[count], 0, sizeof(*records));
    }
    if (candidate.face) {
        for (int i = count; i > 0; --i)
            copy_bytes(&records[i], &records[i - 1], sizeof(*records));
        copy_bytes(&records[0], &new_record, sizeof(*records));
        ++count;
        candidate.face = 0;
    }
    *count_field = count;
    *(int *)((u8 *)native + NATIVE_FONT_CURRENT) = 0;

    // The native cache uses a face ID. Reset its used count, preserving the bitmap buffers.
    int *cached_count = field(native, NATIVE_GLYPH_CACHE);
    if (cached_count)
        *cached_count = 0;
    cache_ui_glyphs(count ? records[0].face : 0);
    if (replaced)
        ((int (*)(void *))0x639920)(replaced);
    result = UI_FONT_APPLIED;

done:
    if (candidate.face)
        ((int (*)(void *))0x639920)(candidate.face);
    ((Void1)0x471d40)(native);
    return result;
}

void classic_ui_font_init(void *native, int language)
{
    ((void (*)(void *, int))0x498320)(native, language); // lg_set_default_font
    ui_font_native = native;
    load_ui_font();
    const UiFontResult result = apply_ui_font(native, ui_font_name, 0);
    ui_font_error = result != UI_FONT_APPLIED && ui_font_name[0] != 0;
    if (result != UI_FONT_APPLIED)
        apply_ui_font(native, u"-", 0);
}

static void refresh_font_view(void *view, void *unused)
{
    (void)unused;
    // lg_textview's destructor identifies views using its text and marquee fields.
    if (field(view, 0x1c) == (void *)0x486500) {
        const u16 *text = field(view, 0x9c);
        if (text)
            ((void (*)(void *, const u16 *))0x4868a0)(view, text);
    }
}

static int change_ui_font(void *activity)
{
    load_ui_font();
    u16 next[UI_FONT_NAME_SIZE];
    next_ui_font_name(next);
    const UiFontResult result = apply_ui_font(ui_font_native, next, 1);
    ui_font_error = result != UI_FONT_APPLIED;
    if (result != UI_FONT_SAVE_FAILED)
        wide_copy(ui_font_cursor, next, UI_FONT_NAME_SIZE);
    if (ui_font_error)
        return 0;

    wide_copy(ui_font_name, next, UI_FONT_NAME_SIZE);
    void *window = field(activity, 0x20);
    void *root = window ? field(window, 0x2c) : 0;
    if (root) {
        ((void (*)(void *, void *, void (*)(void *, void *)))0x47d800)(root, 0, refresh_font_view);
        ((Void1)0x47d0c0)(root);
    }
    return 1;
}
