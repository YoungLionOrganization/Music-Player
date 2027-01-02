# MP-27 · Keep automatic and manual transition preferences independent

Qualify desktop roadmap 4.6.2.1 under 4.6.2 on 0d45960. Leave physical Android provider qualification (#77) open.

- Reproduce the effect of changing the other transition switch during a pending Fade or an active overlap. Preserve the requested handoff, current entry, decoder position and gains. Complete once and retire the inactive deck. Disabling the relevant switch must still cancel its effect.
- Verify independent mode, duration and switch persistence across player restarts. Check direct advance with disabled transitions, short local recordings and a loopback stream.
- Test both automatic and manual transport with the bundled shell and media controls. Measure progression, identity and software output using generated tones without corrective seeks. Keep physical listening checks separate.
- Run focused regressions, full desktop CTest, documentation checks and exact-revision CI. Preserve evidence, reset and verify under RULES.md.
