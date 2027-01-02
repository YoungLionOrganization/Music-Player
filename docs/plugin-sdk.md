# Extension SDK

The host owns one player session. A shell is a QML item that receives the player and registry as required properties. Changing the shell destroys its visual objects and leaves the session in place. A shell root must derive from Qt Quick `Item`. If the selected entry disappears, object creation fails or the root is nonvisual, the host restores the bundled shell. A successful selection made before recovery runs takes precedence. Press Ctrl+Shift+R to return manually.

| Entry path | Contract |
|---|---|
| Bundled Qt plugin | Implements `MusicPlugin` and registers through Qt's static plugin instances |
| Local QML package | A JSON manifest names an entry file relative to the manifest directory |
| Native library | A Qt plugin exposing the interface declared in `sdk/MusicPlugin.h` |

A contribution has an `id`, a display `name`, a `kind` and an `entry`. Use a reverse-domain ID to avoid collisions. A `shell` receives `player` and `plugins`. A `visualizer` receives `player`, whose `waveform` and `spectrum` properties provide normalized samples and band amplitudes. Entry files should instantiate a Qt Quick item. The sample packages demonstrate both contracts.

Native extensions run in the same process as the player and must use a compatible Qt kit, compiler ABI and target architecture. QML packages also execute with the application user's permissions. Install executable packages only from sources you trust. Local QML package references are restored at startup. Use --safe-mode to start with bundled plugins. Loading a native library from the file picker registers it for the current session.

The SDK will follow `MAJOR.MINOR.PATCH`. Keep existing interfaces compatible across additive releases. Document and test any breaking contract before changing its compatibility identifier.

The `page`, `source`, and `settings` kinds receive the same two properties as a shell and open in the default shell's extension panel. A source panel can use `player.enqueue(url)` to deliver local tracks and direct streams to the queue.

## Playback state

Read `player.playbackState` in QML. The host publishes `Stopped` for an idle selection, `Loading` while waiting for focus or opening a requested source, `Buffering` while awaiting progress or stalled, and `Playing` once the deck advances. An explicit pause or a transient focus interruption reports `Paused`. A playback error or inactivity timeout reports `Failed`. Finishing the queue reports `Ended` until another transport action.

For direct HTTP(S) playback the host reports `Buffering` during a connectivity check or retry delay. Display `player.error` for the localized retry count. Keep controls bound to `playRequested`. The queue entry survives a reopen, but its decoder generation changes. Ignore the old timeline until `seekable` returns. A stream with no known duration reconnects without a seek. A finite stream that ends more than a second before its declared duration can trigger recovery. Inaccurate duration metadata may look like an interruption.

Qt can report the same resource error for a network outage and a denied request. The host checks ambiguous failures with a HEAD request to the original URL, with a 2.5 second deadline, no user info and no redirects. A reachable endpoint, transport outage, HTTP 408, 429, 500, 502, 503 or 504 permits a retry. A denied request or TLS handshake failure stops recovery. A 405 or 501 response to HEAD permits a retry only if playback already produced audio or advanced. A server that treats HEAD differently from GET may need manual retry. The two retries use one and two second delays. Stop, pause, focus interruption and selection changes cancel pending work. A 15 second stall before initial progress still requires explicit Play.

Use `playRequested` for user intent, which survives transient focus loss. The existing `playing` flag reflects the decoder. Check `seekable` separately and pass the captured `entryGeneration` to `seekEntry` when completing a drag. The queue URL in `activeSource` stays fixed during provider fallback. The current decoder URL in `effectiveSource` can change. Keep both URLs private.

For local MP3 files, duration can be zero while the host checks the selected track. A positive duration can coexist with `seekable` set to false. If an unindexed variable-rate track disagrees with the decoder by more than 150 ms, the host reports the counted length and supports sequential playback. Disable the seek control and allow pause and resume. The host skips saved offsets and automatic transitions for these tracks.

Queue rows are positions. The host assigns each copy of a URL its own session ID, including copies in separate [linked groups](playlists.md). A move can change `player.index` while `entryGeneration` stays the same. Read the current row again after a queue change. Loading a replacement queue or restoring the session assigns fresh IDs. For a full playlist refresh without a matching row edit, the host pairs equal URLs in occurrence order within each group.

Pass the file dialog’s `selectedFiles` to `player.enqueueFiles(urls)`. It returns false for an empty selection or while another selection is pending. A single file uses the synchronous path. For multiple files, true means the host accepted the job. Bind the busy indicator to `player.queueBuilding` and let users call `player.cancelQueueBuild()` until publication. The host appends supported URLs in order after any intervening edits. Clearing or replacing the queue cancels the job. Observe `queueChanged` for a successful append and `player.error` for an entirely unsupported selection. Existing `enqueue` and `enqueueMany` calls remain synchronous.

Use the `queueGroup` role of `player.queueModel` for section labels. Pass the numeric prefix before the first `|` to `player.queueGroupAt(index)`. The result contains `playlist`, `name`, `count` and `linked`. Invalid indices return an empty map. Group membership is available when the model announces inserted or changed rows. Discard cached menu indices on `queueChanged`. Check `canMoveQueueTrack(from, to)` or `canRemoveQueueTrack(row)` before offering individual edits. Moves stay within one manual group. To edit a linked copy independently, call `unlinkQueueGroup(group)`.

Use `player.queueGroupCount` for the number of groups, including empty links. In QML, bind each visible delegate to `index >= 0 && index < player.queueGroupCount ? player.queueGroupAt(index) : null`. The count property uses `queueChanged` so the binding refreshes even when groups reorder without changing the count. The legacy `player.queue` and `player.queueGroups` snapshots still build all rows on request.

Enable **Clear queue** when `player.queueGroupCount > 0`, even if the model has no tracks. Call `player.clearQueue()` once to stop both decks, remove all groups and save the empty queue. The host sets `index` to −1. Repeating the call on an empty queue emits no additional `queueChanged` signal.

In `player.queueModel`, `trackData.playbackFailed` marks a local file or content entry after an active decoder error and any provider fallback. The marker follows that occurrence through queue edits. It clears on decoded audio or playback progress, removal or session replacement. Offer `player.playAt(index)` for an explicit retry. Repeat modes stop on the failed entry. Network recovery is separate.

If a manual skip fails during preparation, the outgoing entry is still selected when the host reports the transition closing. Calling `player.playAt(player.index)` during that notification keeps the outgoing track playing at its current position. Without a new transport command, the host tries the requested entry directly. Moving it during the notification preserves that choice at its new row. Removing it cancels the skip, even if another copy of the same URL remains.

If a short track ends during a transition, the host notifies controllers as the transition closes. Calling `player.playAt(player.index)` at that point replays the ending occurrence. Its entry ID and generation stay the same. A Pause followed by Play during the notification also keeps that occurrence.

### Shuffle controls

Bind Previous and Next to `player.canGoPrevious` and `player.canGoNext`. Call `player.previous()` and `player.next()` so the host applies the restart threshold and history cursor. While Previous prepares a return to the first row or a shuffle history visit, the host sets `canGoPrevious` to false and ignores further Previous commands. Next can cancel that return even at the end of a shuffle cycle. The last visible row may still have a next turn. Duplicate URLs have separate turns, and removing the active row can change the selection without changing its URL. Use `entryGeneration` to guard decoder callbacks. The host tracks [shuffle order](playlists.md#shuffle-and-navigation) separately.

### Volume during transitions

`player.volume` is the selected master level. Each deck can have a lower gain during playback. When a blend is cancelled, `player.transitioning` becomes false while the surviving deck can still be returning to the master level. Repeating or raising the master setting preserves this gradual increase. Lower settings reduce the gain immediately. Pause, Stop and focus loss take effect without waiting for the ramp.

Call `player.toggleMute()` and bind the action label to `player.volume > 0`. Setting the master to zero through the slider or MPRIS also mutes both decks. The host saves the last positive level across restarts. Repeated zeros preserve it. Unmute restores that level or defaults to 0.7 if no valid level was saved. Setting a positive volume directly replaces the saved level. Neither action starts playback.

### Desktop audio output

Bind a selector to `player.outputNames` and `player.outputIndex`. Write the selected row on user activation. Row zero follows the system default. Both properties refresh through `outputsChanged` after the host applies the route to both decks. Names may repeat and rows may move. Leave selection storage to the host. Linux builds with libpulse can restore a matching output ID on restart. Removing that output or choosing row zero clears the preference. Keep mobile routing under system control.

### Playback speed

Write a finite multiplier between 0.5 and 2 to `player.preferredPlaybackRate`. The host saves this preference, which defaults to 1. Read `player.playbackRate` for the current decoder rate and `minimumPlaybackRate` and `maximumPlaybackRate` for the current bounds. Out-of-range writes leave the setting unchanged. HTTP(S) sources use fixed 1× playback. If either deck rejects a requested rate, both return to normal speed. The preference survives for the next supported entry. The bundled slider uses quarter steps. Qt 6.8 controls pitch behavior and faster playback can raise pitch.

Positions and seeks use media time. A second of playback at 2× advances the track by about two seconds. The transition duration stays in elapsed milliseconds, limited by available material. Linux MPRIS reports the effective Rate and bounds. Setting Rate to zero pauses without changing the preference. Android publishes the effective speed while playing and zero while the clock is held.

## Theme and menus

QML contributions can import `MusicPlayer` and use its `Constants` singleton. Bind the theme and colors so already-open views follow changes. Keep a visible keyboard focus indicator and use text or an icon in addition to color for selected states. A visualizer may choose its own artwork colors.

```qml
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import MusicPlayer

Button {
    id: trigger
    text: qsTr("Options")
    onClicked: options.open()

    Menu {
        id: options
        y: trigger.height
        popupType: Popup.Item
        Material.theme: Constants.isDark ? Material.Dark : Material.Light
        Material.foreground: Constants.textPrimary
        Material.accent: Constants.accent

        background: Rectangle {
            implicitWidth: 200
            radius: 12
            color: Constants.surfaceRaised
            border.color: Constants.borderStrong
        }

        MenuItem {
            id: option
            text: qsTr("Show details")
            background: Rectangle {
                color: option.highlighted ? Constants.surfaceSelected : "transparent"
                border.width: option.highlighted || option.visualFocus ? 2 : 0
                border.color: Constants.focusRing
            }
        }
    }
}
```
