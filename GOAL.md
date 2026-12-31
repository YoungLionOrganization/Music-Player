# MP-09 · Correct unsafe local MP3 timelines

Base `9622104`. Implement the local file portion of [roadmap 1.5.2](ARCHITECTURE.md#L92-L94) for [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71).

1. Check the selected local MP3 off the GUI thread with bounded, cancellable work. Count complete audio frames without decoding the library or modifying sources. Ignore stale results. Preserve the backend path for indexed, constant-rate, invalid and unsupported inputs.
2. Expose verified duration to existing controls. When a headerless variable-rate file has a materially wrong backend estimate, prevent unsafe seeks, saved offsets and early automatic transitions while allowing sequential playback.
3. Reproduce the 25-second #71 case, compare duration to decoded PCM within 100 ms, and exercise an underestimate, pause, resume, restore, selection changes and ordinary indexed and constant-rate tracks. Run targeted tests and the full local suite.
4. Record evidence, verify delivery and CI, then follow RULES.md through a verified reset and stop. Keep provider URIs, physical Android seek accuracy and #67 open. Do not claim general MP3 seek accuracy.
