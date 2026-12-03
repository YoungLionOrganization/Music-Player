# Playlist guide

[Project README](../README.md) · [Installation](installation/README.md)

Open **Add music → Playlists** in the default player shell. The playlist manager can create, preview, load, play, append, rename, update, export and remove saved playlists.

## Turn a folder into a playlist

1. Enter a name, or leave the name field empty to use the selected folder's name.
2. Leave **Include subfolders** checked to scan nested folders, or uncheck it to scan only the top level.
3. Select **Create from folder…** and choose an accessible local music folder. You can also open **Add music → Folder to playlist…** to choose a folder immediately.
4. Select the saved playlist and press **Play**, **Load queue**, or **Append to queue**.

The scan includes common audio extensions such as MP3, FLAC, OGG/OGA, Opus, WAV, M4A, AAC, WMA, AIFF, ALAC, MKA, AC3, APE and WavPack. Extensions are matched case-insensitively. Tracks are ordered by path; symbolic links are not followed and duplicate canonical paths are excluded. Actual playback depends on the installed multimedia backend and codecs.

A folder playlist is a snapshot, not a live synchronized folder. Creating it does not replace the active queue, copy music, or delete files. Android document-provider folders and playlist files represented by content URIs are not currently supported by the playlist manager; it requires accessible local paths. Folder creation scans in the background with an indeterminate progress indicator. Large folders may take time to enumerate, but playback and the interface remain available.

## Manage saved playlists

- **Save current queue:** save the current track order under a new name.
- **Play:** replace the active queue and begin playback after confirmation.
- **Load queue:** replace the active queue without starting playback after confirmation.
- **Append to queue:** add tracks to the existing queue, preserving intentional duplicate entries.
- **Rename:** change the selected playlist name without replacing another saved list.
- **Update from current queue:** explicitly replace the selected saved list with your edited queue, after confirmation.
- **Delete:** delete only the saved playlist, not audio files.

Track counts and a preview are available for each selected list. Existing saved playlists use the same settings format and do not need migration. Names must be nonempty and unique.

## Import and export

Import local **M3U**, **UTF-8 M3U8**, and **PLS** playlists. Enter a new name or use the filename as the default. Relative paths are resolved against the playlist file's directory, absolute local paths and HTTP(S) streams are supported, and track order is preserved. PLS uses the numbered File entries. Unsupported schemes are skipped. M3U/PLS legacy text encodings are interpreted using the system encoding when UTF-8 decoding fails.

Export a saved playlist as **M3U8** or **M3U** (both written in UTF-8). Local tracks are written as relative paths where possible; HTTP(S) URLs remain URLs. Export does not package the referenced audio. Keep the playlist and music together when moving files between computers. Windows absolute drive paths may need adjustment on Linux/macOS. A file path may be unavailable on another device, and stream URLs may expire.

HLS manifests containing EXT-X directives are not ordinary playlists: use **Add a stream** with the stream URL instead. Imports are limited to 8 MiB and 100,000 entries. Only import playlists from trusted sources; inspect unknown remote stream addresses before playback.
