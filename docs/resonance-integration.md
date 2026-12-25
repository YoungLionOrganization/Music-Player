# YoungLion Resonance Studio integration

The player discovers the Studio's existing `history.json` via Qt's application
data locations (including the sibling YoungLion application directory).
No Studio process, AI model, network service or audio copy is required. The
Studio's QSaveFile publication is the completion event; only readable supported
local audio files from completed records are imported.
The reader accepts histories up to 16 MiB. Legacy entries need no status.
When present, `status` must be `completed` and `completed` must be true.
The Studio title is preserved even if an audio file has no embedded title. Other audio metadata
continues to use the player's existing metadata probe/cache.

On startup the player checks the known manifest paths once. It then watches
the manifest and its nearest existing parent directory using QFileSystemWatcher.
A single-shot 180 ms debounce coalesces filesystem notifications and re-arms
file watches after atomic replacement. The existing background import pipeline
parses the manifest and writes SQLite without blocking the GUI. Canonical paths
and unique library rows prevent duplicates. Events received during another
library import are processed after it finishes. No repeating discovery timer,
recursive directory scan or automatic queue append is used.

The library is additive: deleting or temporarily losing the Studio history
does not delete previously imported tracks, playlists or files. Manual imports
do not overwrite Studio titles. Set `YOUNGLION_RESONANCE_HISTORY` to an accessible
absolute history file for portable/custom installations or sandbox mounts.
Linux, Windows and macOS use the same Qt implementation; target-platform
runtime verification is required. Sandboxes need explicit shared-directory
access. Android/iOS cannot automatically read another app's private storage;
a shared platform provider/export contract is required for those platforms.
No mobile cross-app compatibility is claimed.

The queue's Clear queue action stops playback, cancels transitions, clears
selection and persists the empty queue. The library and saved playlists are
not modified.

## Discovery and troubleshooting

The player checks the native application-data sibling, Qt generic data/config
locations, XDG and Windows app-data roots, and the real home directory when
exposed by a packaged environment. Current and historical Studio names are
supported; all readable matching manifests are combined instead of allowing an
empty manifest to shadow another one. The Library displays a Studio import
status, including unreadable audio and invalid histories. Use its Studio menu
to select a custom history.json, refresh on demand, or restore automatic
discovery. The custom path persists and takes priority over the environment
variable. Only file events, application activation and explicit refresh
trigger rechecks. The Studio is not modified.

Flatpak permits read-only access to the native Studio data directory; audio
stored elsewhere still requires read access to its actual directory. Strict
Snap confinement can block hidden host paths even when the home plug is
connected. Use a permitted shared location or a native installation; selecting
a manifest does not grant access to every file referenced by it.

Library playback now queries only the requested track: it selects an existing
queue entry or appends that single track. It never expands the whole library.

For completed records the reader also watches up to 64 existing output directories outside the manifest folder. An atomic file arrival or removal triggers the same debounced history refresh. A newly registered watch requests one catch-up pass. Only supported files named by eligible records enter the smart playlist. Ordinary playlists remain independent. If a watch is unavailable, use Refresh Studio history after the output becomes accessible.

Track information reports YoungLion Resonance Studio as the source of a history import. The reader uses completed record paths and titles, never the private project snapshot, prompt or inference parameters. Use embedded artwork, a matching local LRC and the optional [published companion](library-performance.md) for public generation credits and lyrics. The player reads those details on demand. Legacy history does not establish a public versioned Studio metadata schema. A renamed output needs its new path in the history. The smart playlist follows that publication while independent saved queue URLs remain unchanged.
