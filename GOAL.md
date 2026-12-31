# MP-11 · Mark failed queue entries and support explicit recovery

Base `b9e4a3a`. Implement the software portion of [roadmap 1.7](ARCHITECTURE.md#L116-L120) for [#8](https://github.com/YoungLionOrganization/Music-Player/issues/8) and [#69](https://github.com/YoungLionOrganization/Music-Player/issues/69).

1. Keep the stop-on-failure policy for active local decoder errors. Preserve the failed selection and queue, stop repeat loops and leave recovery to Play, a row retry or explicit navigation. Keep speculative loads and network retry separate.
2. Mark only the failed occurrence in the lazy queue model and bundled shell. Follow that occurrence across queue edits, clear on successful playback or removal and never change a saved playlist or source file.
3. Test mixed and all-invalid queues, missing and corrupt files, repeat modes, duplicate URLs, a failed retry and repair at the same path. Exercise the bundled retry action, transport regressions and full local suite.
4. Document policy and actual evidence. Verify delivery and CI on main and follow RULES.md through a verified reset. Keep physical Android provider recovery open and stop after MP-11.
