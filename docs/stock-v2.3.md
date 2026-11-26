# What we learned about stock V2.3

These observations apply to the exact [supported V2.3 image](../README.md#supported-base-and-build-inputs).
Addresses in this document are virtual addresses in its little-endian MIPS
`hiby_player` ELF. Package offsets are stated separately. See
`BUILD-V23.md` in the R11 directory of the source archive for earlier
playback and metadata work. [Valkavalhalla's R12 source archive](https://www.reddit.com/r/DigitalAudioPlayer/comments/1we7ioe/hifi_walker_h2_custom_firmware_screenoff_controls/)

## Package and executable

- The `.upt` is an ISO 9660 image. In this verified input, the system image
  occupies the byte interval `[51200, 58714112)` and the updater manifest
  starts at byte `61466624`. The manifest names `kernel` and `rootfs`.
  The rebuild replaces the filesystem extent and its MD5 field. Verification
  compares the remaining package bytes against stock.
- The patched rootfs is checked against an explicit allowed set of changes
  to regular-file contents. It permits `/usr/bin/hiby_player` and
  `/usr/resource/product_config.ini`. Finalization restores the recorded
  inode metadata and recalculates the affected UBIFS CRCs.
- `hiby_player` contains both LiteGUI and the audio player entry points.
  The build uses the stock ELF's program headers to map virtual addresses
  to file offsets. It appends a MIPS load segment at `0x900000` and
  asserts the original instruction words before redirecting calls.
- An MD5 or SHA-256 match verifies bytes. Record how a new stock image was
  acquired and verify hardware compatibility separately before adopting it.

## Launcher and lists

| Observation | Evidence and consequence |
| --- | --- |
| Home labels are stored as pairs of 128-byte captions. | The native launcher selects the display caption at activity offset `0x130 + row * 0x100`. Reading successive 128-byte strings produced duplicate variants such as `Category` and `CATEGORY`. Keep the native labels and their associated actions together. |
| The launcher has an existing selection state. | The selected index is stored at activity offset `0x560`. Classic attaches the vertical list at the setup site `0x4458b4` and refreshes it at the native navigation sites. The list draws its own focus and background with any stock theme. |
| List colors and font size come from different native configuration entries. | The `0x420c80` getter reads the table at `0x760750`. IDs `7` and `8` are `list_text_color` and `list_text_focus_color`. IDs `30` and `31` are the regular and focused font sizes and incorporate the device font-size preference. The stock themes in this image use base size 16. |
| Color set only on an individual row can disappear on the next refresh. | Native row formatters at `0x421e80` and `0x4aea20` fetch colors each time. Classic sets the common palette when stock configuration finishes loading, at the return path rooted at `0x420c5c`. Its wrapper preserves the original return path and unrelated settings. |
| The list resources have a shared load path. | Classic styles the matching decoded bitmaps at the load call at `0x421d50`. Stock themes use 320 × 240 for `list/bg.png` and 318 × 31 for `list/select.png`. Screens with other draw paths need their own checks. |
| HiBy loads the shared status bar when it creates the widget or reloads the theme. | The native loader calls `0x478ea4` once per status resource ID. Classic styles those decoded bitmaps and sets the status text at the native widget's own color calls. The playback layouts use the same native bar as the menus. |
| Horizontal and vertical alignment are separate flags. | Native code at `0x486060` uses `0x04` for left alignment. The vertical path checks `0x80`. Clearing the latter moved a representative 16-pixel label seven pixels up in a 30-pixel row. Keep native row alignment flags for the shared lists. |

An early dark-list prototype produced text that appeared on entry and
disappeared after a wheel movement. The current design applies one palette
to normal and focused rows and keeps the native alignment. Check both
rows affected by a wheel movement when exploring a new palette. The host
preview shows the intended colors. Check LiteGUI's composed text on the H2.

## Playback and first paint

- The inherited refresh callback runs on HiBy's approximately 250 ms
  playback timer. Starting a custom view only on that tick allowed a stock
  frame to appear first in earlier builds. The call site at `0x437370`
  now applies the selected view during plane creation. That first pass uses
  available native metadata and defers additional file reads and folder
  scanning to playback updates.
- HiBy can supply its wallpaper bitmap before cover art is available.
  Artwork draws a stable empty cover slot until a real cover is available.
  On the tested device, the original entry flash stopped after the
  first-paint changes.
- Native timer 13 represents a pending seek. The preview uses the pending
  position at playback-state offset `0x6c` while that timer is active.
  The stock callback still commits the seek. The MP3 quality reader adds
  display metadata, while the reported early cutoff remains a separate
  playback issue.
- Keep file reads out of the draw and wheel callbacks. Recently played
  uses cached or native metadata when drawing rows. A cold row can display
  the native artist and title until the add-on has cached the album artist.

A native transition can cross several callbacks. When changing one, record
its input registers, delay slot, saved registers, return path, and resource
ownership. An instruction assertion guards the write location. A regression
through the native caller provides evidence about its behavior.

## Performance and memory

These traces ran stock MIPS instructions with test doubles for the
allocator, PNG decoder and filesystem calls. The counts identify work done
by the stock player. Timing and memory growth during normal H2 use still
need measurement on the device.

- **Home decodes nine PNGs each time it creates the screen.** The loop at
  `0x445458` uses `lg_image_load2`, which goes through
  `lg_image_load_uncache`. Each stock theme has a 320 × 240 background,
  four 100 × 100 icons and four 22 × 22 focus icons. The resulting pixel
  buffers and bitmap headers total 475,160 bytes (about 464 KiB) per
  creation, before decoder scratch space. In 20 emulated create and
  destroy cycles, the native destructor at `0x444c60` freed all nine
  bitmaps each time. Count actual screen creations when measuring this
  cost on the H2, since returning to an existing screen can reuse it.
- **Explorer can make directory entry wait on storage.** The directory
  setup routine at `0x44a240` calls `lg_explorer_scan_and_insert_music_db`
  synchronously. That routine has a reuse path for the current scan state.
  Directory setup can also call `lg_explorer_is_empty` at `0x44a120`,
  which reads entries until it finds a visible subdirectory or playable
  file. With 100 unsupported entries in the trace, it checked all 100
  and advanced the iterator 100 times. With a playable first entry it
  checked one and skipped the iterator advance. Both paths closed the
  iterator. Compare entry latency on the same SD card using directories
  with different numbers of unsupported entries.
- **Explorer leaks allocations if scan setup runs out of memory.** In
  `lg_explorer_scan_and_insert_music_db` (`0x50e880`), the five allocation
  checks at `0x50e8f0`, `0x50e910`, `0x50e920`, `0x50e934` and
  `0x50e948` branch to an error return at `0x50eb6c`. That return skips
  the cleanup at `0x50eb08`–`0x50eb60`. Returning null from each request
  in turn reproduced four leaks after partial allocation. Depending on
  which request fails, it leaves 736, 1,272 or 1,808 requested buffer
  bytes live, plus one allocated list if the final request fails. The
  first failure leaves no allocations live. This establishes a leak under
  allocation failure. Its frequency on the device remains unknown.
