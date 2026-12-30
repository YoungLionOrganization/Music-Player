# MP-04 · Reliable Studio publication in Windows queue tests

Active assignment from the owner-authorized roadmap sequence, based on `cd3ca74`. Focus on [roadmap 20.2](ROADMAP.md#20-cross-platform-ci-and-installation-qualification-p0) and the [CI contract](ARCHITECTURE.md#L928-L930). Preserve the existing [Studio watch contract](ARCHITECTURE.md#L474-L478) and live queue behavior.

## Acceptance

1. Inspect the original [CI 311 failure](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49031720587/job/150817037061) and the [Windows x64 recurrence](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52621720305/job/162837660702). Distinguish a failed fixture write from a missed import.
2. Reproduce the publication failure with a regression test. Exercise transient replacement failure and successful atomic publication. Stop retrying immediately on success and report any final write failure. Keep the original timeout bounds and assertions for the smart playlist, live groups, current track and persisted queue.
3. Verify with repeated player-queue runs and the full test suite. Run the complete CI matrix, including Windows x64, on the implementation revision. Keep unrelated work and all hardware evidence intact. Record revisions, fixtures, commands and results outside this file in the roadmap or commit history.
4. Follow RULES.md for delivery, CI, reset and verification. Complete only MP-04 in this invocation. The next scheduled invocation may select the next actionable roadmap item once closure is verified.
