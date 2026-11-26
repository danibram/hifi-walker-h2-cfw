typedef struct {
    const char *key;
    u32 minimum;
    u32 maximum;
    int color;
} ClassicLayoutField;

#include "classic-layout.h"

static int parse_classic_layout(const char *text, const char *end, u32 *values)
{
    static const char version[] = "H2-CLASSIC-1";
    for (const char *p = version; *p; ++p)
        if (text == end || *text++ != *p)
            return 0;

    for (int i = 0; i < CLASSIC_LAYOUT_COUNT; ++i) {
        if (text < end && *text == '\r')
            ++text;
        if (text == end || *text++ != '\n')
            return 0;

        const ClassicLayoutField *field = &classic_layout_fields[i];
        for (const char *p = field->key; *p; ++p)
            if (text == end || *text++ != *p)
                return 0;
        if (text == end || *text++ != '=')
            return 0;
        if (field->color && (text == end || *text++ != '#'))
            return 0;

        const int base = field->color ? 16 : 10;
        u32 value = 0;
        int digits = 0;
        while (text < end && *text != '\r' && *text != '\n') {
            int digit = *text++;
            if (digit >= '0' && digit <= '9')
                digit -= '0';
            else if (field->color && (digit | 32) >= 'a' && (digit | 32) <= 'f')
                digit = (digit | 32) - 'a' + 10;
            else
                return 0;
            if (++digits > (field->color ? 6 : 3))
                return 0;
            value = value * base + digit;
        }
        if ((!field->color && !digits) || (field->color && digits != 6) ||
            value < field->minimum || value > field->maximum)
            return 0;
        values[i] = value;
    }

    if (text < end && *text == '\r')
        ++text;
    if (text < end && *text == '\n')
        ++text;
    return text == end &&
           values[SLOT_CLASSIC_TITLE_X] + values[SLOT_CLASSIC_TITLE_WIDTH] <= 320 &&
           values[SLOT_CLASSIC_PROGRESS_X] + values[SLOT_CLASSIC_PROGRESS_WIDTH] <= 320 &&
           values[SLOT_CLASSIC_PROGRESS_Y] + values[SLOT_CLASSIC_PROGRESS_HEIGHT] <= 240;
}

static int reload_classic_layout(void)
{
    static const u16 path[] = u"/mnt/sd_0/classic-ui.cfg";
    void *file = file_open(path);
    if (!file)
        return 0;

    char text[512];
    const int size = ((int (*)(void *, int, int, void *))0x4910a0)(
        text, 1, sizeof(text), file);
    file_close(file);

    u32 values[CLASSIC_LAYOUT_COUNT];
    if (size <= 0 || size >= (int)sizeof(text) ||
        !parse_classic_layout(text, text + size, values))
        return 0;
    for (int i = 0; i < CLASSIC_LAYOUT_COUNT; ++i)
        classic_layout[i] = values[i];
    return 1;
}
