# Changelog

## 0.1.0 — Playback fixes

- Add MP3 bitrate and VBR information to the playback screen, with a sample
  rate fallback when native metadata omits it. Cache the read for each track.
- Reuse cached Album Artist in Recently Played. Entries without cached
  metadata use their stored artist and title or the filename.
- Retain the inherited Cassette interface as a separate buildable source
  snapshot.

The reported early end of some MP3 tracks is still open.

## Cassette R12 — Valkavalhalla

R12 changed the version shown on the device to `V2.3 R12`. It retained
the R11 playback executable and the features below.

- Screen-off play/pause and previous/next controls.
- Animated Cassette playback screen, a saved animation toggle, and an
  optional cover background.
- Track information with Album Artist, duplicate-name suppression, and
  filename fallback. Apply the same formatting to Recently Played.
- Folder-based track counts without hidden or non-audio files. In Folders,
  use the filename order for the displayed position.
- Prefer FLAC `ALBUMARTIST` when both Album Artist tag spellings are present.
- Faster scrolling for long playback titles, live time and progress during
  seek preview, and retention of the final-track display when playback stops.

[Upstream release and source archive](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/)
