# MP-07 · Expose authoritative playback state

Based on `6801403`. Implement the software state contract in [roadmap 1.4](ARCHITECTURE.md#L64-L66) as child 1.4.2.

1. Give Player sole ownership of the observable stopped, loading, playing, paused, buffering, failed and ended states. Expose the effective decoder source alongside queue identity and seekability. Preserve transport intent and existing shell APIs.
2. Project the host state to Android and Linux media controls. Test state notifications, playback progress, pause, natural end versus stop, failure and retry, focus and stale events using the existing transport and loopback fixtures.
3. Run affected regressions and the full local suite. Verify desktop and Android CI on the delivered revision. Document the host contract and record actual evidence outside this file. Keep physical Android acceptance and #67 open.
4. Follow RULES.md through verified reset on main and stop after MP-07.
