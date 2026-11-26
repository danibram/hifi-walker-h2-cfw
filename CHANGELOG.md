# Changelog

## 0.3.0 — H2 Classic

- Split Home with album artwork, restyled library and settings menus, and
  updated playback, Bluetooth, speaker, and battery icons.
- Four Now Playing views, including Classic with square artwork and volume
  controls in the playback timeline.
- Custom fonts from the microSD card and configurable layouts through
  the visual editor and **Reload Classic UI**.
- MP3 bitrate and VBR display, sample rate fallback, and cached Album Artist
  metadata in Recently Played.

## 0.2.0-dev.3 — Classic UI and volume controls

- Match the blue play and gray pause icons in the silver status bar to the
  size used in Classic Now Playing. Both line up with the battery.
- Use right-aligned **On** and **Off** labels in Bluetooth and other settings
  that share HiBy's switch graphics.
- Follow HiBy's image selection for album covers in Classic and Artwork.
  Accept the native 32-bit cover buffer when its pixel format field is unset,
  and refresh the cached thumbnail when HiBy publishes new artwork.
- Fill Classic's artwork square with the current cover. Center smaller covers
  at their decoded size.
- Draw volume in the normal Now Playing footer. The playback times give way
  to the status bar's speaker icons, with a quiet speaker at the left and a
  filled speaker with waves at the right.

## 0.2.0-dev.2 — Classic volume

- Volume keys open a white panel in Classic Now Playing. It keeps the audio
  format details, shows the live volume beside them, and uses the playback
  bar and speaker icons in place of the progress and time readouts. The
  native volume dialog still handles input and dismissal.

## 0.2.0-dev.1 — Classic UI

- Split Home with the native translated destinations and a pane for the last
  cover loaded in Classic or Artwork. Home falls back to the record when
  there is no cached cover or **Show album art** is disabled.
- Shared colors and selection styling for Home, standard lists, and settings,
  plus a Classic status bar. Lists continue to use the HiBy font-size setting.
- Four selectable Now Playing views. Classic places album art inside the
  record. Artwork uses a dedicated cover panel, Cassette retains the reels,
  and Stock restores HiBy's playback view.
- Live reload for supported positions and colors in `classic-ui.cfg`.
  The editor exports this device configuration and the build defaults as JSON.
- Live switching between HiBy, Classic, and SD fonts. Failed loads and saves
  preserve the current face. Now Playing captions use the correct glyph
  bearings for track details, elapsed time, and audio quality.
- Draw the selected playback view on entry and defer file reads for track
  metadata to the playback timer.
- The firmware label includes the Classic version. Docker outputs record
  the source revision and a SHA-256 for the exact update image.

This is a development snapshot. The versioned image still needs package
verification and hardware testing before release.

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
