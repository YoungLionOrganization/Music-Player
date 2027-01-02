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

Folder creation runs in the background, displays progress, and selects the new playlist when it finishes. Files are ordered by path, common audio extensions are matched case-insensitively, symlinks are not followed, and duplicate canonical paths are excluded. By default, a folder playlist is a snapshot. Enable **Keep linked with folder** in the creation dialog (unchecked by default, with a collapsible explanation) to watch the folder automatically: newly added audio files (including subfolders when recursive) are appended to the playlist and to any live queue groups linked to it without removing existing entries or deleting files. Linked playlists also allow creating an initially empty list and provide **Check linked folder now** and **Unlink folder** in the playlist actions menu.

## Edit and play

Choose a saved playlist from the searchable collection. Its track count and track list are displayed. **Add tracks…** adds local files directly to the saved playlist. The track menu moves a track up/down, removes it from the saved list or appends it to the temporary queue. Edits are saved immediately and update any [linked queue groups](#live-playlist-groups). An empty playlist remains visible.

Select **Play** to start from the first track, or select a track to start at that position. Playback links the playlist to the queue. Unlink the group to keep a separate copy. Use the playlist actions menu for rename, export, append to queue and confirmed deletion. Deleting a playlist or removing a track never deletes the audio file. Existing saved playlists retain their storage format.

## Import and export

Import local M3U, UTF-8 M3U8 and PLS; export UTF-8 M3U/M3U8. Relative paths are resolved against the playlist file location, HTTP(S) streams and track order are preserved, and unsupported schemes are skipped. PLS entries follow their numbered order. Imports have an 8 MiB and 100,000 entry limit. HLS manifests are streams, not saved playlists; enter their URL through **Add a stream**. Exports reference the audio instead of copying it.

Android document-provider folders and playlist files represented by content URIs are not currently supported for folder creation, library-file registration or import/export. Accessible local paths are required. Codec support depends on the multimedia backend.

## Appearance

Open **Settings → Appearance → Theme color**. Choose Gold, Blue, Teal, Green, Violet, Rose, Orange or a custom RGB color. The chosen color updates the full application palette: backgrounds, panels, neutral controls, text tints, outlines, selections, focus indicators, sliders and every bundled visualizer without restarting. Both dark and light modes derive custom palettes from neutral bases; resetting restores the original Gold color tokens. Native operating-system file and color dialogs may retain their system appearance. It is saved across sessions. **Reset** restores the original YoungLion Gold palette. The separate logo override remains available; select **Use theme color** to make the logo follow the overall accent. Third-party plugins with hardcoded colors may not follow the theme.

Open **Settings → Appearance → Language** to choose **System default**, **English**, **Azərbaycanca**, **Türkçe**, **Русский** or **Deutsch**. Language changes apply live across the interface without restarting or interrupting playback and are saved across sessions.

## Live playlist groups

The Resonance Studio playlist is automatic and read-only; its ordered snapshot
is updated in the same transaction as Studio library imports. The library
itself remains additive. Partial/invalid manifest reads preserve previously
known playlist membership; a complete readable manifest updates membership.

Play or append a playlist to link it to a distinct queue group. The flat
playback queue remains compatible with existing transport and plugin APIs.
Every successful playlist edit updates only linked groups of that playlist;
Studio imports use the same mechanism. The active occurrence and decoder
position are preserved when that occurrence survives an edit. If a song
appears twice, moving the second copy in the saved playlist moves that copy
in every linked group. Removing the first copy keeps the second playing
from its current position. Unlink a group to edit its copy independently.

In **Settings → Audio transitions**, choose a mode and duration. Use
**Automatic transitions** for the end of a track and **Transitions on manual
track changes** for skips. Each switch controls its own fades and overlaps.
For example, turning off automatic transitions during a manual crossfade
lets that crossfade finish. The player remembers both switches, the mode
and the duration. HTTP streams switch directly. Recordings shorter than a
second advance directly at the end.

With automatic transitions enabled, the player checks the next track again
after you add, move or remove queue entries. An eligible replacement can
still blend in if at least 250 ms of playback time remain in the transition
window. With less time left, playback switches directly at the end. If
preloading fails, editing an unrelated row leaves that attempt alone.
A different copy of the same file has its own turn.

If you press **Next** twice while the first skip is still loading, the
second skip targets the following queue entry. If the queue changes
as the player cancels the first skip, it follows the target to its new
position or cancels the skip if the target was removed. Pausing at that
moment and pressing Play again resumes the selected track.

If a short track ends while the transition is still in progress, pressing
**Next** at that moment advances one place. Selecting a specific queue
entry instead keeps that selection, even if the same file appears twice.

If the next file is missing, unreadable, corrupt or contains only video,
the current track can finish even when automatic transitions are on.
Playback then stops on the unavailable entry. Choosing **Next** yourself
can take you to that entry immediately. After fixing the file, choose
**Retry**. To move past it, choose **Next** and then **Play**. Embedded
cover art does not prevent an audio track from playing.

If you pause, stop, seek, clear the queue or select another track just
as a skip fails, the player keeps your latest choice. For example, if you
pause while the current track is still selected, pressing Play resumes
that track.

An empty linked group receives tracks when you add them to the saved
playlist. Unlinking an empty group removes it from the queue. If you linked
the same playlist twice, the other group still receives updates.

Choose **Clear queue** to stop playback and remove all queued tracks and
links, including empty groups. The queue stays empty after a restart.
Your library, saved playlists and audio files remain intact. Play or append
a playlist again to restore its link.

If the queue changes while a track menu is open, the menu closes. Open it
again on the track you want to move or remove.

On restart the player restores the last completed queue checkpoint and waits for **Play**. If the app closes during a save, recent edits can be lost. The first run with older settings imports the queue. An empty, unreadable or newer checkpoint starts with an empty queue. Use a compatible app version to read a newer checkpoint.

Addresses containing user information, a query (`?`) or a fragment (`#`) stay in the current session and are omitted from queue checkpoints. This includes public streams with query parameters. Ordinary direct stream addresses are restored. If the selected row is omitted, the next available row or the last remaining row starts at zero. A group that loses rows during saving keeps its remaining tracks as individual tracks. This rule applies to queue recovery. Avoid putting secrets in URL paths, playlist names, saved playlists or exports.

Group links are persisted alongside the queue. Legacy flat snapshots become
individual tracks. Rename preserves links; deleting a playlist removes its
linked groups, not its source audio. The queue group manager can remove a
whole group or unlink it into individual tracks. Individual linked rows are
not independently editable until unlinked, preventing a queue-only edit from
silently changing a saved playlist or being undone on its next synchronization.
Manual tracks can be reordered within their own groups. Queue groups react to
playlist edits rather than polling on their own; only playlists explicitly
created with **Keep linked with folder** watch their linked folder via OS file
watchers (desktop) or content observers and foreground checks (Android).

Groups can be moved as whole units without restarting the active track. Unchanged
Studio membership snapshots do not rewrite the ordered playlist table or trigger
unnecessary playlist/queue refreshes.

## Shuffle and navigation

Shuffle gives each queue occurrence one turn per cycle, including repeated files. Repeat off stops at exhaustion. Repeat all starts a new cycle with a different item when possible. Repeat one replays the current track when it ends. You can still use Next to select a following track. With only one track, Next is available only in Repeat all and restarts that track. Turning shuffle off and back on, replacing the queue or restoring a session starts a fresh cycle from the selected entry.

On a seekable track, Previous restarts the track if the position is past 3,000 ms. Press it again near the start to go back. At exactly 3,000 ms it still selects the preceding track if available. On a live stream without seeking or after the queue ends, Previous goes straight to the preceding selection when one exists. Going back from the end leaves playback stopped.

Shuffle remembers up to 1,024 recent selections. Next retraces your steps before choosing another unplayed track. Moving a track or group preserves its history. If you visit A, B, A and then remove B, the two visits to A become one stop. Separate queue copies of the same file still count as distinct tracks.

While the player prepares a return to the first row or a previous shuffle selection, Previous is temporarily disabled. A preload consumes no turn until handoff. If you press Previous and then Next before the switch, the current track keeps playing at its existing position.

If you remove the current track or its linked group, playback follows the same order as Next. A paused player stays paused. With Repeat off and no turns left, playback stops. You can press Play to hear the last surviving selection again.

A track added while the player is preparing to repeat the queue gets a turn before the next cycle starts. If you already pressed Next to wrap to the start, adding a track leaves that choice in place.
