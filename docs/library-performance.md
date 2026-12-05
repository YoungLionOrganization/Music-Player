# Large music collection performance

The application preserves the existing plugin-facing queue/library snapshots while the built-in QML views use native item models.

## Storage and models

- `library.sqlite` keeps a unique URL and display title per track, with an index for title ordering. Folder enumeration and library inserts/readback run off the application thread.
- `playlists.sqlite` keeps playlist identity, ordered track URLs/titles, and cached track counts. A transactional one-time migration imports the old QSettings playlists (including empty lists and duplicates). The original QSettings data is retained as a legacy backup; new edits are stored only in SQLite. Downgrading to a pre-migration build therefore does not expose new playlist edits.
- Selected playlists expose the complete logical row count while requesting indexed 128-row pages. The page cache holds at most 16 pages (2,048 rows). Queue and library still keep in-memory snapshots; full library paging is follow-up work.
- The library search uses a debounced, case-insensitive C++ proxy filter. It is not yet a database full-text search.
- Library imports report discovered/processed counts and permit cancellation before the transaction commit boundary. A blocked Android document provider may delay cancellation until its query returns. A cancelled import does not commit partial rows.

## Validation

The player-queue CTest covers 5,000-file directory scans, repeat-scan deduplication, a cancelled import, 10,000+ queue/playlist entries, legacy migration, reopened playlist storage, filtered models, and random access to a synthetic 100,000-row lazy model. Synthetic files are empty placeholders, not playback benchmarks.

Run device checks on low-end and recent Android hardware using real audio files:
- 400, 5,000 and 10,000 tracks; local storage, SD card and nested SAF trees.
- Select folders/files; restart the app; confirm permissions and labels remain valid.
- Play while scanning, search, rapidly scroll, move/remove/append tracks, and rotate the device.
- Compare elapsed scan time, peak RSS, UI frame times, CPU usage, and playback glitches with the previous release.
- Cancel a scan before commit and verify preexisting tracks are unchanged.

No real-device latency, RAM or battery targets have been verified yet. Remaining priorities: incremental filesystem reconciliation (including deleted/changed tracks), fully paged library storage, optional FTS5 with fallback, MediaStore integration, background metadata/artwork cache, configurable low-power rendering and Android lifecycle/background playback validation.
