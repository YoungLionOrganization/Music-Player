# YoungLion Resonance Studio integration

The player discovers the Studio's existing `history.json` via Qt's application
data locations (including the sibling YoungLion application directory).
No Studio process, AI model, network service or audio copy is required. The
Studio's QSaveFile publication is the completion event; only readable supported
local audio files from completed records are imported. The Studio title is
preserved even if an audio file has no embedded title. Other audio metadata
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
