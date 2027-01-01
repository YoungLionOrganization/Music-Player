# MP-20 · Index large queue groups and load visible labels on demand

Implement roadmap 5.7.1 on top of 29ac43d. Separate the remaining background queue construction and persistence work under 5.7. Keep physical device checks open.

- Reproduce the cost of group permission scans and full group snapshots. Measure a synthetic 12,000-row grouped queue before and after the change. Verify indexed membership including empty links, duplicate URLs and moves.
- Let the bundled queue and group manager read counts and individual groups without materializing either compatibility snapshot. Keep group names, counts, linkage, actions and translations current even when the group count stays the same. Preserve explicit queue and queueGroups snapshots for plugins.
- Test lazy labels, deep access, invalid rows, selection identity and decoded playback across edits. Exercise the bundled UI and desktop media controls, measure software output and run full local CTest and documentation checks.
- Record measured results and platform gaps outside this file. Verify delivery and reset on main with remote CI under RULES.md.
