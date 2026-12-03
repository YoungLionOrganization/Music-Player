# Playlist and library guide

[Project README](../README.md) · [Installation](installation/README.md)

## Navigate your music

YoungLion separates the persistent music library, saved playlists and the temporary playback queue. Select **Playlists** from the desktop tabs or the mobile bottom navigation. The desktop tab displays the number of saved playlists. On wide screens, the playlist collection and selected track list appear side by side; narrow screens show the collection first, then its detail page. Use **Back** to return to the collection.

The **Library** tab lets you scan a local folder, add individual music files and play directly from the collection. Opening a track starts playback from that track in the library's current order. The track actions menu can add it to an existing playlist or to the temporary queue. Library imports do not automatically add files to the queue.

## Create playlists

Select **Playlists → + New** and choose:

- **Empty playlist:** create a named list without playing music or creating queue entries.
- **From folder…:** select a music folder. Enter a name or use the folder name; include subfolders by default.
- **Import playlist…:** import M3U, M3U8 or PLS. Use the filename as the default name.
- **Save current queue:** save the temporary queue as a new list.

Folder creation runs in the background, displays progress, and selects the new playlist when it finishes. Files are ordered by path, common audio extensions are matched case-insensitively, symlinks are not followed, and duplicate canonical paths are excluded. A folder playlist is a snapshot, not a live synchronized folder.

## Edit and play

Choose a saved playlist from the searchable collection. Its track count and track list are displayed. **Add tracks…** adds local files directly to the saved playlist. The track menu moves a track up/down, removes it from the saved list or appends it to the temporary queue. Edits are saved immediately and never change the active queue. An empty playlist remains visible.

Select **Play** to start from the first track, or select a track to start at that position. Playback uses a separate queue snapshot so further edits to the saved playlist do not unexpectedly alter the current session. No manual queue transfer is required. Use the playlist actions menu for rename, export, append to queue and confirmed deletion. Deleting a playlist or removing a track never deletes the audio file. Existing saved playlists retain their storage format.

## Import and export

Import local M3U, UTF-8 M3U8 and PLS; export UTF-8 M3U/M3U8. Relative paths are resolved against the playlist file location, HTTP(S) streams and track order are preserved, and unsupported schemes are skipped. PLS entries follow their numbered order. Imports have an 8 MiB and 100,000 entry limit. HLS manifests are streams, not saved playlists; enter their URL through **Add a stream**. Exports reference the audio instead of copying it.

Android document-provider folders and playlist files represented by content URIs are not currently supported for folder creation, library-file registration or import/export. Accessible local paths are required. Codec support depends on the multimedia backend.

## Appearance

Open **Settings → Appearance → Theme color**. Choose Gold, Blue, Teal, Green, Violet, Rose, Orange or a custom RGB color. The chosen color updates the full application palette: backgrounds, panels, neutral controls, text tints, outlines, selections, focus indicators, sliders and every bundled visualizer without restarting. Both dark and light modes derive custom palettes from neutral bases; resetting restores the original Gold color tokens. Native operating-system file and color dialogs may retain their system appearance. It is saved across sessions. **Reset** restores the original YoungLion Gold palette. The separate logo override remains available; select **Use theme color** to make the logo follow the overall accent. Third-party plugins with hardcoded colors may not follow the theme.
