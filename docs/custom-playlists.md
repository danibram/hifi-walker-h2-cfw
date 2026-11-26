# Custom playlists plan

Let listeners create and play named playlists on the H2. A playlist can
include tracks from any albums or folders on the microSD. The same file
can belong to several playlists.

## Controls

- **Library → Playlists** lists Favorites and the listener’s named playlists.
  Select a playlist to see its songs. Select a song to play it, or use the
  playlist menu to start from the beginning or shuffle the list.
- **Menu → Add to playlist** is available from a song in the library, in
  Folders, and in Now Playing. Show the last-used list first, then the other
  lists and **New playlist…**. Use the wheel to select and the center button
  to confirm. A simple wheel-driven keyboard handles names and renaming.
- The playlist menu can rename or delete the list. The track menu can remove
  a song from the list. Deleting a list or removing a song keeps the audio
  file on the card. Adding a song already in the selected list leaves one
  entry there.

## Implementation order

1. **Test native playlist support on V2.3.** The stock executable exposes
   playlist creation, track insertion and removal, and renaming routines.
   Trace their callers and how playback opens a list. Test two named lists
   that share one track. Check that both survive a library scan and reboot,
   and that a missing MP3 does not stop a queue with playable tracks.
2. **Connect the menus to the proven path.** Reuse HiBy’s playlist storage
   and playback queue if the hardware test confirms both. If native editing
   or persistence fails, test storing UTF-8 `.m3u8` files with relative paths
   and opening them through the native playlist player. Commit list edits as
   a transaction or replace a playlist file only after its new contents are
   saved.
3. **Verify behavior on the device.** Check existing Favorites and imported
   M3U lists, adding during playback, accented names, delete and rename,
   shuffle within a single list, and a full or missing card during a save.
   Compare wheel response and uninterrupted playback with stock. Keep disk
   reads and writes out of drawing and rotation callbacks.

## Add a folder

Once individual tracks work, add **Menu → Add to playlist** on a folder with
an **Include subfolders** option. Use Explorer’s track order and add the
selection in one operation.
