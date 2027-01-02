# YoungLion Music Player — Granular Delivery Roadmap

Audit baseline: `04070e30f856d17693da39ce4051f35c0760b0d2` (2026-12-13). [Architecture](ARCHITECTURE.md), [agent contract](AGENT.md), [agent workflow](AGENTS.md). v0.3.0 is published, not a new release authorization. The historical audit mapped 60 issues. See the updated issue table and MP-02 evidence below.

## Rules for agents and maintainers

- Read [the shared architecture preamble](ARCHITECTURE.md#L1-L43) once, then only selected leaf, ancestors, prerequisites and relevant source/tests from the same revision. Parent ranges cover parent text only.
- Permanent hierarchical IDs; add children without renumbering. `[x]` means only the named narrow documentary/configuration/historical evidence, not a current runtime pass. `[ ]` means pending, unverified or planned, not necessarily unimplemented.
- Reproduce old issues against current source, especially library/Android/routing changes already present. Record exact SHA, path, test/fixture, environment, command, expected/actual and gaps; check parent only after all children pass. Reopen contradicted evidence.
- After architecture edits run `python3 tools/sync_roadmap_refs.py` and `python3 tools/sync_roadmap_refs.py --check`. Commit coupled docs and references in English Atomic & Incremental Conventional Commits. No automatic issue closure or publication.
- Physical audio, device/TV, emulator, fixture, build, installed package and signed release evidence are separate. Keep playback intact, user data safe and plugin trust explicit.

## Proposed delivery order

| Gate | Briefs | Exit condition |
| --- | --- | --- |
| Playback and current CI | 1, 3–5, 20 | System routing, transition artifact reproduction, stable queue, Android controls and Windows x64 CTest root cause |
| Library and integration | 6–9, 19, 24 | Transactional and cancellable scale, rich track metadata/artwork/lyrics, source reconciliation, Studio integration and real-device resource evidence |
| Visualization and native UX | 10–14 | Analysis isolated, low-power and visualizer budgets, media controls, mobile/TV navigation, localization and accessibility |
| Trusted extension ecosystem | 2, 15–18 | Compatibility, activation/rollback, signed freshness, server validation and privacy; critical safety may proceed immediately |
| Distribution and future | 20–23, 24.10/24.12 | Exact release artifacts and channel qualification, owner-approved next scope; opt-in LAN discovery, pairing, rich metadata sharing and linked sync only after library/trust prerequisites |

Dependencies: 1/5 before 4 and platform transport; 6/7 before 8/9; 10 before 11; 2/15 before 16; 16/17/18 before catalog publication; 20 before 21. 19/22 apply throughout; 6–9/18/19 before 23; 6/7/9/14/18/19 before 24, with strict metadata lifetime 24.13 applied from the first local metadata implementation and 23 transport/grants/reconciliation before 24.10. Relevant platform qualification before declaring Local Link/metadata support. Preserve specialized docs and legacy snapshot/API compatibility.

## Verification plan

### 1. Playback continuity and host ownership (P0)

- [ ] 1.0 Playback continuity and host ownership — [Architecture L44–L48](ARCHITECTURE.md#L44-L48)
  - [x] 1.1 Switch shells during reference-tone playback — [MP-05 evidence](#mp-05-shell-playback) — [Architecture L50–L52](ARCHITECTURE.md#L50-L52)
  - [x] 1.2 Recover from failed shell initialization — [MP-05 evidence](#mp-05-shell-playback) — [Architecture L54–L56](ARCHITECTURE.md#L54-L56)
  - [x] 1.3 Document current host contract — baseline: docs/plugin-sdk.md — [Architecture L58–L62](ARCHITECTURE.md#L58-L62)
  - [ ] 1.4 Define authoritative playback state — [Architecture L64–L66](ARCHITECTURE.md#L64-L66)
    - [ ] 1.4.1 Bound startup and stalled playback — [Architecture L68–L70](ARCHITECTURE.md#L68-L70)
      - [x] 1.4.1.1 Enforce the playback inactivity deadline — [MP-06 evidence](#mp-06-playback-inactivity) — [Architecture L72–L74](ARCHITECTURE.md#L72-L74)
      - [ ] 1.4.1.2 Verify startup and recovery on physical Android — [#67](https://github.com/YoungLionOrganization/Music-Player/issues/67) — [Procedure](MANUAL_TESTS.md) — [Architecture L76–L78](ARCHITECTURE.md#L76-L78)
    - [x] 1.4.2 Expose authoritative session state — [MP-07 evidence](#mp-07-playback-state) — [Architecture L80–L82](ARCHITECTURE.md#L80-L82)
  - [ ] 1.5 Qualify local audio formats and backend — [Architecture L84–L86](ARCHITECTURE.md#L84-L86)
    - [x] 1.5.1 Verify local formats on Linux with Qt FFmpeg — [MP-08 evidence](#mp-08-local-audio-formats) — [Architecture L88–L90](ARCHITECTURE.md#L88-L90)
    - [ ] 1.5.2 Handle estimated MP3 durations — [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71) — [Architecture L92–L94](ARCHITECTURE.md#L92-L94)
      - [x] 1.5.2.1 Verify selected local MP3 duration — [MP-09 evidence](#mp-09-local-mp3-duration) — [Architecture L96–L98](ARCHITECTURE.md#L96-L98)
      - [ ] 1.5.2.2 Qualify Android MP3 sources and seek landing — [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71) — [Architecture L100–L102](ARCHITECTURE.md#L100-L102)
  - [ ] 1.6 Preserve session restoration — [Architecture L104–L106](ARCHITECTURE.md#L104-L106)
    - [x] 1.6.1 Restore the local session without autoplay — [MP-10 evidence](#mp-10-local-session-restoration) — [Architecture L108–L110](ARCHITECTURE.md#L108-L110)
    - [ ] 1.6.2 Verify Android provider restoration — [#68](https://github.com/YoungLionOrganization/Music-Player/issues/68) — [Procedure](MANUAL_TESTS.md) — [Architecture L112–L114](ARCHITECTURE.md#L112-L114)
  - [ ] 1.7 Handle corrupted queue entries — [#8](https://github.com/YoungLionOrganization/Music-Player/issues/8) — [Architecture L116–L120](ARCHITECTURE.md#L116-L120)
    - [x] 1.7.1 Stop on local decoder failure and retry by occurrence — [MP-11 evidence](#mp-11-queue-failure-recovery) — [Architecture L122–L124](ARCHITECTURE.md#L122-L124)
    - [ ] 1.7.2 Verify Android provider recovery — [#69](https://github.com/YoungLionOrganization/Music-Player/issues/69) — [Procedure](MANUAL_TESTS.md) — [Architecture L126–L128](ARCHITECTURE.md#L126-L128)
  - [ ] 1.8 Recover interrupted HTTP(S) streams — [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) — [Architecture L130–L134](ARCHITECTURE.md#L130-L134)
    - [x] 1.8.1 Recover HTTP streams in the host — [MP-12 evidence](#mp-12-http-stream-recovery) — [Architecture L136–L138](ARCHITECTURE.md#L136-L138)
    - [ ] 1.8.2 Verify device playback across HTTPS interruptions — [Procedure](MANUAL_TESTS.md) — [Architecture L140–L142](ARCHITECTURE.md#L140-L142)
  - [ ] 1.9 Qualify playback speed — [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) — [Architecture L144–L148](ARCHITECTURE.md#L144-L148)
    - [x] 1.9.1 Synchronize recording speed across decks and media controls — [MP-13 evidence](#mp-13-playback-speed) — [Architecture L150–L152](ARCHITECTURE.md#L150-L152)
    - [ ] 1.9.2 Verify Android playback speed on devices — [Procedure](MANUAL_TESTS.md) — [Architecture L154–L156](ARCHITECTURE.md#L154-L156)

### 2. Extension lifecycle and host registry (P0)

- [ ] 2.0 Extension lifecycle and host registry — [Architecture L158–L162](ARCHITECTURE.md#L158-L162)
  - [ ] 2.1 Register disable and remove fixture contributions — [Architecture L164–L166](ARCHITECTURE.md#L164-L166)
  - [ ] 2.2 Reject duplicate IDs and unsafe paths — [Architecture L168–L170](ARCHITECTURE.md#L168-L170)
  - [ ] 2.3 Persist independent enable/disable state — [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) — [Architecture L172–L176](ARCHITECTURE.md#L172-L176)
  - [ ] 2.4 Resolve dependencies and version constraints — [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) — [Architecture L178–L182](ARCHITECTURE.md#L178-L182)
  - [ ] 2.5 Validate staged runtime initialization — [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) — [Architecture L184–L188](ARCHITECTURE.md#L184-L188)
  - [ ] 2.6 Implement safe native unload and uninstall — [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) — [Architecture L190–L194](ARCHITECTURE.md#L190-L194)
  - [ ] 2.7 Collect unreferenced plugin packages — [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) — [Architecture L196–L200](ARCHITECTURE.md#L196-L200)
  - [ ] 2.8 Define least-privilege trust model — [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) — [Architecture L202–L206](ARCHITECTURE.md#L202-L206)
  - [ ] 2.9 Evaluate crash-isolated extension host — [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) — [Architecture L208–L212](ARCHITECTURE.md#L208-L212)
  - [ ] 2.10 Qualify safe mode — [Architecture L214–L216](ARCHITECTURE.md#L214-L216)

### 3. Android controls and media session (P0)

- [ ] 3.0 Android controls and media session — [Architecture L218–L222](ARCHITECTURE.md#L218-L222)
  - [ ] 3.1 Compare provider metadata and system controls — [Architecture L224–L228](ARCHITECTURE.md#L224-L228)
  - [ ] 3.2 Cancel scan while audio decodes — [Architecture L230–L232](ARCHITECTURE.md#L230-L232)
  - [ ] 3.3 Recover transient audio focus — [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — [Architecture L234–L238](ARCHITECTURE.md#L234-L238)
  - [ ] 3.4 Pause when external route disconnects — [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — [Architecture L240–L244](ARCHITECTURE.md#L240-L244)
  - [ ] 3.5 Handle foreground service start failures — [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — [Architecture L246–L250](ARCHITECTURE.md#L246-L250)
  - [ ] 3.6 Recover persisted URI grants — [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — [Architecture L252–L258](ARCHITECTURE.md#L252-L258)
  - [ ] 3.7 Qualify media-session timing — [Architecture L260–L262](ARCHITECTURE.md#L260-L262)
  - [ ] 3.8 Qualify Android lifecycle — [Architecture L264–L266](ARCHITECTURE.md#L264-L266)
  - [ ] 3.9 Validate Android launcher icon — [Architecture L268–L270](ARCHITECTURE.md#L268-L270)
  - [ ] 3.10 Qualify storage and runtime permissions — [Architecture L272–L274](ARCHITECTURE.md#L272-L274)

### 4. Audio routing, transitions and signal integrity (P0)

- [ ] 4.0 Audio routing, transitions and signal integrity — [Architecture L276–L280](ARCHITECTURE.md#L276-L280)
  - [ ] 4.1 Verify output-device switching and hot plug — [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — [Architecture L282–L286](ARCHITECTURE.md#L282-L286)
    - [x] 4.1.1 Verify Linux PulseAudio routing — [MP-24 evidence](#mp-24-linux-output-routing) — [Architecture L288–L290](ARCHITECTURE.md#L288-L290)
    - [ ] 4.1.2 Qualify physical and native routing — [Architecture L292–L294](ARCHITECTURE.md#L292-L294)
  - [ ] 4.2 Diagnose audible transition artifacts — [Architecture L296–L298](ARCHITECTURE.md#L296-L298)
  - [ ] 4.3 Validate gain and headroom envelope — [Architecture L300–L302](ARCHITECTURE.md#L300-L302)
    - [x] 4.3.1 Bound gain changes when replacing or cancelling transitions — [MP-25 evidence](#mp-25-interrupted-transition-gains) — [#89](https://github.com/YoungLionOrganization/Music-Player/issues/89) — [Architecture L304–L306](ARCHITECTURE.md#L304-L306)
    - [ ] 4.3.2 Measure interrupted transitions on hardware — [Architecture L308–L310](ARCHITECTURE.md#L308-L310)
  - [ ] 4.4 Implement compatible true gapless playback — [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — [Architecture L312–L318](ARCHITECTURE.md#L312-L318)
  - [ ] 4.5 Guard dual-deck state transitions — [Architecture L320–L322](ARCHITECTURE.md#L320-L322)
    - [x] 4.5.1 Protect playback from unusable local preloads — [MP-28 evidence](#mp-28-unusable-local-preloads) — [#87](https://github.com/YoungLionOrganization/Music-Player/issues/87) — [Architecture L324–L326](ARCHITECTURE.md#L324-L326)
    - [ ] 4.5.2 Guard delayed deck callbacks — [Architecture L328–L330](ARCHITECTURE.md#L328-L330)
      - [x] 4.5.2.1 Honor transport commands during deferred handoff failure — [MP-29 evidence](#mp-29-deferred-handoff-commands) — [Architecture L332–L334](ARCHITECTURE.md#L332-L334)
      - [ ] 4.5.2.2 Qualify delayed starts, ends and route changes — [Architecture L336–L338](ARCHITECTURE.md#L336-L338)
        - [x] 4.5.2.2.1 Preserve navigation at early overlap end — [MP-30 evidence](#mp-30-early-overlap-end) — [Architecture L340–L342](ARCHITECTURE.md#L340-L342)
        - [ ] 4.5.2.2.2 Verify delayed callbacks across deck reuse and routing — [Architecture L344–L346](ARCHITECTURE.md#L344-L346)
        - [x] 4.5.2.2.3 Replace a pending manual transition safely — [MP-31 evidence](#mp-31-rapid-skips-and-deck-reuse) — [Architecture L348–L350](ARCHITECTURE.md#L348-L350)
        - [x] 4.5.2.2.4 Preserve replay at early overlap end — [MP-33 evidence](#mp-33-replay-at-early-overlap-end) — [Architecture L352–L354](ARCHITECTURE.md#L352-L354)
        - [x] 4.5.2.2.5 Preserve the outgoing selection after a failed skip — [MP-35 evidence](#mp-35-reselect-the-outgoing-track-after-a-failed-skip) — [Architecture L356–L358](ARCHITECTURE.md#L356-L358)
        - [x] 4.5.2.2.6 Follow a moved entry after a failed manual skip — [MP-36 evidence](#mp-36-queue-edits-during-manual-fallback) — [Architecture L360–L362](ARCHITECTURE.md#L360-L362)
  - [ ] 4.6 Qualify automatic/manual transition settings — [Architecture L364–L366](ARCHITECTURE.md#L364-L366)
    - [x] 4.6.1 Recheck automatic transitions after queue edits — [MP-26 evidence](#mp-26-automatic-transitions-after-queue-edits) — [#91](https://github.com/YoungLionOrganization/Music-Player/issues/91) — [Architecture L368–L370](ARCHITECTURE.md#L368-L370)
    - [ ] 4.6.2 Qualify independent transition preferences and fallback — [#77](https://github.com/YoungLionOrganization/Music-Player/issues/77) — [Architecture L372–L374](ARCHITECTURE.md#L372-L374)
      - [x] 4.6.2.1 Keep desktop transition preferences independent — [MP-27 evidence](#mp-27-independent-transition-preferences) — [Architecture L376–L378](ARCHITECTURE.md#L376-L378)
      - [ ] 4.6.2.2 Qualify Android provider transitions — [#77](https://github.com/YoungLionOrganization/Music-Player/issues/77) — [Architecture L380–L382](ARCHITECTURE.md#L380-L382)
  - [ ] 4.7 Validate volume and device recovery — [Architecture L384–L386](ARCHITECTURE.md#L384-L386)
    - [x] 4.7.1 Persist mute and restore master volume — [MP-32 evidence](#mp-32-persistent-mute) — [Architecture L388–L390](ARCHITECTURE.md#L388-L390)
    - [ ] 4.7.2 Verify volume recovery on physical devices — [Architecture L392–L394](ARCHITECTURE.md#L392-L394)
  - [ ] 4.8 Establish audio quality regression — [Architecture L396–L398](ARCHITECTURE.md#L396-L398)
    - [x] 4.8.1 Verify steady stereo output on Linux — [MP-34 evidence](#mp-34-stereo-output-regression) — [Architecture L400–L402](ARCHITECTURE.md#L400-L402)
    - [ ] 4.8.2 Qualify transition boundaries and physical output — [Architecture L404–L406](ARCHITECTURE.md#L404-L406)

### 5. Queue identity, shuffle and transport (P0)

- [x] 5.0 Queue identity, shuffle and transport — [MP-23 evidence](#mp-23-queue-checkpoint-recovery) — [Architecture L408–L412](ARCHITECTURE.md#L408-L412)
  - [x] 5.1 Use a stable shuffle bag — [MP-14 evidence](#mp-14-shuffle-cycles) — [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — [Architecture L414–L420](ARCHITECTURE.md#L414-L420)
  - [x] 5.2 Track actual shuffle playback history — [MP-15 evidence](#mp-15-shuffle-history) — [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — [Architecture L422–L426](ARCHITECTURE.md#L422-L426)
  - [x] 5.3 Define stable queue-entry identity — [MP-16 evidence](#mp-16-queue-identity) — [Architecture L428–L430](ARCHITECTURE.md#L428-L430)
  - [x] 5.4 Qualify grouped queue operations — [MP-17 evidence](#mp-17-grouped-queue-edits) — [Architecture L432–L434](ARCHITECTURE.md#L432-L434)
  - [x] 5.5 Validate clear queue contract — [MP-18 evidence](#mp-18-clear-queue) — [Architecture L436–L438](ARCHITECTURE.md#L436-L438)
  - [x] 5.6 Qualify repeat, next, previous and seek — [MP-19 evidence](#mp-19-playback-navigation) — [Architecture L440–L442](ARCHITECTURE.md#L440-L442)
  - [x] 5.7 Avoid large queue construction stalls — [MP-22 evidence](#mp-22-queue-persistence) — [Architecture L444–L446](ARCHITECTURE.md#L444-L446)
    - [x] 5.7.1 Index queue groups and load visible labels on demand — [MP-20 evidence](#mp-20-queue-group-access) — [Architecture L448–L450](ARCHITECTURE.md#L448-L450)
    - [x] 5.7.2 Bound large queue construction — [MP-21 evidence](#mp-21-queue-construction) — [Architecture L452–L454](ARCHITECTURE.md#L452-L454)
    - [x] 5.7.3 Bound large queue persistence — [MP-22 evidence](#mp-22-queue-persistence) — [Architecture L456–L458](ARCHITECTURE.md#L456-L458)
  - [x] 5.8 Persist queue and recover interrupted writes — [MP-23 evidence](#mp-23-queue-checkpoint-recovery) — [Architecture L460–L462](ARCHITECTURE.md#L460-L462)

### 6. Library import, provenance and reconciliation (P0)

- [ ] 6.0 Library import, provenance and reconciliation — [Architecture L464–L468](ARCHITECTURE.md#L464-L468)
  - [ ] 6.1 Qualify background database writes — [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — [Architecture L470–L474](ARCHITECTURE.md#L470-L474)
    - [ ] 6.1.1 Decouple transport from metadata persistence — [Architecture L476–L478](ARCHITECTURE.md#L476-L478)
  - [ ] 6.2 Detect missing and moved tracks — [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — [Architecture L480–L484](ARCHITECTURE.md#L480-L484)
  - [ ] 6.3 Monitor registered roots incrementally — [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — [Architecture L486–L492](ARCHITECTURE.md#L486-L492)
  - [ ] 6.4 Validate cancellation and progress — [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — [Architecture L494–L498](ARCHITECTURE.md#L494-L498)
  - [ ] 6.5 Qualify filesystem source reconciliation — [Architecture L500–L502](ARCHITECTURE.md#L500-L502)
  - [ ] 6.6 Qualify MediaStore and SAF import — [Architecture L504–L508](ARCHITECTURE.md#L504-L508)
  - [ ] 6.7 Improve cross-provider deduplication — [Architecture L510–L514](ARCHITECTURE.md#L510-L514)
  - [ ] 6.8 Preserve import isolation — [Architecture L516–L518](ARCHITECTURE.md#L516-L518)
  - [x] 6.9 Document existing import architecture — baseline: docs/library-performance.md; docs/android-device-profiling.md — [Architecture L520–L524](ARCHITECTURE.md#L520-L524)

### 7. Metadata, artwork and scalable storage (P0)

- [ ] 7.0 Metadata, artwork and scalable storage — [Architecture L526–L530](ARCHITECTURE.md#L526-L530)
  - [ ] 7.1 Complete rich background metadata — [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — [Architecture L532–L536](ARCHITECTURE.md#L532-L536)
  - [ ] 7.2 Qualify paged library model — [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — [Architecture L538–L544](ARCHITECTURE.md#L538-L544)
  - [ ] 7.3 Surface SQLite initialization errors — [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — [Architecture L546–L550](ARCHITECTURE.md#L546-L550)
  - [ ] 7.4 Validate artwork cache budget — [Architecture L552–L554](ARCHITECTURE.md#L552-L554)
  - [ ] 7.5 Qualify background metadata index — [Architecture L556–L558](ARCHITECTURE.md#L556-L558)
  - [ ] 7.6 Optimize index/search startup — [Architecture L560–L562](ARCHITECTURE.md#L560-L562)
  - [ ] 7.7 Retain reliable tags across sources — [Architecture L564–L566](ARCHITECTURE.md#L564-L566)
  - [ ] 7.8 Qualify storage durability and ownership — [Architecture L568–L570](ARCHITECTURE.md#L568-L570)
  - [x] 7.9 Document source-level cache limits — baseline: src/ArtworkCache.h — [Architecture L572–L576](ARCHITECTURE.md#L572-L576)

### 8. Playlists and durable user data (P0)

- [ ] 8.0 Playlists and durable user data — [Architecture L578–L582](ARCHITECTURE.md#L578-L582)
  - [ ] 8.1 Qualify transactional playlist migration — [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — [Architecture L584–L588](ARCHITECTURE.md#L584-L588)
  - [ ] 8.2 Qualify playlist CRUD and ordering — [Architecture L590–L592](ARCHITECTURE.md#L590-L592)
  - [ ] 8.3 Preserve active queue snapshot — [Architecture L594–L596](ARCHITECTURE.md#L594-L596)
  - [ ] 8.4 Qualify folder playlist creation — [Architecture L598–L600](ARCHITECTURE.md#L598-L600)
  - [ ] 8.5 Validate M3U/M3U8/PLS import and export — [Architecture L602–L604](ARCHITECTURE.md#L602-L604)
  - [ ] 8.6 Qualify Android playlist provider access — [Architecture L606–L608](ARCHITECTURE.md#L606-L608)
  - [ ] 8.7 Recover user state and backups — [Architecture L610–L612](ARCHITECTURE.md#L610-L612)

### 9. Resonance Studio integration (P0)

- [ ] 9.0 Resonance Studio integration — [Architecture L614–L618](ARCHITECTURE.md#L614-L618)
  - [x] 9.1 Document current local integration — baseline: docs/resonance-integration.md — [Architecture L620–L624](ARCHITECTURE.md#L620-L624)
  - [ ] 9.2 Qualify discovery across OS and package layouts — [Architecture L626–L628](ARCHITECTURE.md#L626-L628)
  - [ ] 9.3 Validate completed manifest import — [Architecture L630–L632](ARCHITECTURE.md#L630-L632)
  - [ ] 9.4 Qualify watcher and import coalescing — [Architecture L634–L638](ARCHITECTURE.md#L634-L638)
  - [ ] 9.5 Preserve smart playlist identity and membership — [Architecture L640–L642](ARCHITECTURE.md#L640-L642)
  - [ ] 9.6 Prevent duplicate audio and metadata loss — [Architecture L644–L646](ARCHITECTURE.md#L644-L646)
  - [ ] 9.7 Qualify Flatpak and Snap shared access — [Architecture L648–L650](ARCHITECTURE.md#L648-L650)
  - [ ] 9.8 Design optional mobile export bridge — [Architecture L652–L654](ARCHITECTURE.md#L652-L654)

### 10. Decoded audio analysis pipeline (P0)

- [ ] 10.0 Decoded audio analysis pipeline — [Architecture L656–L660](ARCHITECTURE.md#L656-L660)
  - [ ] 10.1 Move analysis into bounded worker — [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — [Architecture L662–L666](ARCHITECTURE.md#L662-L666)
  - [ ] 10.2 Suspend unused analysis — [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — [Architecture L668–L672](ARCHITECTURE.md#L668-L672)
  - [ ] 10.3 Reuse per-buffer allocations — [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — [Architecture L674–L680](ARCHITECTURE.md#L674-L680)
  - [ ] 10.4 Validate waveform and scope mathematics — [Architecture L682–L684](ARCHITECTURE.md#L682-L684)
  - [ ] 10.5 Validate spectrum and spectrogram — [Architecture L686–L688](ARCHITECTURE.md#L686-L688)
  - [ ] 10.6 Validate stereo and vectorscope — [Architecture L690–L692](ARCHITECTURE.md#L690-L692)
  - [ ] 10.7 Keep analysis capability contract stable — [Architecture L694–L696](ARCHITECTURE.md#L694-L696)
  - [ ] 10.8 Qualify numerical tests with real decode — [Architecture L698–L700](ARCHITECTURE.md#L698-L700)

### 11. Visualizer rendering and adaptive resource policy (P1)

- [ ] 11.0 Visualizer rendering and adaptive resource policy — [Architecture L702–L706](ARCHITECTURE.md#L702-L706)
  - [ ] 11.1 Benchmark visualizer performance — [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — [Architecture L708–L712](ARCHITECTURE.md#L708-L712)
  - [ ] 11.2 Evaluate optional GPU renderer — [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — [Architecture L714–L718](ARCHITECTURE.md#L714-L718)
  - [ ] 11.3 Qualify six built-in visualizers — [Architecture L720–L722](ARCHITECTURE.md#L720-L722)
  - [ ] 11.4 Qualify visual smoothing and transitions — [Architecture L724–L726](ARCHITECTURE.md#L724-L726)
  - [ ] 11.5 Optimize Nebula geometry and particles — [Architecture L728–L730](ARCHITECTURE.md#L728-L730)
  - [ ] 11.6 Verify mobile frame and energy budget — [Architecture L732–L734](ARCHITECTURE.md#L732-L734)
  - [ ] 11.7 Implement adaptive resource lifetime — [Architecture L736–L738](ARCHITECTURE.md#L736-L738)
  - [ ] 11.8 Qualify low-power mode — [Architecture L740–L742](ARCHITECTURE.md#L740-L742)

### 12. Native media controls and desktop integration (P1)

- [ ] 12.0 Native media controls and desktop integration — [Architecture L744–L748](ARCHITECTURE.md#L744-L748)
  - [ ] 12.1 Use stable unique MPRIS track IDs — [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — [Architecture L750–L754](ARCHITECTURE.md#L750-L754)
  - [ ] 12.2 Emit MPRIS Seeked correctly — [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — [Architecture L756–L760](ARCHITECTURE.md#L756-L760)
  - [ ] 12.3 Integrate Windows SMTC — [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — [Architecture L762–L766](ARCHITECTURE.md#L762-L766)
  - [ ] 12.4 Register Linux audio file associations — [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — [Architecture L768–L772](ARCHITECTURE.md#L768-L772)
  - [ ] 12.5 Qualify Plasma controls — [Architecture L774–L776](ARCHITECTURE.md#L774-L776)
  - [ ] 12.6 Evaluate macOS system media controls — [Architecture L778–L780](ARCHITECTURE.md#L778-L780)
  - [ ] 12.7 Qualify media action consistency — [Architecture L782–L784](ARCHITECTURE.md#L782-L784)

### 13. Android TV, mobile and device qualification (P1)

- [ ] 13.0 Android TV, mobile and device qualification — [Architecture L786–L790](ARCHITECTURE.md#L786-L790)
  - [ ] 13.1 Complete TV D-pad focus path — [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — [Architecture L792–L796](ARCHITECTURE.md#L792-L796)
  - [ ] 13.2 Qualify touch and rotation — [Architecture L798–L800](ARCHITECTURE.md#L798-L800)
  - [ ] 13.3 Measure physical Android library scale — [Architecture L802–L804](ARCHITECTURE.md#L802-L804)
  - [ ] 13.4 Qualify Android background battery behavior — [Architecture L806–L808](ARCHITECTURE.md#L806-L808)
  - [ ] 13.5 Validate supported Android ABI/API matrix — [Architecture L810–L812](ARCHITECTURE.md#L810-L812)
  - [ ] 13.6 Preserve Android profile evidence — [Architecture L814–L816](ARCHITECTURE.md#L814-L816)
  - [ ] 13.7 Define store-safe plugin policy — [Architecture L818–L820](ARCHITECTURE.md#L818-L820)

### 14. QML UI, theming and accessibility (P1)

- [ ] 14.0 QML UI, theming and accessibility — [Architecture L822–L826](ARCHITECTURE.md#L822-L826)
  - [ ] 14.1 Complete runtime localization pipeline — [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — [Architecture L828–L832](ARCHITECTURE.md#L828-L832)
  - [ ] 14.2 Automate accessibility and keyboard coverage — [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — [Architecture L834–L838](ARCHITECTURE.md#L834-L838)
  - [ ] 14.3 Repair track overflow menus — [Architecture L840–L842](ARCHITECTURE.md#L840-L842)
  - [ ] 14.4 Qualify visualizer-first responsive layout — [Architecture L844–L846](ARCHITECTURE.md#L844-L846)
  - [ ] 14.5 Qualify complete theme palette — [Architecture L848–L850](ARCHITECTURE.md#L848-L850)
  - [ ] 14.6 Improve settings organization — [Architecture L852–L854](ARCHITECTURE.md#L852-L854)
  - [ ] 14.7 Qualify failure and empty/loading states — [Architecture L856–L858](ARCHITECTURE.md#L856-L858)
  - [ ] 14.8 Preserve UI contract for extensions — [Architecture L860–L862](ARCHITECTURE.md#L860-L862)

### 15. Plugin SDK contracts and compatibility (P0)

- [ ] 15.0 Plugin SDK contracts and compatibility — [Architecture L864–L868](ARCHITECTURE.md#L864-L868)
  - [ ] 15.1 Define versioned SDK metadata — [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — [Architecture L870–L874](ARCHITECTURE.md#L870-L874)
  - [ ] 15.2 Validate native ABI compatibility — [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — [Architecture L876–L880](ARCHITECTURE.md#L876-L880)
  - [ ] 15.3 Document contribution types — [Architecture L882–L884](ARCHITECTURE.md#L882-L884)
  - [ ] 15.4 Qualify bundled and local QML examples — [Architecture L886–L888](ARCHITECTURE.md#L886-L888)
  - [ ] 15.5 Define capability and dependency contract — [Architecture L890–L892](ARCHITECTURE.md#L890-L892)
  - [ ] 15.6 Maintain API compatibility tests — [Architecture L894–L896](ARCHITECTURE.md#L894-L896)
  - [ ] 15.7 Publish SDK documentation independently — [Architecture L898–L900](ARCHITECTURE.md#L898-L900)

### 16. Signed catalog client and package security (P0)

- [ ] 16.0 Signed catalog client and package security — [Architecture L902–L906](ARCHITECTURE.md#L902-L906)
  - [ ] 16.1 Prevent replay of stale signed index — [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — [Architecture L908–L912](ARCHITECTURE.md#L908-L912)
  - [ ] 16.2 Prevent unintended version downgrade — [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — [Architecture L914–L918](ARCHITECTURE.md#L914-L918)
  - [ ] 16.3 Authenticate signing key rotation — [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — [Architecture L920–L924](ARCHITECTURE.md#L920-L924)
  - [ ] 16.4 Detect withdrawn installed plugins — [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — [Architecture L926–L930](ARCHITECTURE.md#L926-L930)
  - [ ] 16.5 Discover updates with controlled installation — [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — [Architecture L932–L936](ARCHITECTURE.md#L932-L936)
  - [ ] 16.6 Improve catalog detail pages — [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — [Architecture L938–L942](ARCHITECTURE.md#L938-L942)
  - [ ] 16.7 Validate download and archive bounds — [Architecture L944–L946](ARCHITECTURE.md#L944-L946)
  - [ ] 16.8 Qualify catalog client failure recovery — [Architecture L948–L950](ARCHITECTURE.md#L948-L950)

### 17. Catalog server, moderation and operations (P0)

- [ ] 17.0 Catalog server, moderation and operations — [Architecture L952–L956](ARCHITECTURE.md#L952-L956)
  - [ ] 17.1 Align server platform selectors — [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — [Architecture L958–L962](ARCHITECTURE.md#L958-L962)
  - [ ] 17.2 Enforce upload quotas and rate limits — [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — [Architecture L964–L968](ARCHITECTURE.md#L964-L968)
  - [ ] 17.3 Unify manifest validation — [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — [Architecture L970–L974](ARCHITECTURE.md#L970-L974)
  - [ ] 17.4 Scale signed index generation — [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — [Architecture L976–L980](ARCHITECTURE.md#L976-L980)
  - [ ] 17.5 Test backup and disaster recovery — [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — [Architecture L982–L986](ARCHITECTURE.md#L982-L986)
  - [ ] 17.6 Add Django/PostgreSQL CI — [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — [Architecture L988–L992](ARCHITECTURE.md#L988-L992)
  - [ ] 17.7 Qualify developer/moderator workflow — [Architecture L994–L996](ARCHITECTURE.md#L994-L996)
  - [ ] 17.8 Document optional deployment boundary — [Architecture L998–L1000](ARCHITECTURE.md#L998-L1000)

### 18. Privacy, integrity and failure recovery (P0)

- [ ] 18.0 Privacy, integrity and failure recovery — [Architecture L1002–L1006](ARCHITECTURE.md#L1002-L1006)
  - [ ] 18.1 Protect stream URL credentials — [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — [Architecture L1008–L1012](ARCHITECTURE.md#L1008-L1012)
  - [ ] 18.2 Validate media and file boundaries — [Architecture L1014–L1016](ARCHITECTURE.md#L1014-L1016)
  - [ ] 18.3 Protect local databases and preferences — [Architecture L1018–L1020](ARCHITECTURE.md#L1018-L1020)
  - [ ] 18.4 Review executable plugin boundary — [Architecture L1022–L1024](ARCHITECTURE.md#L1022-L1024)
  - [ ] 18.5 Fault-inject storage and media failures — [Architecture L1026–L1028](ARCHITECTURE.md#L1026-L1028)
  - [ ] 18.6 Keep diagnostic data minimal — [Architecture L1030–L1032](ARCHITECTURE.md#L1030-L1032)
  - [ ] 18.7 Preserve license and third-party obligations — [Architecture L1034–L1036](ARCHITECTURE.md#L1034-L1036)

### 19. Performance, scalability and architectural boundaries (P0)

- [ ] 19.0 Performance, scalability and architectural boundaries — [Architecture L1038–L1042](ARCHITECTURE.md#L1038-L1042)
  - [ ] 19.1 Define repeatable end-to-end workload — [Architecture L1044–L1046](ARCHITECTURE.md#L1044-L1046)
  - [ ] 19.2 Measure UI and audio responsiveness — [Architecture L1048–L1050](ARCHITECTURE.md#L1048-L1050)
  - [ ] 19.3 Bound work queues and thread ownership — [Architecture L1052–L1054](ARCHITECTURE.md#L1052-L1054)
  - [ ] 19.4 Evaluate incremental service extraction — [Architecture L1056–L1058](ARCHITECTURE.md#L1056-L1058)
  - [ ] 19.5 Optimize cold and warm startup — [Architecture L1060–L1062](ARCHITECTURE.md#L1060-L1062)
  - [ ] 19.6 Define cache and unloading policy — [Architecture L1064–L1066](ARCHITECTURE.md#L1064-L1066)
  - [ ] 19.7 Verify compatibility snapshots — [Architecture L1068–L1070](ARCHITECTURE.md#L1068-L1070)
  - [ ] 19.8 Record benchmark evidence — [Architecture L1072–L1074](ARCHITECTURE.md#L1072-L1074)

### 20. Cross-platform CI and installation qualification (P0)

- [ ] 20.0 Cross-platform CI and installation qualification — [Architecture L1076–L1080](ARCHITECTURE.md#L1076-L1080)
  - [x] 20.1 Document actual build baseline — baseline: CMakeLists.txt — [Architecture L1082–L1086](ARCHITECTURE.md#L1082-L1086)
  - [x] 20.2 Resolve current Windows x64 CTest failure — [MP-04 evidence](#mp-04-windows-queue-test) — [Architecture L1088–L1090](ARCHITECTURE.md#L1088-L1090)
  - [x] 20.3 Record historical green CI — baseline: https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822 — [Architecture L1092–L1096](ARCHITECTURE.md#L1092-L1096)
  - [ ] 20.4 Qualify unsigned Android PR validation — [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — [Architecture L1098–L1102](ARCHITECTURE.md#L1098-L1102)
  - [ ] 20.5 Smoke-test actual installed packages — [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — [Architecture L1104–L1108](ARCHITECTURE.md#L1104-L1108)
  - [ ] 20.6 Qualify desktop platform matrix — [Architecture L1110–L1112](ARCHITECTURE.md#L1110-L1112)
  - [ ] 20.7 Qualify Arch/CachyOS workflow — [Architecture L1114–L1116](ARCHITECTURE.md#L1114-L1116)
  - [ ] 20.8 Maintain targeted test coverage — [Architecture L1118–L1120](ARCHITECTURE.md#L1118-L1120)
  - [ ] 20.9 Qualify Android signing-independent tests — [Architecture L1122–L1124](ARCHITECTURE.md#L1122-L1124)

### 21. Release, packaging and shared distribution (P0)

- [ ] 21.0 Release, packaging and shared distribution — [Architecture L1126–L1130](ARCHITECTURE.md#L1126-L1130)
  - [x] 21.1 Document verified published version — baseline: https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json — [Architecture L1132–L1136](ARCHITECTURE.md#L1132-L1136)
  - [ ] 21.2 Synchronize installation docs with releases — [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — [Architecture L1138–L1142](ARCHITECTURE.md#L1138-L1142)
  - [ ] 21.3 Complete authenticated OBS publication — [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — [Architecture L1144–L1148](ARCHITECTURE.md#L1144-L1148)
  - [ ] 21.4 Qualify macOS signing/notarization — [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — [Architecture L1150–L1154](ARCHITECTURE.md#L1150-L1154)
  - [ ] 21.5 Generate actual release SBOM — [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — [Architecture L1156–L1160](ARCHITECTURE.md#L1156-L1160)
  - [ ] 21.6 Merge multi-app package indexes atomically — [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — [Architecture L1162–L1166](ARCHITECTURE.md#L1162-L1166)
  - [ ] 21.7 Validate exact-candidate publication — [Architecture L1168–L1170](ARCHITECTURE.md#L1168-L1170)
  - [ ] 21.8 Qualify Linux channels separately — [Architecture L1172–L1174](ARCHITECTURE.md#L1172-L1174)
  - [ ] 21.9 Qualify Windows/macOS/Android distribution — [Architecture L1176–L1178](ARCHITECTURE.md#L1176-L1178)
  - [ ] 21.10 Optimize package storage and egress — [Architecture L1180–L1182](ARCHITECTURE.md#L1180-L1182)
  - [ ] 21.11 Verify distribution failure recovery — [Architecture L1184–L1186](ARCHITECTURE.md#L1184-L1186)

### 22. Long-term product direction and governance (P2)

- [ ] 22.0 Long-term product direction and governance — [Architecture L1188–L1192](ARCHITECTURE.md#L1188-L1192)
  - [ ] 22.1 Maintain stable references and agent workflow — [Architecture L1194–L1196](ARCHITECTURE.md#L1194-L1196)
  - [ ] 22.2 Map all open issue findings — [Architecture L1198–L1200](ARCHITECTURE.md#L1198-L1200)
  - [ ] 22.3 Preserve existing product constraints — [Architecture L1202–L1204](ARCHITECTURE.md#L1202-L1204)
  - [ ] 22.4 Define proposed stabilization scope — [Architecture L1206–L1208](ARCHITECTURE.md#L1206-L1208)
  - [ ] 22.5 Evaluate optional advanced audio features — [Architecture L1210–L1212](ARCHITECTURE.md#L1210-L1212)
  - [ ] 22.6 Evaluate further local ecosystem integration — [Architecture L1214–L1216](ARCHITECTURE.md#L1214-L1216)
  - [ ] 22.7 Define stable release acceptance — [Architecture L1218–L1220](ARCHITECTURE.md#L1218-L1220)
  - [ ] 22.8 Keep resource strategies visible — [Architecture L1222–L1224](ARCHITECTURE.md#L1222-L1224)

### 23. YoungLion Local Link discovery, sharing and sync (P1)

MP-03 is under development. See [local evidence](#mp-03-development-evidence) and the [two-device checklist](MANUAL_TESTS.md). The following contracts include broader qualification than the Linux process tests.

- [ ] 23.0 YoungLion Local Link discovery, sharing and sync — [Architecture L1226–L1232](ARCHITECTURE.md#L1226-L1232)
  - [ ] 23.1 Define Local Link scope, identities and capabilities — [Architecture L1234–L1238](ARCHITECTURE.md#L1234-L1238)
  - [ ] 23.2 Implement opt-in LAN discovery and availability — [Architecture L1240–L1242](ARCHITECTURE.md#L1240-L1242)
  - [ ] 23.3 Pair peers and enforce scoped access — [Architecture L1244–L1246](ARCHITECTURE.md#L1244-L1246)
  - [ ] 23.4 Version the interoperable Local Link protocol — [Architecture L1248–L1250](ARCHITECTURE.md#L1248-L1250)
  - [ ] 23.5 Model portable playlists, track lists and media manifests — [Architecture L1252–L1254](ARCHITECTURE.md#L1252-L1254)
  - [ ] 23.6 Send and receive one-time collection copies — [Architecture L1256–L1258](ARCHITECTURE.md#L1256-L1258)
  - [ ] 23.7 Link playlists with event-driven owner-to-peer updates — [Architecture L1260–L1262](ARCHITECTURE.md#L1260-L1262)
  - [ ] 23.8 Reconcile offline and conflicting revisions safely — [Architecture L1264–L1266](ARCHITECTURE.md#L1264-L1266)
  - [ ] 23.9 Transfer and cache authorized missing audio — [Architecture L1268–L1270](ARCHITECTURE.md#L1268-L1270)
  - [ ] 23.10 Integrate Studio publishing and existing smart playlist — [Architecture L1272–L1274](ARCHITECTURE.md#L1272-L1274)
  - [ ] 23.11 Apply remote changes through library and linked queue transaction — [Architecture L1276–L1278](ARCHITECTURE.md#L1276-L1278)
  - [ ] 23.12 Expose Local Link controls and transfer diagnostics — [Architecture L1280–L1282](ARCHITECTURE.md#L1280-L1282)
  - [ ] 23.13 Bound performance, background lifecycle and platform permissions — [Architecture L1284–L1286](ARCHITECTURE.md#L1284-L1286)
  - [ ] 23.14 Qualify end-to-end synchronization, trust and recovery — [Architecture L1288–L1290](ARCHITECTURE.md#L1288-L1290)

### 24. Rich track metadata artwork and lyrics (P1)

- [ ] 24.0 Rich track metadata artwork and lyrics — [Architecture L1292–L1296](ARCHITECTURE.md#L1292-L1296)
  - [ ] 24.1 Define canonical track metadata and field visibility — [Architecture L1298–L1300](ARCHITECTURE.md#L1298-L1300)
  - [ ] 24.2 Extract embedded metadata from ordinary and AI-generated audio — [Architecture L1302–L1304](ARCHITECTURE.md#L1302-L1304)
  - [ ] 24.3 Resolve local sidecars and explicit metadata imports safely — [Architecture L1306–L1308](ARCHITECTURE.md#L1306-L1308)
  - [ ] 24.4 Persist metadata enrichment and provenance without altering source media — [Architecture L1310–L1312](ARCHITECTURE.md#L1310-L1312)
  - [ ] 24.5 Handle embedded, imported and shared artwork as bounded assets — [Architecture L1314–L1316](ARCHITECTURE.md#L1314-L1316)
  - [ ] 24.6 Display plain and synchronized song lyrics — [Architecture L1318–L1322](ARCHITECTURE.md#L1318-L1322)
  - [ ] 24.7 Receive Studio published metadata through the local integration — [Architecture L1324–L1328](ARCHITECTURE.md#L1324-L1328)
  - [ ] 24.8 Present track details with progressive disclosure — [Architecture L1330–L1332](ARCHITECTURE.md#L1330-L1332)
  - [ ] 24.9 Support explicit metadata editing and portable export — [Architecture L1334–L1336](ARCHITECTURE.md#L1334-L1336)
  - [ ] 24.10 Synchronize rich metadata, artwork and lyrics through Local Link — [Architecture L1338–L1340](ARCHITECTURE.md#L1338-L1340)
  - [ ] 24.11 Bound indexing, metadata search and UI memory — [Architecture L1342–L1344](ARCHITECTURE.md#L1342-L1344)
  - [ ] 24.12 Qualify metadata round trips and cross-device compatibility — [Architecture L1346–L1348](ARCHITECTURE.md#L1346-L1348)
  - [ ] 24.13 Enforce demand-only metadata lifetime and immediate unloading — [Architecture L1350–L1356](ARCHITECTURE.md#L1350-L1356)

## Open issue coverage

MP-02 review at bcfa566 covered 85 open issues, excluding pull requests. No issue mutations. Several audit reports predate newer implementations; acceptance, not blind reimplementation, is the objective.

| Issue | Primary brief |
| --- | --- |
| [#8](https://github.com/YoungLionOrganization/Music-Player/issues/8) | 1.7 |
| [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) | 1.8 |
| [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) | 1.9 |
| [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) | 2.3 |
| [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) | 2.4 |
| [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) | 2.5 |
| [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) | 2.6 |
| [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) | 2.7 |
| [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) | 2.8 |
| [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) | 2.9 |
| [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) | 3.3 |
| [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) | 3.4 |
| [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) | 3.5 |
| [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) | 3.6 |
| [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) | 4.1 |
| [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) | 4.4 |
| [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) | 5.1 |
| [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) | 5.2 |
| [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) | 6.1 |
| [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) | 6.2 |
| [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) | 6.3 |
| [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) | 6.4 |
| [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) | 7.1 |
| [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) | 7.2 |
| [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) | 7.3 |
| [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) | 8.1 |
| [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) | 10.1 |
| [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) | 10.2 |
| [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) | 10.3 |
| [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) | 11.1 |
| [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) | 11.2 |
| [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) | 12.1 |
| [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) | 12.2 |
| [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) | 12.3 |
| [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) | 12.4 |
| [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) | 13.1 |
| [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) | 14.1 |
| [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) | 14.2 |
| [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) | 15.1 |
| [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) | 15.2 |
| [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) | 16.1 |
| [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) | 16.2 |
| [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) | 16.3 |
| [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) | 16.4 |
| [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) | 16.5 |
| [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) | 16.6 |
| [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) | 17.1 |
| [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) | 17.2 |
| [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) | 17.3 |
| [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) | 17.4 |
| [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) | 17.5 |
| [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) | 17.6 |
| [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) | 18.1 |
| [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) | 20.4 |
| [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) | 20.5 |
| [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) | 21.2 |
| [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) | 21.3 |
| [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) | 21.4 |
| [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) | 21.5 |
| [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) | 21.6 |
| [#67](https://github.com/YoungLionOrganization/Music-Player/issues/67) | 1.4.1 |
| [#68](https://github.com/YoungLionOrganization/Music-Player/issues/68) | 1.6 |
| [#69](https://github.com/YoungLionOrganization/Music-Player/issues/69) | 1.7 |
| [#70](https://github.com/YoungLionOrganization/Music-Player/issues/70) | 6.1.1 |
| [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71) | 1.5.2 |
| [#72](https://github.com/YoungLionOrganization/Music-Player/issues/72) | 1.4 |
| [#73](https://github.com/YoungLionOrganization/Music-Player/issues/73) | 3.3 |
| [#74](https://github.com/YoungLionOrganization/Music-Player/issues/74) | 6.7 |
| [#75](https://github.com/YoungLionOrganization/Music-Player/issues/75) | 6.6 |
| [#76](https://github.com/YoungLionOrganization/Music-Player/issues/76) | 3.10 |
| [#77](https://github.com/YoungLionOrganization/Music-Player/issues/77) | 4.6 |
| [#78](https://github.com/YoungLionOrganization/Music-Player/issues/78) | 3.7 |
| [#79](https://github.com/YoungLionOrganization/Music-Player/issues/79) | 3.7 |
| [#80](https://github.com/YoungLionOrganization/Music-Player/issues/80) | 5.6 |
| [#81](https://github.com/YoungLionOrganization/Music-Player/issues/81) | 5.6 |
| [#82](https://github.com/YoungLionOrganization/Music-Player/issues/82) | 5.6 |
| [#83](https://github.com/YoungLionOrganization/Music-Player/issues/83) | 3.1 |
| [#84](https://github.com/YoungLionOrganization/Music-Player/issues/84) | 5.6 |
| [#85](https://github.com/YoungLionOrganization/Music-Player/issues/85) | 3.3 |
| [#86](https://github.com/YoungLionOrganization/Music-Player/issues/86) | 5.6 |
| [#87](https://github.com/YoungLionOrganization/Music-Player/issues/87) | 4.5 |
| [#88](https://github.com/YoungLionOrganization/Music-Player/issues/88) | 5.6 |
| [#89](https://github.com/YoungLionOrganization/Music-Player/issues/89) | 4.3 |
| [#90](https://github.com/YoungLionOrganization/Music-Player/issues/90) | 5.8 |
| [#91](https://github.com/YoungLionOrganization/Music-Player/issues/91) | 4.6 |

## MP-02 development evidence

The root [manual record](MANUAL_TESTS.md) keeps MP-01 device acceptance pending. No physical fix is claimed. Run the named cases with `ctest --test-dir build -R <case> --output-on-failure`. Observations below use Debian 13, Qt 6.8.2, offscreen and FFmpeg 7.1.5 unless specified.

| Briefs | Revision and evidence | Remaining boundary |
|---|---|---|
| 1.4.1, 3.3, 3.7 | 52d8656 and 3cf36ca, player-transport passed with WAV, transient loss and gain, late gain, injected timeout and explicit retry | Physical stall reproduction and system controls |
| 4.1 | 82d2dc8, player-queue passed with two PulseAudio virtual sinks at 44.1 and 48 kHz, both decks followed selection | Physical unplug, PipeWire and native routing |
| 5.1–5.4, 12.1 | e260916 and 649a389, player-shuffle and linux-media-controls passed with seeded cycles, duplicate URLs, move, remove and return to the same MPRIS ID | Device commands and broader group mutations |
| 6.1.1, 6.5, 19.1–19.2 | 91bb14c, player-locked reduced the four-command interval from 15,060 to 1 ms under BEGIN IMMEDIATE. [Folder measurements](docs/library-performance.md) cover 1k through 50k rows | Real provider latency and rendered frames |
| 24.1–24.6, 24.13 | 0100549, player-details and tagged-details passed with WAV, MP3, attached cover, timed lyrics, removal and 100 detail switches | Other containers, provider and Studio fields |
| 3.1, 3.6, 6.6–6.7, 7.7 | 7270de5, 9e0c7a8, a398abf, e89fc26. JDK 17 GrantQueueTest and AudioTypeTest passed with 400 repeated keys and eight type combinations. player-transport passed both alias directions and exhaustion. tagged-details checked bounded session cover and clearing. | Android provider behavior, grant persistence, session rendering |
| 6.3, 6.5, 7.2, 14.2 | 356ebd2, 55b132d, a5ac3b2. player-watch, player-queue and theme-ui passed for subtree updates, paged labels and shell loading | External volume notifications and hardware keyboard |
| 8.3, 9.1–9.6, 24.7 | 5acbc56 and e330ba1. player-queue passed atomic history replacement, late output, removal, origin and private snapshot exclusion | Sandbox grants and future Studio publication formats |
| 10.2–10.3, 11.7–11.8 | bc05d0b. live-analysis passed bounded backoff and recovery, theme-ui passed unloading and restore | Actual GPU, frame and battery measurements |
| 4.2–4.6, 5.5–5.8 | tests/player-queue.cpp, track-transition, player-transport and live-previous passed. See architecture 4.4 for backend evaluation. | Audible boundaries pending. No supported sample-exact scheduler in this Qt path. |

## Evidence maintenance

Record completed evidence beside the brief or linked report. Keep specialized docs current when contracts or observed results change. Reconcile future issues without renumbering. No release metadata, request or package changes are implied.

## MP-03 development evidence

These are local Linux Qt 6.8.2 results from the MP-03 branch of development based on `5ddb83e`. A checked subtask here records a reproducible observation only. Physical and cross-platform criteria remain open above.

- [x] Evidence for 23.3–23.7 · `bb0e774`, `9013a6d`, `db66535` · [Process test](tests/link-session.cpp) uses TLS on loopback, distinct temporary profiles, two SQLite stores per profile and private media directories. `local-link-session`, `local-link-sync` and `local-link-edits` passed. A new process opens the received WAV after sender exit, compares its digest and requires nonzero decoded samples. Six applied revisions covered name collision, rename, duplicate reorder, removal, empty and deletion. Desktop sound output was not inferred from decoder samples.
- [x] Evidence for 23.8–23.10 · `43cc4a9`, `2cd3022` · `local-link-studio` passed for a completed Player smart-list projection. `local-link-interrupt` resumed a 320,044-byte second WAV after 262,144 bytes. Four received chunks covered both WAVs. `local-link-refuse` and `local-link-unauthorized` left no imported playlist or staged media. Direct Studio publisher interoperability remains unverified.
- [x] Evidence for 23.12–23.13 · `4a485b2`, `ab224d6` · `theme-ui` passed offscreen in tr_TR and az_AZ, including disabled startup and switch activation. The multicast Java helper compiled against API 35. The Qt 6.8.3 arm64-v8a native module linked with the discovery path. This does not establish Wi-Fi delivery, device playback or APK installation.
- [x] Evidence for 24.10 · `a5aafa1` · `local-link-tags` applied a Unicode artist and a second album revision, then verified the received summary after reopening. Audio bytes across both revisions totaled 320,044 for the 320,044-byte fixture.
- [x] Evidence for 24.12–24.13 · `970c359` · [Queue tests](tests/player-queue.cpp), `player-lazy-library` and `player-details` passed. Two scans of 10,000 empty MP3 placeholders took 3,137 and 1,293 ms with maximum sampled event gaps of 60 and 31 ms and zero rich reads. Startup before importing took 493 ms. A separate 100-switch WAV test took 15,253 ms. Linux RSS samples in KiB were 33,704 before, 51,292 at midpoint, 51,412 at end and 55,240 peak sampled. The live payload counters were zero after each close. These samples include Qt and allocator memory and do not establish an Android PSS budget.
- [x] Evidence for 23.2–23.4 · `f3f446a`, `ff53571` · Refusal, wrong pin and revoked trust passed over local TLS. The [isolated network test](tests/link-lan.sh) reproduced an initial announcement race and a Qt IPv6 bind error. After correction both IPv4 and IPv6 runs discovered a peer over multicast, opened TLS and transferred 640,088 audio bytes each. The two test processes used separate network namespaces and stores. Each run required decoded output after sender exit.
- [x] Evidence for 23.7–23.9 · `f6af886`, `dde74c9` · Simultaneous publication from both peers passed after reproducing crossed offer rejection. The quota test preserved the first revision at a one-byte cap. Raising it and retrying from the receiver committed the second revision without transferring the first recording again.
- [x] Evidence for 23.10 and 23.14 · `38d9758`, `8fab08d` · The [publisher fixture](tests/local-link-studio-v1.json) drove a direct TLS client. The receiver acknowledged an identical retry, rejected stale, conflicting and incomplete snapshots, and retained local audio after revocation. During local decoding a separate test received 640,088 bytes across two revisions in 316 ms from approval, sampled 92.5 ms receiver CPU time, four decoded buffers and a 71 ms maximum callback interval. These are individual Linux loopback observations.
- [x] Evidence for 24.13 · `87f9126` · A separate process reopened the populated 10,000-track index in 145 ms and accessed three summary pages by 160 ms with zero rich reads and 35,280 KiB sampled RSS.

## MP-04 Windows queue test

[CI 311](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49031720587/job/150817037061) logged access denied when replacing the Studio history fixture. The retry in `5acbc56` could publish twice because the wait helper called its predicate again after success. A reader could then block the second write. The [later Windows failure](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52621720305/job/162837660702) reported a live group mismatch without the underlying write error. The fixture now logs exhausted writes separately from import timeouts.

In `390e953`, [publicationRetry](tests/player-queue.cpp) temporarily blocks the destination, releases it on the next event and requires exactly one successful commit with the expected bytes. This check failed before the helper fix. On Linux with Qt 6.8.2, `ctest --test-dir build -R '^player-queue$' --repeat until-fail:5 --output-on-failure` passed five times and the full serial suite passed 43/43 in 59.59 seconds. [Windows x64](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52847025672/job/163594886077) passed 38/38 with player-queue in 9.23 seconds. [All nine jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52847025672) passed on that revision. This closes 20.2 only. Physical playback and broader platform qualification remain separate.

## MP-05 Shell playback

At `92e43c5`, [shell-session](tests/shell-session.cpp) exercises the real application window and registry with a generated 440 Hz, 16 kHz mono WAV queued twice. The original loader could report a nonvisual root as ready and could override a newer selection when a previous error callback ran. Both cases failed before the fix. The host now checks the loaded item and current loader state before recovery.

On Linux Qt 6.8.2 with FFmpeg 7.1.5, offscreen software rendering and a PulseAudio null sink, entry 2 retained its identity, generation, queue order, repeat setting and master and active output gain of 0.375. Playback progressed from 64 to 128 ms on switching to Compact, then to 256 ms on returning. Removing a registered file and leaving a required property unset both restored the bundled shell. Fresh nonzero decoded waveform updates followed each playing switch and recovery. A paused recovery held at 768 ms. This verifies session continuity under 1.1 and 1.2. Physical output and sample-level gaplessness remain separate checks.

`ctest --test-dir build -R '^shell-session$' --repeat until-fail:5 --output-on-failure` passed five times locally. The full serial suite passed 44/44 in 60.77 seconds. [All nine CI jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52862813218) passed, including the new test on Linux, Windows and macOS on both x64 and arm64. Android CI verified the build only.

## MP-06 Playback inactivity

At `688b776`, [Player](src/Player.cpp) cancels queued decoder starts during loading and ignores repeated Play commands while the deadline is armed. The [player-deadline test](tests/player-queue.cpp) holds an HTTP response open on loopback without completing its headers. It selects the second occurrence of the stream and repeats Play three seconds after focus. Before the fix, the timer expired at 18,083 ms and a late response started playback. After the fix, it expired at 15,007 ms and the late WAV loaded without starting. Explicit retry obtained fresh focus on the same entry. The trace showed 1,024 decoded PCM frames and 64 ms of position progress without a seek. The test also covers changing sources, stopping, pausing and interrupting focus during loading.

On Linux with Qt 6.8.2, FFmpeg 7.1.5 and PulseAudio null sinks, `QT_LOGGING_RULES='younglion.playback.info=true' ctest --test-dir build -R '^player-deadline$' -V` captured the trace. The full serial suite passed 45/45 in 80.84 seconds. [All nine CI jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52879562256) passed. The deadline test ran on Linux, Windows and macOS on both x64 and arm64. Android CI built the app. Physical MP3 startup, audible output and system focus timing remain open under 1.4.1.2.

## MP-07 Playback state

At [`62c8448`](https://github.com/YoungLionOrganization/Music-Player/commit/62c84489491127c26d3984bd4c23fda262e459f9), [Player](src/Player.cpp) exposes the seven [session states](docs/plugin-sdk.md#playback-state) and the effective decoder URL. The [transport and deadline tests](tests/player-queue.cpp) initially found no state property. The source switch regression then caught the old stream URL published alongside a new local entry on `0e3ba4b`. The fixed player retires the old deck before changing selection. Tests observed all seven states, distinct natural end and Stop, and no mixed source notification. A retry after a 15,015 ms timeout waited for fresh focus and reached 64 ms on the selected duplicate. Stale seeks and focus grants left the current state intact.

The [MPRIS test](tests/live-previous.py) held back an HTTP response, checked Paused during loading and Playing after the nonseekable MP3 advanced past 3.1 seconds, then verified Previous and Stop. On Linux with Qt 6.8.2, FFmpeg 7.1.5 and PulseAudio null sinks, `QT_LOGGING_RULES='younglion.playback.info=true' ctest --test-dir build -R 'player-transport|player-deadline|linux-media-controls|live-previous|shell-session' -V` passed 5/5. The full serial suite passed 45/45 in 102.60 seconds.

[All nine CI jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52895699781) passed. Linux passed 45/45 on each of x64 and arm64. Windows and macOS passed 40/40 on each architecture. Android arm64 built locally and in CI. Physical provider fallback, audible startup and focus timing still need device evidence under [1.4.1.2](MANUAL_TESTS.md) and [#67](https://github.com/YoungLionOrganization/Music-Player/issues/67).

## MP-08 Local audio formats

At [`65f6441`](https://github.com/YoungLionOrganization/Music-Player/commit/65f64410beaafaa10e00c6f5f3f08f387bbe3c37), [Player](src/Player.cpp) reports the rate and channel count of the first decoded buffer in the opt-in playback trace. All five valid cases initially failed the format check because those fields were missing. The [fixture generator](tests/local-formats.py) now checks the PCM trace on both sides of a paused seek. The [host test](tests/player-queue.cpp) requires playback progress, seekability, duration within 150 ms of three seconds, a paused position of 1500 ms and resumed progress past 1600 ms. The truncated WAV reached Failed with an error, zero position and no PCM.

On Linux x64 with Qt 6.8.2, FFmpeg 7.1.5 and PulseAudio null sinks, `ctest --test-dir build -R '^player-format-' -V` measured these 440 Hz fixtures. All required encoders and decoders were available.

| Fixture | Decoded Hz | Channels | Duration (ms) | Before seek (ms) | After resume (ms) |
| --- | ---: | ---: | ---: | ---: | ---: |
| WAV PCM | 16000 | 1 | 3000 | 128 | 1628 |
| FLAC | 48000 | 2 | 3000 | 192 | 1632 |
| MP3 | 44100 | 2 | 3030 | 104 | 1645 |
| Ogg Vorbis | 44100 | 1 | 3000 | 105 | 1615 |
| AAC in M4A | 48000 | 2 | 3000 | 106 | 1642 |

All six cases passed `--repeat until-fail:3`. The full serial suite passed 51/51 in 137.58 seconds. [All nine delivery CI jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52909223241) passed. Linux x64 and arm64 each ran all six new cases and passed 51/51. Format coverage here is limited to Linux. Android CI verified the build. Physical playback and [#67](MANUAL_TESTS.md) remain open.

A separate diagnostic run reproduced [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71) using its 25-second variable bitrate fixture. With `QT_LOGGING_RULES='younglion.playback.info=true'` and `QT_MEDIA_BACKEND=ffmpeg`, the first PCM trace from `PlayerQueueTest --decode-local <absolute-path>` reported 71028 ms without Xing and 25051 ms with Xing. Decoding to stereo 44100 Hz s16le with FFmpeg produced 1104768 and 1102511 frames respectively (25051 and 25000 ms rounded). Both longer fixtures fall outside the three-second test contract. Only the trace was used for this comparison. Seek accuracy and handling of unreliable durations remain open under 1.5.2.

## MP-09 Local MP3 duration

At [`3e335a7`](https://github.com/YoungLionOrganization/Music-Player/commit/3e335a7f781b937a13c33c4b4cd591cc78dcce38), [Player](src/Player.cpp) uses a [bounded frame count](src/Mp3Duration.h) for the selected local MP3. [Temporary fixtures](tests/mp3-timeline.py) compare host duration with a separate full decode to 44100 Hz stereo signed 16-bit PCM. The test checks that playback leaves each file unchanged.

| Fixture | PCM (ms) | Player before (ms) | Player after (ms) |
| --- | ---: | ---: | ---: |
| VBR with Xing | 25000 | 25051 | 25051 |
| CBR without index | 25051 | 25051 | 25051 |
| Unindexed VBR, silence first | 25051 | 71028 | 25051 |
| Unindexed VBR, noise first | 6034 | 3175 | 6034 |

The [host regression](tests/player-queue.cpp) failed on the 71028 ms estimate before `f70788a`. After the fix both inaccurate tracks ignored the stored offset and rejected seeks, paused and resumed, and saved zero. The short track reached natural queue advance without an early crossfade. Switching to WAV restored seekability and its one-second duration. The indexed and constant-rate controls restored 900 ms without autoplay. [MPRIS](tests/mpris.sh) reported the corrected length and disabled seeking. [Synthetic header tests](tests/mp3-duration.cpp) covered ID3, index markers, truncation, invalid headers and cancellation.

On Linux x64 with Qt 6.8.2, FFmpeg 7.1.5 and PulseAudio null sinks, `ctest --test-dir build -R 'mp3-duration|player-mp3-timeline|linux-media-controls|player-format-mp3' -V` passed 4/4. The full serial suite passed 53/53 in 139.99 seconds. [All nine delivery CI jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52924381479) passed, including 53/53 on Linux x64 and arm64. The Android job built the app. Content URIs and physical seek landing remain open under 1.5.2.2. [Physical startup acceptance](MANUAL_TESTS.md) remains pending.

## MP-10 Local session restoration

At [`cbb37e5`](https://github.com/YoungLionOrganization/Music-Player/commit/cbb37e559573ac1b7b48d048fb6dede673ab2042), [Player](src/Player.cpp) discards invalid and superseded resume positions. Before the fix, Previous during initial load restored 420 ms instead of zero. A nonnumeric index applied the same offset to entry zero. A stale 5000 ms offset landed at the end of a 1000 ms WAV. All three [regressions](tests/player-queue.cpp) now report and save zero. Stop, Next to a duplicate and filtering the original entry also retained zero without autoplay.

The ordinary cold restart failure in [#68](https://github.com/YoungLionOrganization/Music-Player/issues/68) did not reproduce on the Linux baseline. The [process test](tests/session-restore.py) saves the second of two identical queue entries followed by a different track. A fresh process checkpoints immediately and restores the selected duplicate at 2500 ms. It remains stationary for 400 ms before Play. The saved volume of 0.375, shuffle, repeat, transition settings and separate one-track playlist survived. Each generated tone lasts five seconds. After Play, the first pause beyond 3200 ms measured 3243 ms for WAV, 3239 ms for FLAC, 3239 ms for MP3 and 3204 ms for AAC in M4A.

On Linux x64 with Qt 6.8.2, FFmpeg 7.1.5 and PulseAudio null sinks, `ctest --test-dir build -R '^(restore-|session-restore|player-transport|player-mp3-timeline|linux-media-controls)' -V` passed 10/10. The full serial suite passed 60/60 in 169.57 seconds. [All nine delivery CI jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52940574453) passed. Linux x64 and arm64 each passed 60/60, including the four-format restart test. The six WAV cases passed on Linux, Windows and macOS on both architectures. Android CI built the app. MediaStore, delayed SAF access and audible continuation remain open under 1.6.2.

## MP-11 Queue failure recovery

At [`5a676b5`](https://github.com/YoungLionOrganization/Music-Player/commit/5a676b54439633fa9c6e2198a7fd0a68dc3f7c48), the [player](src/Player.cpp) and [queue model](src/TrackListModel.h) track active decoder failures by entry ID. The baseline already stopped on failure but the [queue regression](tests/player-queue.cpp) found no marker on the corrupt row. The updated test covers natural advance into a corrupt WAV under Repeat All and manual selection of the second missing duplicate in an all-invalid queue under Repeat One. A failed retry reopened once, and no further generation change occurred during the 300 ms observation window. Moving the duplicate preserved its marker. Repair and retry preserved its identity and cleared the marker. Removing and adding the corrupt file again left a fresh row, the saved playlist and original file intact.

The [shell test](tests/shell-session.cpp) clicked Retry on the visible [queue delegate](MusicPlayerContent/PlayerShell.qml) after restoring a missing WAV. Playback advanced on the same entry and the normal title returned. On Linux x64 with Qt 6.8.2, FFmpeg 7.1.5 and PulseAudio null sinks, `ctest --test-dir build -R '^(queue-failures|shell-session)$' --repeat until-fail:3 --output-on-failure` passed three times. The full serial suite passed 61/61 in 165.67 seconds.

For [#69](https://github.com/YoungLionOrganization/Music-Player/issues/69), an isolated Linux D-Bus session opened missing local MP3 and FLAC paths with MPRIS OpenUri. After InvalidMedia, copying a five-second 440 Hz fixture to the selected path and calling Play once produced fresh PCM. The track IDs stayed t1 and t2 respectively, with observed positions of 235 ms and 104 ms. The earlier retry failure did not reproduce. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/52957431226) passed after rerunning a cancelled macOS arm64 job. Both regressions passed on Linux, Windows and macOS on x64 and arm64. Android CI built the app. Physical provider recovery and audible output remain open under 1.7.2.

## MP-12 HTTP stream recovery

On e78208a the [loopback test](tests/player-queue.cpp) advanced from the selected duplicate after only five seconds of a 12-second WAV. Qt 6.8.2 reported the full duration on premature EOF. Qt 6.8.3 reported a read error during buffering. At [7b81c36](https://github.com/YoungLionOrganization/Music-Player/commit/7b81c366ad806189829e69d7adacaf83eb452730) the [host](src/Player.cpp) retains the entry and focus, shows at most two delayed retries and restores a seekable offset only on the replacement decoder. The initial 15-second deadline remains in force. See the [SDK](docs/plugin-sdk.md#playback-state) for server checks and limitations.

On Linux x64 with Qt 6.8.3 and FFmpeg 7.1, `ctest --test-dir build -R '^stream-recovery$' -V` resumed at the louder section with 5,504 ms elapsed and PCM RMS 0.259. HTTP 503 requests were 1,052 and 2,071 ms apart. Each 401, 403 and 404 produced one playback request. Stop, pause, focus interruption and changing rows cancelled pending retries. Stop also cancelled a stalled HEAD check. In [live-previous](tests/live-previous.py) a live MP3 reopened after HEAD returned 501, without a nonzero byte offset. MPRIS still reported seeking disabled.

An independent MPRIS OpenUri check served mono 16 kHz PCM over loopback with byte ranges. The WAV contained five seconds at 330 Hz and seven at 660 Hz. The server sent the first five seconds and closed the connection at 4.5 seconds, then served the complete recording. Before de31a8d, the old decoder consumed the saved seek and the opening tone replayed. With 7b81c36 the host entered backoff at 4,160 ms and advanced through 8,448 ms without a client seek. A PulseAudio null sink monitor measured 330 Hz before the break and 660 Hz after the five-second boundary in half-second windows.

After integrating bc259b1 and resolving its Windows SDK macro collision, [3e3415e](https://github.com/YoungLionOrganization/Music-Player/commit/3e3415e36f2b021cb5f573bdbc78e80c7e88cab2) passed 64/64 locally in 162.73 seconds with `ctest --test-dir build -j1 --output-on-failure` on Linux x64, Qt 6.8.2 and FFmpeg 7.1.5. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53002394877) passed after rerunning the cancelled macOS arm64 job. Stream recovery passed on Linux, Windows and macOS on x64 and arm64. Both Linux jobs passed 64/64. Android CI built the app. Physical HTTPS playback and audible recovery remain open under [1.8.2](MANUAL_TESTS.md#mp-12--https-interruption-checks--pending).

## MP-13 Playback speed

At 7b99ec2 the [player regression](tests/player-queue.cpp) found no rate property, [shell-session](tests/shell-session.cpp) found no speed control and [live-previous](tests/live-previous.py) found fixed MPRIS bounds. At [b6d1df8](https://github.com/YoungLionOrganization/Music-Player/commit/b6d1df81669ebb1158275aac8ced86f0e9c472f8) the [host](src/Player.cpp) applies the preferred speed to both decks and converts remaining media time to elapsed time for transitions. The [settings control](MusicPlayerContent/PlayerShell.qml) supports quarter steps from 0.5× to 2×. HTTP(S) uses 1×. See the [SDK](docs/plugin-sdk.md#playback-speed) for rate limits and fallback.

On Linux x64, Qt 6.8.2, FFmpeg 7.1.5 and PulseAudio null sinks, `ctest --test-dir build -R '^playback-speed$' -V` measured 576 ms at 0.5× and 2,368 ms at 2× in approximately 1.2-second samples of a 12-second mono 16 kHz WAV. After a manual crossfade the second deck advanced 2,368 ms. The automatic crossfade, invalid rates and changing speed while paused passed. A fresh process restored 1.25× without autoplay. The first Windows x64 fixture crashed at startup. The same test crashed with a 700 KiB Linux stack before moving the players to the heap and passed under that limit after the fix.

The shell test changed speed with the arrow keys without reopening the entry. On an isolated Linux D-Bus session, MPRIS Rate zero paused, an out-of-range write left 1.5× unchanged, a live MP3 reported fixed 1× and Previous restored 1.5×. With the runtime at e19c1b9, a separate MPRIS OpenUri run used a 440 Hz WAV and sampled a 44.1 kHz mono PulseAudio monitor. Counting rising zero crossings over one second after each change gave 220, 440, 550 and 880 Hz at 0.5×, 1×, 1.25× and 2× respectively. Pitch changed on this backend. Other backends may differ.

The full serial run `ctest --test-dir build -j1 --output-on-failure` passed 65/65 in 155.79 seconds. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53028037746) passed. Both speed and shell tests passed on Linux, macOS and Windows on x64 and arm64. Android CI built the app. Compiling PlaybackService against API 35 and inspecting it with javap confirmed the float speed argument matches the [JNI call](src/AndroidMediaSession.cpp). Device clock, audible output and provider checks remain open under [1.9.2](MANUAL_TESTS.md#mp-13--android-playback-speed--pending).

## MP-14 Shuffle cycles

At 3eddeb8 a seeded [shuffle bag](src/ShuffleOrder.h) already existed. With duplicate local WAVs, removing the active row after a move replayed ID 8 instead of 9. Removing the active linked group while paused selected 11 instead of 12. [4868da3](https://github.com/YoungLionOrganization/Music-Player/commit/4868da381f8a397a0b496fb1efe4bc44f9cf334d) selected 9 and 12 and stopped on exhaustion with Repeat off. Appending a third occurrence during automatic Repeat all preload still returned to row 0. With [b9e4e50](https://github.com/YoungLionOrganization/Music-Player/commit/b9e4e5097fbcb0c2df2c8244e9de13487d10b307), deck A generation 23 handed off to deck B generation 24 on row 2. Position advanced at 2,753 ms on the test clock and playback ended at 4,697 ms after switching repeat off.

On Linux x64, Qt 6.8.2 and FFmpeg 7.1.5, `ctest --test-dir build -R '^player-shuffle$' -V` passed with 64 seeds, four cycles per seed and a separate insert, removal, reorder and preview check per seed. [PlayerQueueTest](tests/player-queue.cpp) used two-second mono 16 kHz WAVs to verify progress, nonzero PCM, paused edits, shuffle reset and repeat modes. The same test passed with Qt 6.8.3 without an audio device. The full serial run `ctest --test-dir build -j1 --output-on-failure` passed 65/65 in 164.90 seconds.

With [91a8864](https://github.com/YoungLionOrganization/Music-Player/commit/91a88640a0a7bd7bc611136fc1a21550c51ec677), an offscreen [shell-session](tests/shell-session.cpp) probe paused on the second of four identical URLs, clicked Shuffle and clicked Next three times. IDs were 2, 4, 1 and 3. Next disabled on 3. In an isolated Linux D-Bus session, restoring four copies of a three-second 440 Hz WAV with shuffle on and repeat off gave t3, t2, t1 and t4 on automatic playback, then Stopped. A separate paused MPRIS run visited t3, t4, t1 and t2. Previous and Next returned to t2. Play advanced to 2,229 ms without a seek. A 1.5-second PulseAudio null sink monitor sample measured RMS 1,433 at 44.1 kHz in signed 16-bit mono. Playback stopped with CanGoNext false.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53041961496) passed. The shuffle test passed on Linux, Windows and macOS on x64 and arm64. Android CI built the app. Physical media controls and speaker output remain unverified.

## MP-15 Shuffle history

At 7259859 Previous already used [history](src/ShuffleOrder.h). In the [shuffle-history regression](tests/player-queue.cpp), visiting A, B, C, B, D and deleting C left Previous stuck on B (ID 4) after a move. [3700d87](https://github.com/YoungLionOrganization/Music-Player/commit/3700d8772c615b5fa69e24011e4a462e8b147a31) reached A (ID 3) on the second press and retraced B and D while paused. Next was still disabled while Previous prepared an 800 ms fade from the final entry. With [cd7a20d](https://github.com/YoungLionOrganization/Music-Player/commit/cd7a20db7b31c5bb322cd42a4b09c4ff12ebf20c), Next cancelled that handoff without changing the entry or decoder generation.

On Linux x64, Qt 6.8.2 and FFmpeg 7.1.5, `ctest --test-dir build -R '^shuffle-history$' -V` traversed the last 1,024 of 1,100 selections in both directions using seed 42. A five-second mono 16 kHz WAV advanced with nonzero PCM. Previous at 3,136 ms restarted that entry. Early Previous returned to the prior visit and Previous after natural completion stayed silent. Qt 6.8.3 also passed without an audio device. A separate C++ check enumerated seven visits over four IDs without adjacent repeats, every cursor and all 15 nonempty survivor masks intersected with visited IDs. All 300,720 cases with survivors matched traversal of the filtered sequence.

With the [bundled shell](MusicPlayerContent/PlayerShell.qml) offscreen, a shell-session probe selected rows 1, 0, 2, 0, 3 of four duplicate URLs, removed row 2 and moved row 1 to 2. Two Previous and two Next clicks selected IDs 1, 2, 1, 4 while paused. In an isolated Linux D-Bus session with shuffle on and repeat off, four copies of a three-second 440 Hz WAV played automatically in order t3, t4, t2, t1. Deck A reported first PCM and position on generations 1–4 with no focus request. MPRIS retraced the sequence both ways while stopped. With five-second copies, Previous restarted t1 from 3,436 ms to 92 ms and the next press selected t4. Next returned to t1. Playback reached 2,786 ms without a corrective seek and the PulseAudio null sink monitor measured RMS 1,433 over 1.5 seconds of signed 16-bit mono at 44.1 kHz.

At [d9de4e2](https://github.com/YoungLionOrganization/Music-Player/commit/d9de4e20ac09da0709b0750e55ded57cfda32eb0), `ctest --test-dir build -j1 --output-on-failure` passed 66/66 locally in 165.65 seconds. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53056243793) passed. The new regression passed on Linux, Windows and macOS on x64 and arm64. Android CI built the app. Physical media controls and speaker output remain unverified.

## MP-16 Queue identity

At f8fab3e the [queue-identity regression](tests/player-queue.cpp) linked the same playlist twice. Each group contained two copies of a five-second mono 16 kHz WAV. Moving the first copy below the second left ID 6 at row 3 instead of row 2. After reversing the move, removing the earlier copy selected ID 5 and reopened the decoder at generation 7. [77c64a2](https://github.com/YoungLionOrganization/Music-Player/commit/77c64a22d98573e8ba31aaee5974baaafbdebcc7) kept ID 6 on deck A at generation 6 through both moves and the removal. A separate SQLite writer replacing one URL before a move exposed a stale row mapping. [2384847](https://github.com/YoungLionOrganization/Music-Player/commit/238484745ff55a2d4858ee3565b1e5172473f146) kept the active ID on its original URL by checking the [saved list against the edit](src/Player.cpp).

On Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5, `ctest --test-dir build -R '^queue-identity$' -V` passed, including failed edits, stale seeks, unlinking, row and group moves, shuffle and queue replacement. Qt 6.8.3 without an audio device passed three consecutive runs. In a separate offscreen [shell-session](tests/shell-session.cpp) probe, moving a duplicate during playback kept ID 6 and generation 5 as position advanced from 256 to 448 ms with decoded RMS 0.173. While paused, Next selected ID 5 at row 3 and Previous returned to ID 6 at row 2.

In an isolated Linux D-Bus session, two copies of a three-second 440 Hz WAV advanced automatically from t1 to t2. Deck A produced PCM and position updates at generations 1 and 2 with no focus request. A paused MPRIS SetPosition for t1 at 2,400 ms left t2 at 92 ms. Previous and Next restored t2. Play advanced to 2,786 ms without a corrective seek. The PulseAudio null sink monitor measured RMS 1,433 over 1.5 seconds of signed 16-bit mono at 44.1 kHz.

At [f64bd2f](https://github.com/YoungLionOrganization/Music-Player/commit/f64bd2f249574f5d4e8ae0703da15b9599372eae), `ctest --test-dir build -j1 --output-on-failure` passed 67/67 locally in 170.48 seconds. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53070079737) passed. The regression passed on Linux, Windows and macOS on x64 and arm64. Android CI built the app. Physical media controls and speaker output remain unverified.

## MP-17 Grouped queue edits

At 078c46e the [queue-groups regression](tests/player-queue.cpp) read an empty group key for row 0 during insertion. Removing the only remaining track after the active one left Next enabled. [831c0fe](https://github.com/YoungLionOrganization/Music-Player/commit/831c0fe188aeb9432638a483d92e075a42e4ff75) published [group boundaries](src/TrackListModel.h) with the rows and refreshed navigation after removal. The [shell-session test](tests/shell-session.cpp) then found that an open menu still targeted row 1 after an empty linked group gained a track ahead of it. [1ba7c83](https://github.com/YoungLionOrganization/Music-Player/commit/1ba7c832b343c2f73a45f6433da3ea0c1ed7de76) cleared the index and closed the menu. The bundled Next button disabled after tail removal.

On Linux x64 with Qt 6.8.3 and no audio device, `ctest --test-dir build -R '^(queue-groups|shell-session)$' --repeat until-fail:3 --output-on-failure` passed all six executions. Two- and five-second mono 16 kHz WAVs exercised group and manual moves, invalid requests, removal, empty links and two subscriptions to one playlist. Only the remaining subscription grew. The paused selection and offset survived edits. Invalid operations emitted no queue changes.

In a separate Qt 6.8.2 offscreen probe, the group dialog’s down arrow moved the playing group from first to second. Entry 2 moved from row 1 to 3 and stayed on generation 2. The queue view had disabled analysis. With a measurement consumer enabled, position advanced from 256 to 448 ms with decoded RMS 0.173. After Pause, Unlink and Remove on the other group, entry 2 remained paused at row 1. The saved playlist retained both tracks.

An isolated Linux MPRIS session restored a manual track followed by a linked group containing the same three-second 440 Hz WAV. Deck A advanced automatically from t1 to t2 on generations 1 and 2 with no focus request. A stale seek for t1 left t2 at 92 ms. Paused Previous and Next returned to t2. Play advanced to 2,693 ms without a corrective seek. A 1.5-second PulseAudio null sink monitor sample measured RMS 1,433 in signed 16-bit mono at 44.1 kHz.

At [1f0d497](https://github.com/YoungLionOrganization/Music-Player/commit/1f0d497ef8a6ff868d892f9d31c4eff6b3a4eeed), `ctest --test-dir build -j1 --output-on-failure` passed 68/68 locally in 178.80 seconds on Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53083072206) passed. Both regressions passed on Linux, Windows and macOS on x64 and arm64. Android CI built the app. Physical media controls and speaker output remain unverified.

## MP-18 Clear queue

At 9a3a9aa the [queue-clear regression](tests/player-queue.cpp) found that an invalid saved URL survived Clear on a filtered, empty queue. A late Pause also left a newly enqueued track paused. [678bee6](https://github.com/YoungLionOrganization/Music-Player/commit/678bee666e2a9ed97a36b65db691650ba8cda8e9) flushes the dirty snapshot and ignores Pause without a selection. Repeated Clear emitted just one queue change for the populated queue. A second process read empty rows and groups, index −1 and position 0. The library track, both saved copies and a new addition to the formerly empty linked list survived. The addition did not refill the queue.

With two-second local 16 kHz mono WAVs and simulated focus, `QT_LOGGING_RULES='younglion.playback.info=true' ctest --test-dir build -R '^queue-clear$' -V` cleared a pending manual fade on deck A at 128 ms (entry and generation 3). Automatic overlap reached first PCM on deck B (entry and generation 6). Clear at 0 ms cancelled the overlap. Both paths remained stopped for a second beyond Clear with an 800 ms transition configured, including after stale focus and seek callbacks. A fresh selection advanced with nonzero decoded RMS. Clearing while paused preserved shuffle, repeat, volume and transition mode.

In a separate offscreen [shell-session](tests/shell-session.cpp) probe, a private D-Bus client sent MPRIS Play before the probe clicked **Clear queue**. The 20-second 440 Hz WAV advanced from 0 to 4,544 ms on deck A (t4, generation 7). Two 600 ms samples of the PulseAudio null sink monitor (mono signed 16-bit, 44.1 kHz) measured RMS 1,499.884 during playback and 0 after a 350 ms drain. MPRIS reported Stopped, position 0, empty metadata and disabled playback, seek and navigation. Late Pause and Play left it stopped. OpenUri started a fresh three-second WAV (t7, generation 9) and reached 557 ms without seeking. This measures software output. Physical controls and speaker output remain unverified.

[Windows x64](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53095402855/job/164416145138) crashed in 20 cases at `04f4a32`. With GCC `-fstack-reuse=none -fstack-usage` and `ulimit -s 1024`, both queue-clear and queue-groups crashed locally. Moving the two new test players to the heap reduced the combined main and queueClear frames from 1,115,376 to 679,376 bytes. Both passed under the same limit.

At [4fb0e5b](https://github.com/YoungLionOrganization/Music-Player/commit/4fb0e5b22908a805d554a6f70cc7ee2be1c6ef33), Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 69/69 in 186.84 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 without an audio server passed all six executions of `ctest --test-dir build -R '^(queue-clear|shell-session)$' --repeat until-fail:3 --output-on-failure`. [Delivery CI](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53096583335) passed all nine jobs, including queue-clear and shell-session on Linux, macOS and Windows on x64 and ARM64. The [first Windows ARM64 run](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53096583335/job/164419980799) measured 14,995 ms against the 15,000 ms minimum in player-deadline. The [unchanged job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53096583335/job/164430396923) passed on retry. Android CI validates the build only.

## MP-19 Playback navigation

At 5dc81e6, [player-navigation](tests/player-queue.cpp) reproduced a sequential Repeat All wrap that skipped a newly appended occurrence. [d682c2a](https://github.com/YoungLionOrganization/Music-Player/commit/d682c2aa3092e4036d704929c129d316b4e91292) cancels the automatic wrap. A manual Next still wraps to the requested row. With duplicate two-second 16 kHz mono WAVs, a second Previous cancelled a pending return to the first row in both sequential and shuffle modes. [552f860](https://github.com/YoungLionOrganization/Music-Player/commit/552f860dbcd20bda24a65c641ceb4701154c932d) blocks that extra command and updates the advertised capability. Next can still reverse the return. [Shell-session](tests/shell-session.cpp) clicked the bundled controls to verify both directions and pause.

With a four-second WAV, paused Previous selected the preceding copy at 2,999 and 3,000 ms and restarted the current copy at 3,001 ms. After natural end it selected the preceding copy silently. Empty queues rejected navigation in all three repeat modes. Only Repeat All offered manual Next for one item and reset it from 500 to 0 ms. Player-transport also verified automatic Repeat One and All, manual Next during Repeat One and cancellation on Stop. A stale drag left the new duplicate untouched.

On Linux x64 in a private D-Bus session, restore three copies of a six-second 440 Hz WAV with Repeat All and a 1,800 ms sequential fade. MPRIS Next then Previous kept t1 at measured intervals of 21, 108 and 620 ms. Next twice selected t3 at 34, 119 and 630 ms. Two Previous commands returned to t1. Stop prevented a pending skip. PulseAudio null sink monitor captures (600 ms, mono 44.1 kHz signed 16-bit) measured RMS 1,026.02 on the manual return (t1, deck A, generation 7, 371 to 1,021 ms) and 884.30 on automatic advance (t2, deck B, generation 8, 278 to 835 ms). Both produced decoded PCM without a corrective seek or focus request.

Using the [non-seekable HTTP fixture](tests/live-previous.py), Previous was unavailable on the first stream at 3,186 ms. From the second stream at 261 ms it returned to the first. The automated case returned to a local MP3 after 3,100 ms of live playback. This covers host behavior for #82, #84, #86 and #88. [Physical Android controls](MANUAL_TESTS.md#5-manual-controls-and-natural-end) remain open under 3.7. Android CI verifies the build only.

At [fa8cc9f](https://github.com/YoungLionOrganization/Music-Player/commit/fa8cc9f8d7613bc191dfac60e94ca6f6e87bd0f9), Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 70/70 in 235.58 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 without an audio server passed all six executions of `ctest --test-dir build -R '^(player-navigation|shell-session)$' --repeat until-fail:3 --output-on-failure`. [Delivery CI](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53107935671) passed all nine jobs. Player-navigation, player-transport and shell-session passed on Linux, Windows and macOS on x64 and ARM64.

## MP-20 Queue group access

On 29ac43d the [queue-scale fixture](tests/player-queue.cpp) required a complete snapshot to count groups. The bundled dialog also bound its model to that snapshot. [836335d](https://github.com/YoungLionOrganization/Music-Player/commit/836335dd676d364ebafff71467eb0d74cbc96f1c) uses binary search on published group ends, including repeated ends for empty links. [89e94f1](https://github.com/YoungLionOrganization/Music-Player/commit/89e94f11f227e6984bc599dadb8ad1d25ebb994c) reads each visible group individually. [Shell-session](tests/shell-session.cpp) opened the dialog, clicked the down arrow, switched to German and checked the section key and group name. Adding and removing a linked copy refreshed the count without changing the number of groups. Both explicit plugin snapshots remain available.

On Linux x64 with Qt 6.8.3 Release and no audio server, restore 12,000 one-track groups referencing one six-second 16 kHz mono WAV. The baseline took 77,048 µs to check removal permission once per row and 11,697 µs to build the group snapshot. After indexing, `ctest --test-dir build -R '^queue-scale$' -V --repeat until-fail:3` gave these results in three separate processes.

| Operation | Run 1 | Run 2 | Run 3 |
| --- | ---: | ---: | ---: |
| Check 12,000 permissions (µs) | 2,641 | 867 | 754 |
| Read and compare 1,000 individual groups from the end (µs) | 1,252 | 867 | 1,146 |
| Explicit full group snapshot (µs) | 78,500 | 27,375 | 16,616 |
| Restore Player (ms) | 289 | 335 | 213 |
| Move the last group to the front, including save (ms) | 91 | 412 | 45 |

The lookup timings exclude edits and persistence. Full snapshots still allocate every row. Entry 12,000 stayed on generation 1 during each move and advanced from 128 ms to 448, 640 and 256 ms respectively with decoded RMS above 0.129. The slow move and restore costs remain relevant to 5.7.2 and 5.7.3.

In a private Linux D-Bus session, 12,000 one-track groups shared a six-second 440 Hz WAV. MPRIS Play started t11999 from Stopped. Automatic advance selected t12000. Paused Previous and Next preserved pause. Play resumed t12000. Deck A produced PCM on generations 1, 2 and 4 with no focus request or corrective seek. Position advanced from 278 ms to 2,321, 2,321 and 2,136 ms respectively. Each 600 ms PulseAudio null sink capture measured RMS 1,432.77 (mono signed 16-bit at 44.1 kHz). Physical audio and real Android library performance remain unverified.

At [00543c6](https://github.com/YoungLionOrganization/Music-Player/commit/00543c6ccf9ff067a97ae8b2347b896c0db01bc1), Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 71/71 in 224.35 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 passed three runs each of queue-scale, queue-groups, queue-identity and shell-session. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53120589494) passed, including queue-scale, queue-groups and shell-session on Linux, macOS and Windows on x64 and ARM64. Android CI verified the build.

## MP-21 Queue construction

[Delivery 7eb6a08](https://github.com/YoungLionOrganization/Music-Player/commit/7eb6a0852c1fa2b6ba6357417b59732aad885429) covers 5.7.2. [Player](src/Player.cpp) prepares a single cancellable selection and indexes occurrence IDs and first URLs (67b4ba3). [The bundled picker](MusicPlayerContent/PlayerShell.qml) exposes cancellation (5c2c4b0). [The queue model](src/TrackListModel.h) notifies the known repaired row (7eb6a08). The [player tests](tests/player-queue.cpp) check ordered duplicates, invalid input, concurrent edits, shuffle, linked groups, replacement, cancellation, clear, shutdown and repair. [Shell-session](tests/shell-session.cpp) covers picker acceptance and cancellation while paused.

On Linux x64 with Qt 6.8.3 Release, FFmpeg 7.1 and no output device, the original picker path on 579712f took 6,263 µs including conversion to the synchronous list. It published 12,003 rows before returning. The fixture plays one 12-second mono WAV at 16 kHz, then adds 12,000 distinct local paths and two copies of the WAV, skipping one invalid URL. The paths simulate selection size without decoding 12,000 files.

Ten runs of `ctest --test-dir build -R '^queue-build$' -V` (three then seven with `--repeat until-fail`) returned with one original row and published exactly once. Entry 1 stayed on generation 1 and advanced from 128 ms to 192–448 ms with decoded RMS above 0.129.

| Measurement | Median | Range |
| --- | ---: | ---: |
| Typed C++ dispatch | 70 µs | 47–8,882 µs |
| Time to queueChanged | 18 ms | 10–307 ms |
| Time to idle including settings work | 33 ms | 25–342 ms |
| Longest event gap with a 5 ms timer | 13.5 ms | 10–47 ms |
| RSS increase at idle | 2,724 KiB | 2,700–2,728 KiB |
| Pause during a second selection | 52.5 µs | 30–576 µs |

These timings include scheduling variation. RSS samples exclude peak allocation. Shuffle updates and settings work still run on the GUI thread. Persistence remains open under 5.7.3.

With Qt 6.8.2 and FFmpeg 7.1.5, a temporary offscreen shell-session probe sent MPRIS Play on stopped t12 and accepted 12,000 copies of its 20-second 440 Hz WAV with shuffle on. The picker handler returned in 1,945 µs. After 115 ms the queue held 12,001 rows, still on t12, advancing from 512 to 576 ms. Next reached t844. Pause then Previous returned to paused t12. Deck B emitted PCM on generations 13 and 14. Three 600 ms PulseAudio null sink captures around the append and after Next measured RMS 1,499.87–1,499.89 (mono signed 16-bit, 44.1 kHz).

Separately, restoring 12,000 one-track groups with a six-second WAV and sending MPRIS Play on t11999 advanced automatically to t12000. Paused Previous and Next retained pause. Play resumed t12000. Deck A produced PCM on generations 1, 2 and 4. All three captures measured RMS 1,432.77. Neither probe issued a corrective seek. Physical output and Android provider workloads remain unverified.

Linux x64 Qt 6.8.2 passed 72/72 in 240.10 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 Release passed three runs each of queue-build, queue-failures, queue-groups, queue-identity and shell-session. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53133423709) passed. The logs confirm queue-build and shell-session on Linux, Windows and macOS for both x64 and ARM64. Android CI verified the ARM64 build.

## MP-22 Queue persistence

[Delivery 9a91859](https://github.com/YoungLionOrganization/Music-Player/commit/9a91859ad07f2e413f3432e37055aa42298060dd) completes 5.7.3. Together with [group access](#mp-20-queue-group-access) and [queue construction](#mp-21-queue-construction), it covers 5.7. The [player](src/Player.cpp) coalesces automatic checkpoints at 256 tracks or groups (52afb9a). One dedicated worker serializes a shared snapshot. Further edits stay in the player until the next write. Explicit saves, suspension, clear and shutdown can wait for storage. The settings format is unchanged. Interrupted writes and recovery remain open under 5.8.

In [slow-checkpoint](tests/player-queue.cpp) the test backend holds the first 12,000-row write during eight appends. The two writes ran off the application thread and the second recorded 12,008 rows. Clear left an empty checkpoint (e29308e). Saturating the shared pool with a simulated scan prevented the first write from starting within four seconds. After 3fa6517 the same test passed with the pool occupied.

On Linux x64 with Qt 6.8.3 Release and FFmpeg 7.1 without an output device, queue-persistence starts a 15-second WAV, appends 12,000 distinct local paths and adds five copies of the WAV. At 255aaa4 the six calls took 63,063 µs in one run and settings already held all 12,006 rows on return. At delivery, `ctest --test-dir build -R '^queue-persistence$' -V --repeat until-fail:5` showed one previously saved row on return and the full queue at the automatic checkpoint.

| Five runs | Median | Range |
| --- | ---: | ---: |
| Synchronous edits including model updates | 35,408 µs | 18,983–44,526 µs |
| Start of edits to observed file growth | 153 ms | 87–366 ms |
| Longest event gap including edits, 5 ms timer | 43 ms | 24–50 ms |

The INI file grew from 324 to 493,409 bytes each time. These are file sizes, not physical device write counts. Entry 1 stayed on generation 1 and advanced from 128 ms to 192–512 ms with decoded RMS above 0.129. After an explicit save and clear, a new queue was closed with a pending append. A fresh process restored 12,003 rows, an empty link, a linked duplicate pair, a manual group and index 1 at 750 ms without autoplay.

Linux x64 Qt 6.8.2 with FFmpeg 7.1.5 passed 74/74 in 253.74 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 Release passed three runs each of slow-checkpoint, queue-persistence, queue-clear, queue-build, queue-scale, queue-groups and shell-session.

In a temporary offscreen [shell-session](tests/shell-session.cpp) probe with a private D-Bus session, MPRIS Play started stopped t12 on deck B. The picker appended 12,000 copies of its 20-second 440 Hz WAV with shuffle on. Position advanced from 512 ms at dispatch to 576 ms at publication (120 ms) and 704 ms when the 445,083-byte file appeared (217 ms). Next selected t8833. Pause then Previous returned to paused t12. Generations 13 and 14 produced PCM. Three 600 ms PulseAudio null sink captures measured RMS 1,499.88 (mono signed 16-bit, 44.1 kHz).

Separately, restoring 12,000 one-track groups sharing a six-second WAV and sending MPRIS Play on t11999 advanced automatically to t12000. The settings file held index 11999. Paused Previous and Next retained pause. Play resumed t12000. Deck A produced PCM on generations 1, 2 and 4 with RMS 1,432.77 in each capture. Neither probe issued a corrective seek. Physical output and Android lifecycle behavior remain unverified.

[Delivery CI](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53146558379) passed across all nine jobs, including the Android ARM64 build. Both checkpoint tests passed on x64 and ARM64 Linux, macOS and Windows. [Linux x64 initially missed a late append blend](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53146558379/job/164575994197) in the existing two-row player-transport test. Five local Qt 6.8.3 Release repetitions with PulseAudio and the [unchanged Linux x64 rerun](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53146558379/job/164595706293) passed. The cause of the first miss remains unconfirmed.

## MP-23 Queue checkpoint recovery

[Delivery fb1f681](https://github.com/YoungLionOrganization/Music-Player/commit/fb1f681ff6d8ce69b1efda3eb27043ee71c72ff0) covers 5.8. The 5.0 parent combines this result with the MP-14 through MP-22 evidence linked under 5.1–5.7. [Player](src/Player.cpp) and [QueueCheckpoint](src/QueueCheckpoint.h) migrate legacy settings and commit a single versioned value (58e673c, 4f375b8). Older readers receive filtered mirrors. The stored selection uses the surviving occurrence order. If the selected URL is omitted, its offset is discarded.

In [queue-recovery](tests/player-queue.cpp) on cefd0f6, six legacy rows including synthetic user information, a query and a fragment restored at index 2. At delivery the same settings retained three rows, including a plain HTTPS stream, with the second local copy at index 1 and 850 ms. The fixture checks both synchronous and worker saves, stale mirrors, omitted selection, corrupt rows, empty and unsupported checkpoints and unrelated preferences. Private URLs remain usable in the live queue. This policy covers queue storage. Secrets in arbitrary paths, saved playlists, history, exports and logs still need the separate 18.1 review.

The crash-checkpoint test uses three processes and a custom QSettings file backend. One saves two copies of a WAV. The next exits with code 23 during a partial write while clearing. The third restores the second occurrence at 1,200 ms without autoplay. Atomic file replacement already passed on the baseline. The versioned value now also prevents mixing the selection from one save with rows from another. File backend tests do not qualify a power loss, a native registry failure or Android process death.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 76/76 in 227.99 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 Release with system FFmpeg passed three runs each of queue-clear, slow-checkpoint, crash-checkpoint, queue-recovery, queue-persistence, queue-scale, queue-groups, shell-session and session-restore. WAV, FLAC, MP3 and M4A each resumed from 2,500 ms on Play. The 12,006-row INI fixture occupied 1,022,862 bytes with compact UTF-8 rows versus 2,276,018 in the initial versioned implementation and 493,409 before versioning. Compatibility fields account for extra storage. End-to-end checkpoint times were 194, 105 and 101 ms with maximum event gaps of 30, 30 and 16 ms.

In a private Linux D-Bus session, 12,000 one-track groups shared a six-second 440 Hz WAV. MPRIS Play started t11999 and advanced automatically to t12000. Paused Previous and Next retained pause. After resuming, pausing and allowing the save to finish, the probe killed the process at 2,229 ms. A new process opened t12000 stopped at 2,229 ms. Play advanced to 3,436 ms. Deck A emitted PCM on generations 1, 2 and 4 before restart and generation 1 afterwards. All four 600 ms PulseAudio null sink captures measured RMS 1,432.77 (mono signed 16-bit, 44.1 kHz).

In a temporary offscreen [shell-session](tests/shell-session.cpp) probe, the bundled picker appended 12,000 duplicates while t12 played a 20-second WAV on deck B. The queue reached 12,001 rows at 53 ms and the settings file grew at 146 ms. Position advanced from 512 to 640 ms. MPRIS Next selected t8916 with shuffle on. Pause then Previous returned to paused t12. Generations 13 and 14 produced PCM and all three captures measured RMS 1,499.87. Neither probe issued a corrective seek. Physical audio and Android lifecycle tests remain open.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53167731012) passed. The job logs confirm crash-checkpoint, queue-recovery and queue-persistence on Linux, macOS and Windows for x64 and ARM64. Android CI verified the ARM64 build.

## MP-24 Linux output routing

[Delivery 06aebf8](https://github.com/YoungLionOrganization/Music-Player/commit/06aebf848a15d764ddcd36bbe06d76b655ea4481) covers 4.1.1. On 1a93519 the first regression probe saw the old deck route inside `outputsChanged` on Qt 6.8.2 and 6.8.3. Restart returned to row zero despite an available explicit selection. During diagnosis a change away from a pinned default left Qt reporting the selected sink while its monitor measured zero. Qt 6.8 also omitted the event for removal of a non-default sink.

In 0c8a021 [Player](src/Player.cpp) updates both outputs before notifying observers and rebinds the audio sinks when PulseAudio moves a pinned stream. [PulseOutputWatch](src/PulseOutputWatch.h) observes removal while an output is selected. Linux builds with libpulse store a fingerprint of the selected device ID. The [private PulseAudio fixture](tests/output-routing.py) runs [four player processes](tests/player-queue.cpp) with temporary settings. Reproduce with `ctest --test-dir build -R '^output-routing$' -V --repeat until-fail:3` and the [software prerequisites](MANUAL_TESTS.md#additional-hardware-checks--pending).

On Linux x64 with PulseAudio 17, Qt 6.8.2 and FFmpeg 7.1.5, all three runs passed. In the first run, the 16 kHz mono WAV progressed on entry index 0, generation 1 after switching to 48 kHz (S16 monitor RMS 1125.32). Manual Next to the duplicate started a ten-second crossfade at index 1, generation 2. Switching the default to 44.1 kHz and selecting 48 kHz explicitly gave RMS 1076.22 and 1077.81 with both gains positive and their sum 0.375. The pinned row moved from 3 to 2. Restart restored the same sink. Changing the default away from it gave RMS 1124.61 on the pinned monitor. Removing it gave RMS 1095.77 on the default monitor with the same entry and generation. Reconnecting preserved pause and position. Returning to system routing and startup without the chosen sink cleared the preference.

The [bundled selector test](tests/shell-session.cpp) in 8cab044 used Down and Up during playback. On Qt 6.8.3 Release, `ctest --test-dir build -R '^(shell-session|output-routing)$' -V --repeat until-fail:3` passed all repetitions with FFmpeg 7.1. The selector kept entry 2 and gain 0.375 while decoded samples and position advanced. Full Qt 6.8.2 desktop CTest passed 77/77 in 241.11 seconds with `ctest --test-dir build -j1 --output-on-failure`.

In a private Linux D-Bus session, 12,000 one-track groups shared a six-second 440 Hz WAV. MPRIS Play started t11999. Switching the default to Other gave 743–2879 ms and RMS 1433.45. Automatic advance to t12000 and switching back to Primary gave 557–2786 ms and RMS 1432.77. Paused Previous and Next preserved pause. Play progressed from 185 to 2321 ms with RMS 1432.77. Deck A reported first PCM and position for generations 1, 2 and 4 with focus request 0. Restart reopened t12000 stopped at 2414 ms. Play reached 4550 ms without a corrective seek.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53182374933) passed. Linux x64 and ARM64 each passed 77/77 including output-routing. All six desktop jobs passed shell-session. Android built for ARM64. These monitor readings establish software output only. PipeWire, acoustic continuity, physical disconnects and native routing remain open under 4.1.2 and [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5).

## MP-25 Interrupted transition gains

[Delivery 02f1c6d](https://github.com/YoungLionOrganization/Music-Player/commit/02f1c6dcc89366362e0545c66ce009484fe28f2e) covers 4.3.1. On f6a5ab7, cancelling a crossfade by seeking kept the incoming gain low. Repeating the unchanged master setting immediately afterwards raised that output from 0.012112 to 0.7 in one call. In 9b71d69 [Player](src/Player.cpp) keeps increases on the recovery timer and applies reductions immediately. The next regression exposed early termination at a master of 0.000008. Changes d2e362d and a3a3a45 use output precision for the endpoint and handle a step that rounds to zero.

The [transition-recovery test](tests/player-queue.cpp) plays three copies of an eight-second, 16 kHz mono PCM WAV with a 1,000 ms transition. At delivery, the first Linux run preserved gains of 0.014973, 0.0106672 and 0.0103639 across repeated volume commands in Crossfade, Mix and Fade. Raising the master to 0.9 left the active gain unchanged. Reducing it to 0.45 halved the gain immediately. The largest subsequent increase was 0.045 and final gains were 0.45 and zero. The test also verified rapid Next and Previous, seek, disabling effects, immediate pause, stop, mute and simulated focus loss. The [envelope test](tests/track-transition.cpp) checked smooth endpoints, attenuation order and headroom at 1,000 positions per mode.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 78/78 in 215.42 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed three repetitions of `ctest --test-dir build -R '^(shell-session|track-transition|transition-recovery|player-transport)$' -V --repeat until-fail:3`. In the first [shell run](tests/shell-session.cpp) the Right key raised the selected master from 0.375 to 0.475 without changing the instantaneous gain of 0.000489179. The same entry reached 0.475 as position advanced from 64 to 192 ms.

In an isolated D-Bus session, MPRIS Play started a 44.1 kHz MP3 at 440 Hz. With master 0.7 and a one-second crossfade, Next started a 48 kHz FLAC at 660 Hz. Another Next at 288 ms selected a 44.1 kHz WAV at 880 Hz. Previous returned to the FLAC and automatic advance selected the WAV again. The t1, t2, t3, t2, t3 sequence reported first PCM and position on decks A, B, A, B, A for generations 1–5 with focus request zero. PulseAudio software monitor captures of the generated tones (600 ms, mono 44.1 kHz S16) measured 880 Hz after manual and automatic advance, each at RMS 1432.77 from 1393 to 2043 ms. Previous yielded 660 Hz at RMS 1432.96 from 1440 to 2112 ms. No corrective seek was used.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53195946618) passed. All six desktop logs confirmed all four focused tests. Android CI built ARM64. Physical output, audible crackle and underruns remain open under 4.2, 4.3.2 and [#89](https://github.com/YoungLionOrganization/Music-Player/issues/89). See the [device procedure](MANUAL_TESTS.md#additional-hardware-checks--pending).

## MP-26 Automatic transitions after queue edits

[Delivery 564bfe9](https://github.com/YoungLionOrganization/Music-Player/commit/564bfe954ac78a564f2b6223014116bc2dad5662) covers 4.6.1. On 02125d2, appending a track at 1,152 ms of a two-second recording already worked in Fade, Crossfade and Mix. After a missing WAV failed to load, moving a playable track into the next row at 1,280 ms left all three modes at one attempt. Playback advanced directly. In ba22fa9 [Player](src/Player.cpp) tracks the attempted queue entry by ID and checks the successor after edits. A second regression showed that selecting the current entry could restart a cancelled Fade. Change 96b18a9 distinguishes explicit cancellation from an edit that interrupts preparation.

The [transition-edits tests](tests/player-queue.cpp) used two- and five-second 16 kHz mono WAVs, master 0.375, automatic transitions on, manual transitions off and a one-second window. The append, move and removal sequence at 128 ms and a single append at 1,152 ms each produced one preparation. Moving a replacement or removing the missing entry at 1,280 ms produced two attempts including the failure. After restoring the missing file, an unrelated reorder kept the count at one. Moving a second occurrence of that URL into the next row triggered a second attempt. At 1,792 ms only 208 ms remained, so playback advanced directly with zero preparations. Edits preserved the current entry, generation and position. Each advance reached row 1 past 100 ms with one generation increment. Cancelling a pending Fade with `playAt(0)` kept the original entry playing past 1,500 ms without another attempt.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 81/81 in 235.70 seconds with `ctest --test-dir build -j1 --output-on-failure`. All three modes passed three repetitions of `ctest --test-dir build -R '^transition-edits-' -V -j3 --repeat until-fail:3`. Qt 6.8.3 Release with FFmpeg 7.1 passed all eight tests three times with `ctest --test-dir build -R '^(transition-edits-.*|player-navigation|player-transport|queue-groups|shuffle-history|shell-session)$' -V --repeat until-fail:3 -j2`.

A temporary [shell-session](tests/shell-session.cpp) probe ran the bundled shell offscreen with private D-Bus and PulseAudio, master 0.7 and a 1,800 ms crossfade. The local queue held eight-second generated tones with a missing WAV after the first entry. MPRIS Play started t12 (44.1 kHz MP3). The missing file failed at 6,295 ms. Clicking “Remove from queue” on its row at 6,582 ms started preparation at that position. Playback advanced automatically to t14 (48 kHz FLAC). MPRIS Next selected t15 (44.1 kHz WAV), Previous returned to t14 and Pause stopped progress at 2,880 ms. Decks A, B, A, B reported first PCM and position for generations 14–17 with focus request zero and no corrective seek.

PulseAudio monitor samples (600 ms, mono 44.1 kHz S16) measured 440 Hz at RMS 1361.66 on t12 (156–2,272 ms), 660 Hz at RMS 1432.95 on t14 (1,824–2,496 ms), 880 Hz at RMS 1432.77 on t15 (2,229–2,879 ms) and 660 Hz at RMS 1432.95 on return (2,112–2,880 ms).

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53210216551) passed. All six desktop logs confirmed transition-edits-1 through -3, player-navigation and shell-session. Android CI built ARM64. Physical listening remains open under 4.2 and 4.3.2. Transition preferences and Android provider checks remain open under 4.6.2.

## MP-27 Independent transition preferences

[Delivery 8939054](https://github.com/YoungLionOrganization/Music-Player/commit/893905408a4c35449d60776775707851e80580dc) covers 4.6.2.1. On 0d45960, enabling the other switch interrupted all six automatic and manual cases. Fade lost its pending handoff at 1,024 ms for automatic playback and 128 ms for Next. Crossfade and Mix ended as soon as the incoming entry became active. In 3a68a72 [Player](src/Player.cpp) checks which action started the transition before cancelling it.

The [transition-preferences test](tests/player-queue.cpp) plays two- and five-second 16 kHz mono WAVs at master 0.375. Fresh processes restored Fade, 1,000 ms and both opposite pairs of switch values without autoplay. In each mode, enabling and disabling the unrelated switch preserved the entry, position and both gains. Each handoff advanced one generation and ended at gains zero and 0.375. In 34d499d, transition-fallback checked cancellation by the matching switch, direct Next and natural advance, and direct advance from a 750 ms WAV. With Crossfade enabled, stream-recovery verified direct advance from a loopback HTTP WAV, Previous back to the stream and Next to the local file.

A temporary [shell-session](tests/shell-session.cpp) probe on 3a68a72 used the bundled shell offscreen, private D-Bus and PulseAudio, eight-second generated tones, master 0.7 and a 1,800 ms crossfade. MPRIS Play started t12 (44.1 kHz MP3). During automatic advance to t13 (48 kHz FLAC), clicking the manual switch off and on kept position at 288 ms. During MPRIS Next to t14 (44.1 kHz WAV), disabling automatic transitions kept position at 278 ms. Previous returned to t13 and Pause held at 2,688 ms. Decks A, B, A, B reported first PCM and position for generations 14–17 with focus request zero. After each handoff the outgoing deck was stopped with an empty source and zero gain.

PulseAudio monitor captures (600 ms, mono 44.1 kHz S16) measured 440 Hz at RMS 1361.66 on t12 (156–2,298 ms), 660 Hz at RMS 1432.95 on t13 (1,920–2,496 ms), 880 Hz at RMS 1432.77 on t14 (2,043–2,693 ms) and 660 Hz at RMS 1432.95 on return (2,016–2,688 ms). No corrective seek was used.

[Both Windows jobs on 648ade0](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53224061724) reported 25 crashes each. With GCC `-fstack-reuse=none -fstack-usage` and `ulimit -s 1024`, transition-preferences, transition-fallback and queue-groups crashed on Linux. Moving the three new test players to the heap in 8939054 reduced the main stack frame from 897,696 to 679,568 bytes. All three passed under the same limit.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 83/83 in 252.78 seconds with `ctest --test-dir build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed three repetitions of all eight checks in 113.72 seconds with `ctest --test-dir build -R '^(transition-fallback|transition-preferences|transition-recovery|transition-edits-.*|stream-recovery|shell-session)$' -V --repeat until-fail:3 -j2`.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53225969756) passed. All six desktop logs confirmed transition-preferences, transition-fallback, stream-recovery and shell-session. Android CI built ARM64. Physical listening and Android MediaStore and SAF playback remain open under 4.2, 4.3.2 and 4.6.2.2.

## MP-28 Unusable local preloads

[Delivery d324b45](https://github.com/YoungLionOrganization/Music-Player/commit/d324b4576426536bdd3c3c0c77c2c0cca0b3077d) covers 4.5.1. On b54a796 the missing MP3 from [#87](https://github.com/YoungLionOrganization/Music-Player/issues/87) already preserved the outgoing tail. A video-only MP4 named video.m4a exposed a separate failure. Crossfade and Mix left the current entry at 966 of 1,828 ms. Fade reduced its gain to zero. All three advanced past the unusable row. Off let the video clock run. In 07f712c [Player](src/Player.cpp) rejects local video-only preparation and checks the deck and generation before reporting a deferred failure on the selected row.

The [preload-failure tests](tests/player-queue.cpp) use a generated 1.8-second stereo 44.1 kHz MP3, an unusable entry and a three-second WAV. Off, Fade, Crossfade and Mix each exercised a missing MP3, corrupt MP3, unreadable WAV and video-only file with a 1,000 ms window. On Linux, all 16 automatic cases reached 1,828 ms at gain 0.375. Off made no speculative attempt and each enabled mode made one. Manual Next left the outgoing track at 104 ms. Each failure marked row 1 and stopped after one generation change. In f59cb30 the tests observed another 200 ms without an automatic retry. Explicit Play reopened the video-only entry once. Next then Play progressed on row 2.

A temporary [shell-session](tests/shell-session.cpp) probe at 07f712c ran the bundled shell with private D-Bus, PulseAudio, a 1,800 ms crossfade and master 0.7. MPRIS Play started t12, an eight-second 440 Hz MP3. Automatic preparation failed at 6,269 ms. The MP3 reached EndOfMedia at 8,045 ms and playback stopped on t13. The shell Next and Play buttons started t14, a 660 Hz FLAC. MPRIS Previous at 2,400 ms stopped on t13 again. MPRIS Next and Play returned to t14 and Pause held at 2,208 ms. Deck A reported first PCM and position for generations 14, 16 and 18 with focus request zero. Generations 15 and 17 reported the missing audio track.

PulseAudio monitor captures (600 ms, mono 44.1 kHz S16) measured 440 Hz at RMS 1361.68 initially and 1361.61 after the failed preparation (6,635–7,209 ms). Recovery yielded 660 Hz at RMS 1432.96 through the shell and 1432.97 through MPRIS. No corrective seek was used.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 87/87 in 310.50 seconds with `ctest --test-dir build -j1 --output-on-failure`. The Qt 6.8.3 Release environment initially loaded decoder libraries without an MP3 encoder into the fixture generator. Running system FFmpeg with LD_LIBRARY_PATH unset for generation alone kept playback on Qt's FFmpeg 7.1. All ten tests passed three repetitions in 94.97 seconds with `ctest --test-dir build -R '^(preload-failure-.*|transition-preferences|transition-fallback|player-transport|player-mp3-artwork|queue-failures|shell-session)$' -V --repeat until-fail:3 -j3`.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53236984111) passed. Both Linux architectures passed 87/87 including the four new cases and MP3 artwork. All six desktop jobs passed player-transport and shell-session. The Windows and macOS runs omitted the FFmpeg-generated cases. Android CI built ARM64. Slow providers and delayed callbacks remain open under 4.5.2. Physical Android playback and listening remain unverified.

## MP-29 Deferred handoff commands

[Delivery 124f16f](https://github.com/YoungLionOrganization/Music-Player/commit/124f16f6a08f9a63057bbcb1ec3d9a4454be2735) covers 4.5.2.1. On f303def, after a manual skip to a missing WAV in Fade, the deferred failure replaced Pause and Stop with a load of row 1. It also replaced a new selection of row 2 and reported row 1 in a cleared queue. In 91d8d66 [Player](src/Player.cpp) retires the preparation first, rechecks intent, interruption, generation and the attempted successor after notifying controllers, then looks up the surviving destination by entry ID. Clearing publishes stopped intent before notifying controllers.

The [handoff-commands test](tests/player-queue.cpp) places the missing file between five- and four-second 16 kHz mono WAVs. For Fade, Crossfade and Mix with an 800 ms manual window, a controller issues each command synchronously on transition or state notification. All 15 cases passed. Pause held row 0 at 128 ms and Stop at zero, both in the original generation. Clear left no entry. None of the three restarted in 300 ms. Selecting row 2 advanced one generation and reached 384 ms in Fade and 768 ms in Crossfade and Mix. A user seek to 1,500 ms reached 1,628 ms on the same entry and generation.

A temporary [shell-session](tests/shell-session.cpp) probe used private D-Bus and PulseAudio with master 0.7 and a 1,800 ms crossfade. MPRIS Play started t12 (eight-second 440 Hz MP3, 44.1 kHz). MPRIS Next attempted the missing WAV. Clicking Pause in the bundled shell on cancellation held t12 at 1,750 ms in generation 14. MPRIS Play resumed it. Automatic preparation failed at 6,269 ms. The MP3 reached EndOfMedia at 8,045 ms before t13 failed in generation 15. Shell Next and Play started t14 (660 Hz FLAC, 48 kHz) in generation 16. MPRIS Pause held at 864 ms. Deck A reported first PCM and position for generations 14 and 16 with focus request zero. No corrective seek was used.

A recorder opened after Pause initially measured RMS 896.69 despite stationary position. Continuous capture from before Play (mono 44.1 kHz S16, 20 ms blocks) showed RMS zero for 600 ms after one second for both ordinary Pause and Pause during the failed skip. Under concurrent test load one tail sample measured 425 Hz. Three isolated repeats with 60, 60 and 10 ms requested monitor latency measured 440 Hz on t12 before and after failed preparation and 660 Hz on t14. Last nonzero blocks arrived 76, 75 and 91 ms after ordinary Pause and 107, 124 and 115 ms after Next with shell Pause. In the first repeat the tail measured RMS 1361.60 at 6,713–7,366 ms and recovery measured 1432.97. These measurements cover software output only.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 88/88 in 353.39 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed all ten tests three times in 109.03 seconds with `ctest --test-dir ../mp12qt683 -R '^(handoff-commands|preload-failure-.*|queue-clear|player-navigation|transition-recovery|player-transport|shell-session)$' -V --repeat until-fail:3 -j3`. As in MP-28, only fixture generation used system FFmpeg with LD_LIBRARY_PATH unset.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53249323583) passed. All six desktop jobs passed handoff-commands, player-transport and shell-session. Both Linux targets passed 88/88 including preload-failure-0 through -3. Android CI built ARM64. Slow providers, delayed starts, ends and route changes remain open under 4.5.2.2. Physical Android playback and listening remain unverified.

## MP-30 Early overlap end

[Delivery f2527e4](https://github.com/YoungLionOrganization/Music-Player/commit/f2527e43d1a50a5ebaf571f7e593a6cc46e02da2) covers 4.5.2.2.1. On 4fdcce5 a short recording ended while a transition was active. A controller issued Next during retirement and selected row 2. The old end handler then advanced to row 3. Selecting row 0 instead landed back on row 1. Both errors reproduced in Fade, Crossfade and Mix. In 8932c48 [Player](src/Player.cpp) checks the active deck and entry generation after notifying controllers before handling the end.

The [overlap-end tests](tests/player-queue.cpp) use a six-second WAV at rows 0, 2 and 3 and a 1.6-second WAV at row 1, both mono 16 kHz. Manual Next starts a 3,600 ms transition at 0.5×. Increasing speed to 2× after handoff lets row 1 reach 1,600 ms during the transition. All 12 cases passed. Ordinary end and Next each reached row 2 in one generation change from row 1. Selecting row 0 preserved the original occurrence. Each destination progressed past 100 ms. Pause held row 1 without restarting for 300 ms.

A temporary [shell-session](tests/shell-session.cpp) probe ran the bundled shell offscreen with private D-Bus and PulseAudio, master 0.7 and a five-second crossfade. MPRIS Play started t12 (440 Hz MP3, 44.1 kHz). MPRIS Next at 888 ms started t13 (660 Hz FLAC, 48 kHz). With Rate set to 2, t13 reached EndOfMedia at 4,000 ms during overlap. Clicking the shell Next button from the retirement notification selected t14 (990 Hz WAV, 44.1 kHz) once. Returning Rate to 1 and pausing through MPRIS held t14 at 1,578 ms. Decks A, B and B reported first PCM and position for generations 14, 15 and 16 with focus request zero. No corrective seek was used.

The continuous mono 44.1 kHz S16 monitor measured 440 Hz at RMS 1361.66 and 990 Hz at RMS 1432.77 over 600 ms each. During overlap a 300 ms sample contained both 880 Hz and 1,320 Hz at double speed on this backend. An initial run used 880 Hz for t14. Repeating with 990 Hz distinguished t14 from the outgoing tone at double speed.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 91/91 in 381.83 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed nine tests three times in 83.16 seconds with `ctest --test-dir ../mp12qt683 -R '^(overlap-end-.*|handoff-commands|player-navigation|transition-recovery|player-transport|playback-speed|shell-session)$' -V --repeat until-fail:3 -j3`.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53261243549) passed. All six desktop jobs passed overlap-end-1 through -3, handoff-commands, player-transport and shell-session. Both Linux targets passed 91/91. Android CI built ARM64. Delayed callbacks across deck reuse and routing, slow providers and physical Android output remain open under 4.5.2.2.2.

## MP-31 Rapid skips and deck reuse

[Delivery dc319bb](https://github.com/YoungLionOrganization/Music-Player/commit/dc319bb540de53733d1ed78fd9ae2c93743ef9fd) covers 4.5.2.2.3. On b9afdeb, clearing the queue during the second skip crashed all three transition modes. The pending request used a row that no longer existed after retirement notifications. Moving the destination or selecting a different occurrence still landed on row 2. Pause and Stop left another transition pending. In f361639 [Player](src/Player.cpp) checks for intervening commands and generation changes before reusing the deck and looks up the destination by occurrence ID. An intermediate fix missed Pause followed by immediate Play in all three modes. Suspending playback now invalidates the old request even after resume.

The [deck-reuse tests](tests/player-queue.cpp) queue four occurrences of a six-second mono 16 kHz WAV. With a 600 ms transition and automatic transitions off, two Next requests arrive before incoming PCM. A controller responds to the first preparation ending. All 30 cases passed across Fade, Crossfade and Mix. Two Next requests reached row 2. Moving the target to row 1 preserved its ID. A new selection reached row 3. Each advanced one generation. During 700 ms of observation, Pause held row 0 at 128 ms, Stop held it at zero and Clear left no entry. Immediate resume, reselecting the first occurrence and removing the destination kept the original generation advancing. A user seek to 1,500 ms reached 2,204 ms.

A temporary [shell-session](tests/shell-session.cpp) probe used private D-Bus and PulseAudio, master 0.7, eight-second local recordings and a 1,800 ms Fade. MPRIS Play started t12 (440 Hz MP3, 44.1 kHz). MPRIS Next triggered a second Next through the bundled shell. On retirement, the shell paused and the probe switched both outputs from Primary (44.1 kHz) to Other (48 kHz). The player held t12 at 1,201 ms in generation 14. MPRIS Play resumed t12. Automatic preparation at 6,269 ms advanced once to t13 (660 Hz FLAC, 48 kHz) in generation 15. MPRIS Pause held at 2,880 ms. Decks A and B reported first PCM and position with focus request zero. No corrective seek was used.

Continuous PulseAudio monitors sampled 600 ms windows of mono 44.1 kHz S16. Primary measured 440 Hz at RMS 1361.67 before the skips. Both monitors measured zero while paused. Other measured 440 Hz at RMS 1362.31 after resume and 660 Hz at RMS 1432.95 after automatic advance. Primary measured zero during both tracks on Other.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 94/94 in 364.41 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed 12 tests three times in 99.33 seconds with `ctest --test-dir ../mp12qt683 -R '^(deck-reuse-.*|overlap-end-.*|handoff-commands|player-navigation|transition-recovery|player-transport|output-routing|shell-session)$' -V --repeat until-fail:3 -j3`.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53273335786) passed. All six desktop jobs passed deck-reuse-1 through -3, player-transport and shell-session. Both Linux targets passed 94/94 including output-routing. Android CI built ARM64. Other late callbacks, slow providers and physical Android output remain open under 4.5.2.2.2.

## MP-32 Persistent mute

[Delivery e9277d4](https://github.com/YoungLionOrganization/Music-Player/commit/e9277d44279b85c53114198a1f6e7817b7341e07) covers 4.7.1. On 6230a19 the [player test](tests/player-queue.cpp) found no `toggleMute()` method and [shell-session](tests/shell-session.cpp) found no mute action. In c6dcb54 [Player](src/Player.cpp) saves the last positive master level alongside the effective volume. In aaca15e the [playback menu](MusicPlayerContent/PlayerShell.qml) uses the same master level as the volume slider.

The master-mute test used two occurrences of a three-second mono 16 kHz WAV. During manual Crossfade and automatic Mix at 1,200 ms, both deck gains went from positive to zero. After a second zero write the successor advanced from 0 to 1,152 ms in each case with one generation change. Unmute restored a combined gain of 0.375. Fresh processes opened two and 300 entries muted without autoplay. Unmute restored 0.25 and 0.625 respectively. A missing level and a stored value of 2 each fell back to 0.7. Space at 1,024 px in English and clicks at 360 px in Turkish changed 0.475 to zero and back without moving the paused entry or position.

A temporary shell-session probe used private D-Bus and PulseAudio, ten-second local tones, 1,800 ms Crossfade and 600 ms mono 44.1 kHz S16 monitor samples. MPRIS set volume to 0.375 and started t12 (440 Hz MP3, 44.1 kHz) on Primary. RMS was 729.46. The menu muted at 2,063 ms. Both decks switched from Primary (44.1 kHz) to Other (48 kHz) and MPRIS repeated zero. Successive samples on both monitors measured zero while position advanced from 2,533 to 3,840 ms. Menu Unmute at 5,067 ms restored 0.375 and Other measured 440 Hz at RMS 729.81.

Automatic advance reached t13 (660 Hz FLAC, 48 kHz) at RMS 767.56. MPRIS Next started t14 (990 Hz WAV, 44.1 kHz). MPRIS set zero during overlap and Other measured zero from 743 to 1,393 ms. Menu Unmute restored 0.375 at 2,693 ms and Other measured 990 Hz at RMS 767.54. Primary remained silent in both post-unmute samples. MPRIS Pause held t14 at 4,272 ms. Decks A, B and A reported first PCM and position in generations 14, 15 and 16 with focus request zero and no corrective seek.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 95/95 in 370.94 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed eight tests three times in 63.75 seconds with `ctest --test-dir ../mp12qt683 -R '^(master-mute|transition-preferences|transition-recovery|player-transport|output-routing|shell-session|queue-persistence|theme-ui)$' -V --repeat until-fail:3 -j3`.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53285827950) passed. All six desktop targets passed master-mute, shell-session, theme-ui and player-transport. Both Linux targets passed 95/95 including output-routing. Android CI built ARM64. [Physical recovery checks](MANUAL_TESTS.md) remain open under 4.7.2.

## MP-33 Replay at early overlap end

[Delivery a7b026e](https://github.com/YoungLionOrganization/Music-Player/commit/a7b026e40b2868c32c74ae2af0307672a3d2f5f6) covers 4.5.2.2.4. On 5c7b8e9, selecting the ending occurrence during transition retirement moved from row 1 to row 2 in Fade, Crossfade and Mix. Pause followed by immediate Play also advanced or started a new transition. The deck and generation stayed the same during these commands. In dde24f6 [Player](src/Player.cpp) stops the old playback deadline before notifying controllers and checks whether a command superseded the end.

The [overlap-end tests](tests/player-queue.cpp) use six-second and 1.6-second mono 16 kHz WAVs. Start at 0.5× with a 3,600 ms transition and increase to 2× when the short recording takes over. All 21 cases passed. Running `PlayerQueueTest --overlap-end` with modes 1, 2 and 3 kept row 1 and its generation on replay (128 ms), immediate resume (128–320 ms) and a requested seek to 400 ms (528–656 ms). Pause held at 1,600 ms. Natural end and Next reached row 2 once. Selecting the first occurrence returned to row 0.

A temporary [shell-session](tests/shell-session.cpp) probe used private D-Bus and a PulseAudio null sink, volume 0.7 and a five-second Crossfade. MPRIS Play started t12 (440 Hz MP3, 44.1 kHz). MPRIS Next at 862 ms and automatic preparation at 5,067 ms in separate runs reached t13 (four-second 660 Hz FLAC, 48 kHz). MPRIS set 2× during overlap. At 4,000 ms the bundled queue row replayed t13 from zero on deck B in generation 15. First PCM and position returned without a corrective seek. At playback position 192 ms the probe disabled automatic blending. MPRIS restored 1×. Natural end advanced once to t14 (990 Hz WAV, 44.1 kHz) in generation 16. MPRIS Pause held at 1,486 and 1,578 ms respectively. Focus request stayed zero.

In an initial manual run a 600 ms mono 44.1 kHz S16 monitor window estimated 643 Hz with short zero runs. In both subsequent runs the same check measured 660 Hz at RMS 1432.98 as t13 advanced from 960 to 1,632 ms. The initial MP3 measured 440 Hz and t14 measured 990 Hz. The cause of the short silences remains open under 4.2. Physical output and slow provider checks remain open under 4.5.2.2.2.

Linux x64 with Qt 6.8.2 and FFmpeg 7.1.5 passed 95/95 in 479.28 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed 12 tests three times in 141.05 seconds with `ctest --test-dir ../mp12qt683 -R '^(overlap-end-.*|deck-reuse-.*|handoff-commands|player-navigation|transition-recovery|player-transport|output-routing|shell-session)$' -V --repeat until-fail:3 -j3`.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53298659945) passed. All six desktop targets passed overlap-end-1 through -3, player-transport and shell-session. Both Linux targets passed 95/95 including output-routing. Android CI built ARM64. Android device playback remains unverified.

## MP-34 Stereo output regression

[Delivery 32e4665](https://github.com/YoungLionOrganization/Music-Player/commit/32e46657293c06ddf193bd6b8a5da9de3c46fe4f) covers 4.8.1. On 061aaae the routing check accepted downmixed RMS of at least 100. With generated 440/880 Hz tones at 44.1 kHz, a missing right channel still measured 2121.09, swapped channels 2999.68, a 15 ms gap 2909.13 and a saturated segment 3192.98. The [new detector](tests/pcm_integrity.py) and [controls](tests/test_pcm_integrity.py) in 26dce65 accepted both clean rates and rejected all 14 faulty windows including a one-channel 10 ms gap.

In 4cb032a [PlayerQueueTest](tests/player-queue.cpp) plays five-second local WAVs with transitions off. The [private monitors](tests/output-routing.py) check the next 250 ms after 250 ms of startup. With volume 0.375 the first entry on Primary (44.1 kHz) measured 440/880 Hz at RMS 1590.61 per channel. Automatic advance to the second entry on Other (48 kHz) measured 660/1320 Hz at RMS 1590.57/1590.56. Manual return restored the first pair. Entry IDs were 1, 2 and 1 in generations 1, 2 and 3. Position advanced in each window.

A temporary [shell-session](tests/shell-session.cpp) probe used the same tones, a private D-Bus session and a 44.1 kHz virtual output. MPRIS Play started t12 at generation 14. Automatic advance reached t13 in generation 15. The bundled Next button selected a second occurrence of the first WAV as t14 in generation 16. Positions advanced from 371 to 2,136 ms, 512 to 2,133 ms and 464 to 2,136 ms during the three captures. Both channels passed each time. Deck A reported first PCM and progress with focus request zero and no seek. MPRIS Pause held t14 at 2,321 ms.

The retained MP-33 mono S16 capture had four zero runs longer than 5 ms after initial silence. At 44.1 kHz, frame offsets 167062, 183306, 208708 and 222139 began runs of 2,403, 396, 1,959 and 686 frames (54.49, 8.98, 44.42 and 15.56 ms). A separate concurrent Qt 6.8.3 run using the test code from 4cb032a failed on manual return with 1,411 zero frames and 87.1% tone power on the left. Four diagnostic reruns passed. PulseAudio also logged underrun recovery in passing runs. The cause remains open under 4.2.

In 32e4665 CTest runs stereo-output alone, keeping the [same thresholds](MANUAL_TESTS.md). Linux x64 Qt 6.8.3 Release with FFmpeg 7.1 passed seven tests three times in 114.08 seconds with `ctest --test-dir ../mp12qt683 -R '^(pcm-integrity|stereo-output|output-routing|player-transport|shell-session|master-mute|linux-media-controls)$' -V --repeat until-fail:3 -j2`. All 18 channel measurements peaked at 2,250 with a longest zero run of one frame.

Linux x64 Qt 6.8.2 with FFmpeg 7.1.5 passed 97/97 in 489.23 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. After the scheduling change, `ctest --test-dir ../build -R '^(pcm-integrity|stereo-output|output-routing)$' -j2 --output-on-failure` passed 3/3 in 22.68 seconds. [All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53312102290) passed. Both Linux targets ran the three checks and passed 97/97. Android CI built ARM64. Physical playback, latency and transition boundaries remain open under 4.8.2.

## MP-35 Reselect the outgoing track after a failed skip

[Delivery 3d68060](https://github.com/YoungLionOrganization/Music-Player/commit/3d680606145b12b8d625efb5ff2af0c6dbbb71df) covers 4.5.2.2.5. On 7184160, reselecting the playing entry while a failed preparation closed still loaded the missing destination at position zero. Next landed on row 1 and direct selection on row 2. All six cases changed generation. In 5c46c0a [Player](src/Player.cpp) checks the result of cancelling the transition before falling back. A new command can supersede the failed skip without changing the current generation or the attempted destination.

The [handoff-commands test](tests/player-queue.cpp) uses five- and four-second mono 16 kHz WAVs with a missing file and an 800 ms transition. After Next, reselect row 0 on the transition notification. After direct selection, reselect it on the state notification. Fade, Crossfade and Mix all kept the same entry and generation while position advanced from 128 to 448 ms. All 21 cases passed, including Pause, Stop, Clear, seek and selection of another occurrence. The preload-failure tests still reported the missing entry once in each mode. Automatic playback reached 1,828 ms on the outgoing MP3 at gain 0.375.

A temporary [shell-session](tests/shell-session.cpp) probe used private D-Bus and PulseAudio, local files, volume 0.7 and a 1,800 ms Crossfade. MPRIS Play started t12 (440 Hz MP3, 44.1 kHz) in generation 14. MPRIS Next attempted the missing WAV at 888 ms. The bundled queue row reselected t12 at 940 ms. In a second run with no manual command, automatic preparation failed at 6,269 ms. Both runs reached natural end at 8,045 ms before t13 failed in generation 15. Shell Next and Play reached t14 (660 Hz FLAC, 48 kHz) in generation 16. MPRIS Pause held at 1,344 and 1,536 ms respectively. Deck A reported first PCM and progress for both playable entries with focus request zero and no seek.

Continuous mono 44.1 kHz S16 monitor capture gave 440 Hz in 600 ms windows after reselection (RMS 1361.69) and near the end of t12 (1361.59). The automatic run measured 440 Hz at RMS 1361.65 between 7,209 and 7,888 ms. Both measured 660 Hz at RMS 1432.96 after recovery. These software readings leave physical output and slow providers open under 4.5.2.2.2.

Linux x64 Qt 6.8.2 with FFmpeg 7.1.5 passed 97/97 in 493.31 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed 12 tests three times in 220.65 seconds with `ctest --test-dir ../mp12qt683 -R '^(handoff-commands|preload-failure-.*|deck-reuse-.*|player-navigation|player-transport|shell-session|output-routing)$' -V --repeat until-fail:3 -j2`.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53326203349) passed after rerunning the cancelled macOS ARM64 job on the same commit. All six desktop targets passed handoff-commands, player-transport and shell-session. Both Linux targets passed 97/97 including preload-failure-0 through -3. Android CI built ARM64. Android device playback remains unverified.

## MP-36 Queue edits during manual fallback

[Delivery 5fc98c7](https://github.com/YoungLionOrganization/Music-Player/commit/5fc98c7d3b3a95c9072444cfa79c98a7e82af607) covers 4.5.2.2.6. On 4edc27e all six moves during a failed manual skip left row 0 playing. A queue edit cleared the attempted successor when it was no longer adjacent. In 62c3f3d [Player](src/Player.cpp) keeps the manual destination ID during retirement notifications. Moving that occurrence no longer lets an automatic preparation claim the same window.

The [handoff-commands test](tests/player-queue.cpp) places the same missing WAV at rows 1 and 3, with five- and four-second mono 16 kHz WAVs at rows 0 and 2. During Next from row 0, move row 1 to 3 on the transition notification or on the state notification at 4,300 ms with automatic transitions enabled. With an 800 ms window, Fade, Crossfade and Mix each stopped on the original ID at row 3 after one generation change. Removing row 1 instead kept row 0 playing through 448 ms with its original generation. All 30 cases passed, including newer commands. Automatic preload failure still preserved the outgoing MP3 to 1,828 ms at gain 0.375.

A temporary [shell-session](tests/shell-session.cpp) probe used private D-Bus and PulseAudio, volume 0.7 and a 1,800 ms Crossfade. MPRIS Play started t12 (440 Hz MP3, 44.1 kHz, generation 14). Next at 966 ms attempted a missing WAV. During retirement at 1,018 ms the controller restored the file with an 880 Hz WAV and moved it from row 1 to 2. Direct fallback played t13 in generation 15 to 1,950 ms. With manual transitions disabled, shell Previous reached t14 (660 Hz FLAC, 48 kHz, generation 16). MPRIS Pause held at 1,344 ms.

In a separate automatic run, preparation failed at 6,295 ms. The outgoing MP3 reached natural end at 8,045 ms before t13 failed. Shell Next and Play reached t14 and MPRIS Pause held at 1,248 ms. Deck A reported first PCM and position for each playable entry with focus request zero and no seek. Continuous mono 44.1 kHz S16 monitor capture measured 880 Hz (RMS 1432.77) on the moved entry, 440 Hz (1361.60) near automatic end and 660 Hz (1432.96) on t14 in both runs.

Linux x64 Qt 6.8.2 with FFmpeg 7.1.5 passed 97/97 in 419.67 seconds with `ctest --test-dir ../build -j1 --output-on-failure`. Qt 6.8.3 Release with FFmpeg 7.1 passed 12 tests three times in 194.76 seconds with `ctest --test-dir ../mp12qt683 -R '^(handoff-commands|preload-failure-.*|deck-reuse-.*|player-navigation|player-transport|shell-session|output-routing)$' -V --repeat until-fail:3 -j2`. Only fixture generation used system FFmpeg with LD_LIBRARY_PATH unset.

[All nine delivery jobs](https://github.com/YoungLionOrganization/Music-Player/actions/runs/53348064178) passed after rerunning the cancelled macOS ARM64 job on the same commit. All six desktop targets passed handoff-commands, player-transport and shell-session. Both Linux targets passed 97/97 including preload-failure-0 through -3. Android CI built ARM64. Slow providers, physical routing and Android playback remain open under 4.5.2.2.2.
