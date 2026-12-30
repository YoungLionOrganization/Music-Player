# MP-05 · Keep the playback session through shell changes

Selected from [roadmap 1.1 and 1.2](ROADMAP.md#1-playback-continuity-and-host-ownership-p0) at `4bda35c`. Follow the [host playback contract](ARCHITECTURE.md#L44-L56). Limit changes to shell loading and recovery, the associated playback regression and its evidence.

1. Use the real application window, host Player, registry and Compact shell with a generated reference tone and a duplicate queue occurrence. Check nonzero decoded audio and advancing position before and after switching. Compare source, queue order, occurrence, transport intent, master and output gain and user choices.
2. Exercise an unavailable entry and failed object creation after registration. Recover to the bundled visual shell without replacing the playback session. Reject a nonvisual root and ensure an older deferred recovery cannot override a newer successful choice. Preserve paused playback too.
3. Add a CTest regression, verify the failure before the fix, then repeat the test and run the full suite. Record observed results and limits outside this file. Keep device qualification separate from decoded PCM.
4. Deliver on main, verify relevant CI, then follow RULES.md for the isolated reset and its CI. Stop after MP-05.
