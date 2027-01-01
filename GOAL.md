# MP-23 · Recover queue checkpoints safely

Complete roadmap 5.8 on cefd0f6 and verify parent 5.0 against 5.1–5.7. Limit changes to queue persistence and restore. Keep wider credential handling (18.1), platform storage failures and physical Android qualification separate.

- Reproduce legacy queue exposure using synthetic URLs. Migrate unversioned settings to one versioned checkpoint for ordered URLs, groups, selection and offset. Preserve existing safe queue settings, independent preferences, duplicate identity semantics and bounded large writes.
- Keep URLs with user information, queries or fragments out of queue storage while retaining them in the live session. Never transfer their offsets to another row. Preserve ordinary stream URLs.
- Test a process interrupted during a write and fresh-process recovery of the last committed state. Exercise incompatible, malformed, empty, filtered and cleared state without autoplay or stale selection. Prove recovery of valid linked groups and offsets.
- Run focused and full desktop regressions, bundled UI and manual and automatic MPRIS checks with software output, documentation checks and exact-revision CI. Preserve evidence and verify the reset under RULES.md.
