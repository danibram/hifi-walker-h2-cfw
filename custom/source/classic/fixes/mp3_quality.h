typedef struct {
    int kbps;
    int rate;
    int samples;
    int bytes;
    int mono;
} Mp3Frame;

typedef struct {
    int kbps;
    int rate;
    int variable;
} Mp3Quality;

static Mp3Frame mp3_frame(const u8 *header)
{
    static const u16 mpeg1[] = {0,32,40,48,56,64,80,96,112,128,160,192,224,256,320,0};
    static const u16 mpeg2[] = {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,0};
    static const u16 rates[] = {44100,48000,32000};
    const int version = (header[1] >> 3) & 3;
    const int rate_index = (header[2] >> 2) & 3;
    Mp3Frame frame = {0};
    if (header[0] != 0xff || (header[1] & 0xe6) != 0xe2 ||
        version == 1 || rate_index == 3)
        return frame;
    frame.kbps = (version == 3 ? mpeg1 : mpeg2)[header[2] >> 4];
    if (!frame.kbps)
        return frame;
    frame.rate = rates[rate_index] >> (version == 3 ? 0 : version == 2 ? 1 : 2);
    frame.samples = version == 3 ? 1152 : 576;
    frame.bytes = (frame.samples * 125 * frame.kbps) / frame.rate + ((header[2] >> 1) & 1);
    frame.mono = (header[3] >> 6) == 3;
    return frame;
}

static int mp3_average(Mp3Frame frame, u32 bytes, u32 frames)
{
    if (!bytes || !frames)
        return 0;
    const unsigned long long scale = (unsigned long long)frames * frame.samples * 125;
    const unsigned long long rounded = (unsigned long long)bytes * frame.rate + (scale >> 1);
    if (rounded >= scale * 321)
        return 0;
    int low = 0, high = 320;
    while (low < high) {
        int middle = (low + high + 1) / 2;
        if (scale * middle <= rounded)
            low = middle;
        else
            high = middle - 1;
    }
    return low;
}

static Mp3Quality read_mp3_quality(const u16 *path)
{
    Mp3Quality quality = {0};
    void *file = file_open(path);
    if (!file)
        return quality;

    u8 header[10], next_header[4], tag[18];
    if (!file_read(file, header, sizeof(header)))
        goto done;
    int offset = 0;
    if (header[0] == 'I' && header[1] == 'D' && header[2] == '3') {
        if (header[3] < 2 || header[3] > 4 ||
            ((header[6] | header[7] | header[8] | header[9]) & 0x80))
            goto done;
        offset = 10 + syncsafe(header + 6);
        if (header[3] == 4 && (header[5] & 0x10))
            offset += 10;
    }

    Mp3Frame frame = {0}, next = {0};
    // Confirm two consecutive frames and cap I/O on malformed files.
    for (int end = offset + 512; offset < end; ++offset) {
        if (!file_seek(file, offset, 0) || !file_read(file, header, 4))
            goto done;
        frame = mp3_frame(header);
        if (!frame.bytes)
            continue;
        if (!file_seek(file, offset + frame.bytes, 0) ||
            !file_read(file, next_header, sizeof(next_header)))
            goto done;
        next = mp3_frame(next_header);
        if (next.bytes && next.rate == frame.rate && next.samples == frame.samples)
            break;
        next.bytes = 0;
    }
    if (!next.bytes)
        goto done;

    quality.rate = frame.rate;
    const int xing = 4 + (frame.samples == 1152 ? (frame.mono ? 17 : 32) : (frame.mono ? 9 : 17));
    if (frame.bytes >= xing + 16 && file_seek(file, offset + xing, 0) &&
        file_read(file, tag, 16)) {
        const u32 marker = be32(tag);
        if (marker == 0x58696e67) { /* Xing */
            quality.variable = 1;
            if ((be32(tag + 4) & 3) == 3)
                quality.kbps = mp3_average(frame, be32(tag + 12), be32(tag + 8));
            goto done;
        }
        if (marker == 0x496e666f) { /* Info */
            quality.kbps = next.kbps;
            goto done;
        }
    }
    if (frame.bytes >= 54 && file_seek(file, offset + 36, 0) &&
        file_read(file, tag, sizeof(tag)) && be32(tag) == 0x56425249 &&
        tag[4] == 0 && tag[5] == 1) { /* VBRI */
        quality.variable = 1;
        quality.kbps = mp3_average(frame, be32(tag + 10), be32(tag + 14));
        goto done;
    }

    quality.kbps = frame.kbps;
    offset += frame.bytes;
    for (int i = 0; i < 24; ++i) {
        if (next.kbps != frame.kbps) {
            quality.variable = 1;
            quality.kbps = 0;
            break;
        }
        offset += next.bytes;
        if (!file_seek(file, offset, 0) || !file_read(file, next_header, sizeof(next_header)))
            break;
        next = mp3_frame(next_header);
        if (!next.bytes || next.rate != frame.rate || next.samples != frame.samples)
            break;
    }

done:
    file_close(file);
    return quality;
}
