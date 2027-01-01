# Large music collection performance

The application preserves existing plugin-facing queue/library snapshots on explicit request, while built-in QML views use native item models.

## Storage and models

- `library.sqlite` keeps a unique URL and display title per track, with an index for title ordering and WAL journal mode. Folder enumeration and database insertion/counting run on a worker-owned connection.
- `playlists.sqlite` keeps playlist identity, ordered track URLs/titles, and cached track counts. Transactional one-time migration imports the old QSettings playlists (including empty lists and duplicates). Original QSettings data remains a backup; new edits are stored only in SQLite. Downgrading to a pre-migration build does not expose new edits.
- Selected playlist and library models present the logical row count while requesting 128-row pages, with a 16-page LRU cache for each model (2,048 rows per cache). The library uses sorted SQL LIMIT/OFFSET pages; deep offsets and broad search counts can still cost time. Normal library browsing does not keep a complete snapshot. Legacy snapshot requests and playback queue construction still materialize their requested data.
- The queue model shares URL storage and builds titles and section keys on demand. Track actions use binary search on cumulative group ends in the published model. Empty links retain their place in the numbering. The bundled group dialog requests individual groups only while open. A structural edit may still copy the URL array, and persistence remains proportional to queue length.
- **Add files to queue** prepares multi-file selections on one worker. It shares the original lists until a write and checks cancellation between files. Memory for the prepared queue and occurrence and URL indexes scales with the combined row count. Concurrent edits can require another pass over the accepted rows. Android grant requests already submitted may finish after cancellation. Publication still updates shuffle on the GUI thread. Moves, removals and linked changes rebuild the indexes. Explicit snapshots and synchronous plugin calls retain their original cost model.
- At 256 tracks or groups, the first edit starts a 25 ms timer. Further edits share that deadline. One worker writes queue URLs, groups, selection and playback settings using its own QSettings instance. Edits during a write trigger one follow-up checkpoint. A playback-only change skips URL and group conversion, though the settings backend can still rewrite the file. A failed sync marks the queue for another attempt at the next checkpoint.
- Explicit saves, clearing the queue and lifecycle checkpoints can wait for storage. A slow settings backend can also delay other settings access. Small queues keep synchronous settings updates. Forced termination can lose recent edits. The version 1 queueCheckpoint value stores compact UTF-8 JSON rows with an index and offset. A position update reuses the encoded rows. Older readers still receive the four filtered settings keys, which increases storage cost. The player prefers the complete checkpoint on restart. File-based QSettings uses atomic replacement. Native backends have platform-specific durability guarantees.
- Debounced search uses an optional SQLite FTS5 trigram index for literal queries of at least three Unicode code points. The index is maintained by insert/update/delete triggers; if unsupported, search uses SQL substring matching (SQLite lower-case comparison is ASCII-only in the fallback). Initial index construction can incur one-time startup work. No SQL or FTS user syntax is accepted.
- Imports report discovered/processed counts and permit cancellation before transaction commit. A blocked Android document provider may delay cancellation until its query returns. Cancellation does not commit partial rows.

## Android discovery and low-power mode

- Add music > Find music on this device asks for audio permission on Android 13+ or legacy read storage permission on older supported Android versions, then queries MediaStore by storage volume on a worker. Permission denial leaves folder and file selection available. MediaStore discovers indexed audio, not every hidden/unindexed file. Cross-provider matching uses only an official MediaStore mapping where available. Distinct URIs without such a mapping remain separate. On decoder errors the player tries other stored URIs for that identity once each, retaining the original queue URL. An explicit retry starts a new attempt.
- Settings > Visualizers > Low-power mode is opt-in and persistent. It unloads live visualizers, displays static artwork, and suspends the player's visual analysis without changing audio output quality.

## Track information

The queue's Track information action opens one explicit selection. The dialog can stay on that selection while playback moves on. Opening another selection invalidates the previous request. Closing the dialog, stopping, clearing the queue or suspending the app releases the selection. A late result must match both the request generation and local media fingerprint. Provider URLs lack a reliable file fingerprint.

Only an explicit details request reads a matching UTF-8 `.lrc` beside a local audio file (128 KiB maximum, no symlinks). The dialog retains the plain lyrics and can follow bounded timed cues for the active selection. Genre and composer come from Qt when available. The details worker writes a bounded cover to the existing disk cache. The dialog disables the QML image cache and clears its text and image source on dismissal. One worker may finish after cancellation, with only the latest replacement URL waiting. Qt's decoder can retain its own buffers independently.

## Validation

The player-queue CTest covers 5,000-file directory scans, repeat-scan deduplication, a cancelled import, 10,000+ queue/playlist entries, legacy migration, reopened playlist storage, lazy queue labels, filtered paged models, and random access to a synthetic 100,000-row lazy model. Theme UI tests verify that low-power mode unloads/restores visualizers. Synthetic files are empty placeholders, not playback benchmarks.

Run `ctest --test-dir build -R '^queue-scale$' -V` to measure restore, group membership, individual reads, explicit group snapshots and a move during playback. The synthetic fixture repeats one six-second WAV in 12,000 independent groups. Compare the same build type and backend. The lookup timings exclude the structural edit and its save. See [roadmap 5.7](../ROADMAP.md#5-queue-identity-shuffle-and-transport-p0) for remaining work.

Run device checks on low-end and recent Android hardware using real audio:
- 400, 5,000 and 10,000 tracks; local storage, SD card, nested SAF trees and MediaStore.
- Verify both permission grant and denial, restart persistence, file names and removable storage.
- Play while scanning, search, rapidly scroll, move/remove/append tracks, and rotate the device.
- Compare elapsed scan time, peak RSS, UI frame times, CPU usage, and playback glitches with the previous release.
- Cancel a scan before commit and verify preexisting tracks remain unchanged.
- Compare low-power mode with each live visualizer, including background playback.

Hardware latency, memory and battery measurements remain pending. See MANUAL_TESTS.md for the device procedure.

## MP-02 local folder measurements (6.1, 6.5, 19)

Run `python3 tools/measure-library.py /path/to/PlayerQueueTest` on Linux. The test creates isolated empty MP3 placeholders, constructs Player, scans twice and checks both SQLite and model counts. Startup measures Player construction before the first import. The maximum interval between 10 ms GUI thread timer callbacks includes scan completion. RSS samples cover the whole process at roughly 25 ms intervals.

Debian 13 cloud, four CPUs, Qt 6.8.2, FFmpeg 7.1.5, Ninja default flags, offscreen, one process per size, one run per revision. Baseline b7ac0a2 and incremental writes 8af18af used the same fixture and sampling procedure.

| Tracks | Startup ms | Import ms | Unchanged rescan ms | Peak RSS KiB | Max gap import / rescan ms |
|---:|---:|---:|---:|---:|---:|
| 1,000 | 131 → 93 | 77 → 71 | 37 → 27 | 37,840 → 38,124 | 11 / 10 → 11 / 10 |
| 10,000 | 171 → 108 | 914 → 806 | 382 → 299 | 49,032 → 49,084 | 12 / 11 → 11 / 12 |
| 50,000 | 121 → 127 | 5,295 → 5,186 | 2,267 → 1,950 | 102,172 → 93,696 | 14 / 15 → 14 / 15 |

The repeat scan still enumerates the root. Matching source membership, file size and modification time now bypass track, membership and fingerprint writes. The regression guard rejects even attempted inserts on an unchanged root. Small timing changes can reflect filesystem cache and scheduling. These measurements exclude decoding, rendering and Android provider costs.

## Track information (24.1–24.6, 24.13)

The details dialog requests one record. Qt supplies available album artist, genre, composer, copyright, track number, codec, bitrate and artwork. Companion reads, lyric parsing and artwork scaling run in the existing bounded details worker. The dialog releases the payload on close. Opening another file supersedes the previous response.

For a local file `Song.wav`, an optional UTF-8 `Song.wav.younglion.json` companion can carry explicitly published fields. Example

```json
{"version":1,"disc":2,"origin":"AI export","generation":"Public mix","custom":{"Style":"Folk"}}
```

The version must be 1. Optional strings include origin, generation, composer, genre and copyright (512 characters each), plus lyrics. Disc is 1–999. Custom accepts up to 16 plain string pairs with keys up to 64 characters and values up to 512. Keep private prompts, account data and job records out of public fields. The reader ignores other keys and never infers a generator or edits audio. This local companion does not imply a Studio export format.

`Song.lrc` takes precedence over companion lyrics. Both files must be regular, non-symlink siblings up to 128 KiB. LRC accepts minute and two-digit second timestamps with optional tenths, hundredths or milliseconds, up to 16 tags per line and 2,048 cues. A signed offset in milliseconds is added to each cue. Out-of-range timestamps disable synchronization. The original text remains visible. Only the selected playing source drives the current line. Content providers do not imply sibling access.

## Watching one desktop folder (6.3)

Choose Add music → Watch a folder to scan and remember one local music root. Stop watching folder removes the subscription and preserves library rows. The existing Scan a folder command remains a one-time import. The watcher tracks up to 256 directories including the root, waits 350 ms for bursts to settle and queues changed subtrees while another import runs. Each subtree uses its original root membership. Reconciliation ignores unrelated subtrees. An inaccessible directory does not authorize deletion.

The application scans the saved root on startup when accessible. Filesystems without directory notifications, changes to file contents without a directory event, or trees exceeding the watch budget may need a manual scan. Symlink replacements are skipped. Watching is independent of Studio and does not modify audio or enqueue new files.

## Library browsing

Tracks searches the original library titles. Artists and Albums browse indexed local or provider summaries in label order and retain each track's URL. Searches in these views treat percent and underscore literally. Play a file or explicitly index local metadata to fill absent summaries. Browsing never requests artwork, lyrics or a decoder. Use the platform Find shortcut to focus library search.
