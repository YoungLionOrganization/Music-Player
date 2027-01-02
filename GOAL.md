# MP-29 · Preserve transport commands during deferred transition failure

Qualify roadmap 4.5.2.1 under 4.5.2 on f303def. Limit changes to desktop-reproducible failed handoffs and their regression coverage. Leave slow providers, other delayed callbacks and physical device checks open.

- Reproduce a manual transition to an unavailable file. When the preparation ends, a controller can synchronously pause, stop, clear the queue or select another entry. Publish a coherent selection and prevent the old fallback from reopening audio, overwriting a newer selection or advancing twice.
- Test Fade, Crossfade and Mix with generated audio. Verify entry identity, generation, command intent and actual progress or silence. Preserve ordinary manual failure, the automatic outgoing tail and explicit retry.
- Exercise the bundled shell and media controls with isolated software output and no corrective seeks. Run focused checks, full desktop CTest, documentation checks and exact-revision CI. Preserve evidence, reset and verify under RULES.md.
