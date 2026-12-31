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
  - [ ] 1.5 Qualify local audio formats and backend — [Architecture L80–L82](ARCHITECTURE.md#L80-L82)
  - [ ] 1.6 Preserve session restoration — [Architecture L84–L86](ARCHITECTURE.md#L84-L86)
  - [ ] 1.7 Handle corrupted queue entries — [#8](https://github.com/YoungLionOrganization/Music-Player/issues/8) — [Architecture L88–L92](ARCHITECTURE.md#L88-L92)
  - [ ] 1.8 Recover interrupted HTTP(S) streams — [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) — [Architecture L94–L98](ARCHITECTURE.md#L94-L98)
  - [ ] 1.9 Qualify playback speed — [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) — [Architecture L100–L104](ARCHITECTURE.md#L100-L104)

### 2. Extension lifecycle and host registry (P0)

- [ ] 2.0 Extension lifecycle and host registry — [Architecture L106–L110](ARCHITECTURE.md#L106-L110)
  - [ ] 2.1 Register disable and remove fixture contributions — [Architecture L112–L114](ARCHITECTURE.md#L112-L114)
  - [ ] 2.2 Reject duplicate IDs and unsafe paths — [Architecture L116–L118](ARCHITECTURE.md#L116-L118)
  - [ ] 2.3 Persist independent enable/disable state — [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) — [Architecture L120–L124](ARCHITECTURE.md#L120-L124)
  - [ ] 2.4 Resolve dependencies and version constraints — [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) — [Architecture L126–L130](ARCHITECTURE.md#L126-L130)
  - [ ] 2.5 Validate staged runtime initialization — [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) — [Architecture L132–L136](ARCHITECTURE.md#L132-L136)
  - [ ] 2.6 Implement safe native unload and uninstall — [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) — [Architecture L138–L142](ARCHITECTURE.md#L138-L142)
  - [ ] 2.7 Collect unreferenced plugin packages — [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) — [Architecture L144–L148](ARCHITECTURE.md#L144-L148)
  - [ ] 2.8 Define least-privilege trust model — [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) — [Architecture L150–L154](ARCHITECTURE.md#L150-L154)
  - [ ] 2.9 Evaluate crash-isolated extension host — [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) — [Architecture L156–L160](ARCHITECTURE.md#L156-L160)
  - [ ] 2.10 Qualify safe mode — [Architecture L162–L164](ARCHITECTURE.md#L162-L164)

### 3. Android controls and media session (P0)

- [ ] 3.0 Android controls and media session — [Architecture L166–L170](ARCHITECTURE.md#L166-L170)
  - [ ] 3.1 Compare provider metadata and system controls — [Architecture L172–L176](ARCHITECTURE.md#L172-L176)
  - [ ] 3.2 Cancel scan while audio decodes — [Architecture L178–L180](ARCHITECTURE.md#L178-L180)
  - [ ] 3.3 Recover transient audio focus — [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — [Architecture L182–L186](ARCHITECTURE.md#L182-L186)
  - [ ] 3.4 Pause when external route disconnects — [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — [Architecture L188–L192](ARCHITECTURE.md#L188-L192)
  - [ ] 3.5 Handle foreground service start failures — [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — [Architecture L194–L198](ARCHITECTURE.md#L194-L198)
  - [ ] 3.6 Recover persisted URI grants — [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — [Architecture L200–L206](ARCHITECTURE.md#L200-L206)
  - [ ] 3.7 Qualify media-session timing — [Architecture L208–L210](ARCHITECTURE.md#L208-L210)
  - [ ] 3.8 Qualify Android lifecycle — [Architecture L212–L214](ARCHITECTURE.md#L212-L214)
  - [ ] 3.9 Validate Android launcher icon — [Architecture L216–L218](ARCHITECTURE.md#L216-L218)
  - [ ] 3.10 Qualify storage and runtime permissions — [Architecture L220–L222](ARCHITECTURE.md#L220-L222)

### 4. Audio routing, transitions and signal integrity (P0)

- [ ] 4.0 Audio routing, transitions and signal integrity — [Architecture L224–L228](ARCHITECTURE.md#L224-L228)
  - [ ] 4.1 Verify output-device switching and hot plug — [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — [Architecture L230–L234](ARCHITECTURE.md#L230-L234)
  - [ ] 4.2 Diagnose audible transition artifacts — [Architecture L236–L238](ARCHITECTURE.md#L236-L238)
  - [ ] 4.3 Validate gain and headroom envelope — [Architecture L240–L242](ARCHITECTURE.md#L240-L242)
  - [ ] 4.4 Implement compatible true gapless playback — [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — [Architecture L244–L250](ARCHITECTURE.md#L244-L250)
  - [ ] 4.5 Guard dual-deck state transitions — [Architecture L252–L254](ARCHITECTURE.md#L252-L254)
  - [ ] 4.6 Qualify automatic/manual transition settings — [Architecture L256–L258](ARCHITECTURE.md#L256-L258)
  - [ ] 4.7 Validate volume and device recovery — [Architecture L260–L262](ARCHITECTURE.md#L260-L262)
  - [ ] 4.8 Establish audio quality regression — [Architecture L264–L266](ARCHITECTURE.md#L264-L266)

### 5. Queue identity, shuffle and transport (P0)

- [ ] 5.0 Queue identity, shuffle and transport — [Architecture L268–L272](ARCHITECTURE.md#L268-L272)
  - [ ] 5.1 Use a stable shuffle bag — [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — [Architecture L274–L280](ARCHITECTURE.md#L274-L280)
  - [ ] 5.2 Track actual shuffle playback history — [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — [Architecture L282–L286](ARCHITECTURE.md#L282-L286)
  - [ ] 5.3 Define stable queue-entry identity — [Architecture L288–L290](ARCHITECTURE.md#L288-L290)
  - [ ] 5.4 Qualify grouped queue operations — [Architecture L292–L294](ARCHITECTURE.md#L292-L294)
  - [ ] 5.5 Validate clear queue contract — [Architecture L296–L298](ARCHITECTURE.md#L296-L298)
  - [ ] 5.6 Qualify repeat, next, previous and seek — [Architecture L300–L302](ARCHITECTURE.md#L300-L302)
  - [ ] 5.7 Avoid large queue construction stalls — [Architecture L304–L306](ARCHITECTURE.md#L304-L306)
  - [ ] 5.8 Persist queue and recover interrupted writes — [Architecture L308–L310](ARCHITECTURE.md#L308-L310)

### 6. Library import, provenance and reconciliation (P0)

- [ ] 6.0 Library import, provenance and reconciliation — [Architecture L312–L316](ARCHITECTURE.md#L312-L316)
  - [ ] 6.1 Qualify background database writes — [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — [Architecture L318–L322](ARCHITECTURE.md#L318-L322)
    - [ ] 6.1.1 Decouple transport from metadata persistence — [Architecture L324–L326](ARCHITECTURE.md#L324-L326)
  - [ ] 6.2 Detect missing and moved tracks — [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — [Architecture L328–L332](ARCHITECTURE.md#L328-L332)
  - [ ] 6.3 Monitor registered roots incrementally — [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — [Architecture L334–L340](ARCHITECTURE.md#L334-L340)
  - [ ] 6.4 Validate cancellation and progress — [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — [Architecture L342–L346](ARCHITECTURE.md#L342-L346)
  - [ ] 6.5 Qualify filesystem source reconciliation — [Architecture L348–L350](ARCHITECTURE.md#L348-L350)
  - [ ] 6.6 Qualify MediaStore and SAF import — [Architecture L352–L356](ARCHITECTURE.md#L352-L356)
  - [ ] 6.7 Improve cross-provider deduplication — [Architecture L358–L362](ARCHITECTURE.md#L358-L362)
  - [ ] 6.8 Preserve import isolation — [Architecture L364–L366](ARCHITECTURE.md#L364-L366)
  - [x] 6.9 Document existing import architecture — baseline: docs/library-performance.md; docs/android-device-profiling.md — [Architecture L368–L372](ARCHITECTURE.md#L368-L372)

### 7. Metadata, artwork and scalable storage (P0)

- [ ] 7.0 Metadata, artwork and scalable storage — [Architecture L374–L378](ARCHITECTURE.md#L374-L378)
  - [ ] 7.1 Complete rich background metadata — [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — [Architecture L380–L384](ARCHITECTURE.md#L380-L384)
  - [ ] 7.2 Qualify paged library model — [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — [Architecture L386–L392](ARCHITECTURE.md#L386-L392)
  - [ ] 7.3 Surface SQLite initialization errors — [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — [Architecture L394–L398](ARCHITECTURE.md#L394-L398)
  - [ ] 7.4 Validate artwork cache budget — [Architecture L400–L402](ARCHITECTURE.md#L400-L402)
  - [ ] 7.5 Qualify background metadata index — [Architecture L404–L406](ARCHITECTURE.md#L404-L406)
  - [ ] 7.6 Optimize index/search startup — [Architecture L408–L410](ARCHITECTURE.md#L408-L410)
  - [ ] 7.7 Retain reliable tags across sources — [Architecture L412–L414](ARCHITECTURE.md#L412-L414)
  - [ ] 7.8 Qualify storage durability and ownership — [Architecture L416–L418](ARCHITECTURE.md#L416-L418)
  - [x] 7.9 Document source-level cache limits — baseline: src/ArtworkCache.h — [Architecture L420–L424](ARCHITECTURE.md#L420-L424)

### 8. Playlists and durable user data (P0)

- [ ] 8.0 Playlists and durable user data — [Architecture L426–L430](ARCHITECTURE.md#L426-L430)
  - [ ] 8.1 Qualify transactional playlist migration — [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — [Architecture L432–L436](ARCHITECTURE.md#L432-L436)
  - [ ] 8.2 Qualify playlist CRUD and ordering — [Architecture L438–L440](ARCHITECTURE.md#L438-L440)
  - [ ] 8.3 Preserve active queue snapshot — [Architecture L442–L444](ARCHITECTURE.md#L442-L444)
  - [ ] 8.4 Qualify folder playlist creation — [Architecture L446–L448](ARCHITECTURE.md#L446-L448)
  - [ ] 8.5 Validate M3U/M3U8/PLS import and export — [Architecture L450–L452](ARCHITECTURE.md#L450-L452)
  - [ ] 8.6 Qualify Android playlist provider access — [Architecture L454–L456](ARCHITECTURE.md#L454-L456)
  - [ ] 8.7 Recover user state and backups — [Architecture L458–L460](ARCHITECTURE.md#L458-L460)

### 9. Resonance Studio integration (P0)

- [ ] 9.0 Resonance Studio integration — [Architecture L462–L466](ARCHITECTURE.md#L462-L466)
  - [x] 9.1 Document current local integration — baseline: docs/resonance-integration.md — [Architecture L468–L472](ARCHITECTURE.md#L468-L472)
  - [ ] 9.2 Qualify discovery across OS and package layouts — [Architecture L474–L476](ARCHITECTURE.md#L474-L476)
  - [ ] 9.3 Validate completed manifest import — [Architecture L478–L480](ARCHITECTURE.md#L478-L480)
  - [ ] 9.4 Qualify watcher and import coalescing — [Architecture L482–L486](ARCHITECTURE.md#L482-L486)
  - [ ] 9.5 Preserve smart playlist identity and membership — [Architecture L488–L490](ARCHITECTURE.md#L488-L490)
  - [ ] 9.6 Prevent duplicate audio and metadata loss — [Architecture L492–L494](ARCHITECTURE.md#L492-L494)
  - [ ] 9.7 Qualify Flatpak and Snap shared access — [Architecture L496–L498](ARCHITECTURE.md#L496-L498)
  - [ ] 9.8 Design optional mobile export bridge — [Architecture L500–L502](ARCHITECTURE.md#L500-L502)

### 10. Decoded audio analysis pipeline (P0)

- [ ] 10.0 Decoded audio analysis pipeline — [Architecture L504–L508](ARCHITECTURE.md#L504-L508)
  - [ ] 10.1 Move analysis into bounded worker — [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — [Architecture L510–L514](ARCHITECTURE.md#L510-L514)
  - [ ] 10.2 Suspend unused analysis — [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — [Architecture L516–L520](ARCHITECTURE.md#L516-L520)
  - [ ] 10.3 Reuse per-buffer allocations — [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — [Architecture L522–L528](ARCHITECTURE.md#L522-L528)
  - [ ] 10.4 Validate waveform and scope mathematics — [Architecture L530–L532](ARCHITECTURE.md#L530-L532)
  - [ ] 10.5 Validate spectrum and spectrogram — [Architecture L534–L536](ARCHITECTURE.md#L534-L536)
  - [ ] 10.6 Validate stereo and vectorscope — [Architecture L538–L540](ARCHITECTURE.md#L538-L540)
  - [ ] 10.7 Keep analysis capability contract stable — [Architecture L542–L544](ARCHITECTURE.md#L542-L544)
  - [ ] 10.8 Qualify numerical tests with real decode — [Architecture L546–L548](ARCHITECTURE.md#L546-L548)

### 11. Visualizer rendering and adaptive resource policy (P1)

- [ ] 11.0 Visualizer rendering and adaptive resource policy — [Architecture L550–L554](ARCHITECTURE.md#L550-L554)
  - [ ] 11.1 Benchmark visualizer performance — [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — [Architecture L556–L560](ARCHITECTURE.md#L556-L560)
  - [ ] 11.2 Evaluate optional GPU renderer — [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — [Architecture L562–L566](ARCHITECTURE.md#L562-L566)
  - [ ] 11.3 Qualify six built-in visualizers — [Architecture L568–L570](ARCHITECTURE.md#L568-L570)
  - [ ] 11.4 Qualify visual smoothing and transitions — [Architecture L572–L574](ARCHITECTURE.md#L572-L574)
  - [ ] 11.5 Optimize Nebula geometry and particles — [Architecture L576–L578](ARCHITECTURE.md#L576-L578)
  - [ ] 11.6 Verify mobile frame and energy budget — [Architecture L580–L582](ARCHITECTURE.md#L580-L582)
  - [ ] 11.7 Implement adaptive resource lifetime — [Architecture L584–L586](ARCHITECTURE.md#L584-L586)
  - [ ] 11.8 Qualify low-power mode — [Architecture L588–L590](ARCHITECTURE.md#L588-L590)

### 12. Native media controls and desktop integration (P1)

- [ ] 12.0 Native media controls and desktop integration — [Architecture L592–L596](ARCHITECTURE.md#L592-L596)
  - [ ] 12.1 Use stable unique MPRIS track IDs — [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — [Architecture L598–L602](ARCHITECTURE.md#L598-L602)
  - [ ] 12.2 Emit MPRIS Seeked correctly — [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — [Architecture L604–L608](ARCHITECTURE.md#L604-L608)
  - [ ] 12.3 Integrate Windows SMTC — [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — [Architecture L610–L614](ARCHITECTURE.md#L610-L614)
  - [ ] 12.4 Register Linux audio file associations — [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — [Architecture L616–L620](ARCHITECTURE.md#L616-L620)
  - [ ] 12.5 Qualify Plasma controls — [Architecture L622–L624](ARCHITECTURE.md#L622-L624)
  - [ ] 12.6 Evaluate macOS system media controls — [Architecture L626–L628](ARCHITECTURE.md#L626-L628)
  - [ ] 12.7 Qualify media action consistency — [Architecture L630–L632](ARCHITECTURE.md#L630-L632)

### 13. Android TV, mobile and device qualification (P1)

- [ ] 13.0 Android TV, mobile and device qualification — [Architecture L634–L638](ARCHITECTURE.md#L634-L638)
  - [ ] 13.1 Complete TV D-pad focus path — [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — [Architecture L640–L644](ARCHITECTURE.md#L640-L644)
  - [ ] 13.2 Qualify touch and rotation — [Architecture L646–L648](ARCHITECTURE.md#L646-L648)
  - [ ] 13.3 Measure physical Android library scale — [Architecture L650–L652](ARCHITECTURE.md#L650-L652)
  - [ ] 13.4 Qualify Android background battery behavior — [Architecture L654–L656](ARCHITECTURE.md#L654-L656)
  - [ ] 13.5 Validate supported Android ABI/API matrix — [Architecture L658–L660](ARCHITECTURE.md#L658-L660)
  - [ ] 13.6 Preserve Android profile evidence — [Architecture L662–L664](ARCHITECTURE.md#L662-L664)
  - [ ] 13.7 Define store-safe plugin policy — [Architecture L666–L668](ARCHITECTURE.md#L666-L668)

### 14. QML UI, theming and accessibility (P1)

- [ ] 14.0 QML UI, theming and accessibility — [Architecture L670–L674](ARCHITECTURE.md#L670-L674)
  - [ ] 14.1 Complete runtime localization pipeline — [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — [Architecture L676–L680](ARCHITECTURE.md#L676-L680)
  - [ ] 14.2 Automate accessibility and keyboard coverage — [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — [Architecture L682–L686](ARCHITECTURE.md#L682-L686)
  - [ ] 14.3 Repair track overflow menus — [Architecture L688–L690](ARCHITECTURE.md#L688-L690)
  - [ ] 14.4 Qualify visualizer-first responsive layout — [Architecture L692–L694](ARCHITECTURE.md#L692-L694)
  - [ ] 14.5 Qualify complete theme palette — [Architecture L696–L698](ARCHITECTURE.md#L696-L698)
  - [ ] 14.6 Improve settings organization — [Architecture L700–L702](ARCHITECTURE.md#L700-L702)
  - [ ] 14.7 Qualify failure and empty/loading states — [Architecture L704–L706](ARCHITECTURE.md#L704-L706)
  - [ ] 14.8 Preserve UI contract for extensions — [Architecture L708–L710](ARCHITECTURE.md#L708-L710)

### 15. Plugin SDK contracts and compatibility (P0)

- [ ] 15.0 Plugin SDK contracts and compatibility — [Architecture L712–L716](ARCHITECTURE.md#L712-L716)
  - [ ] 15.1 Define versioned SDK metadata — [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — [Architecture L718–L722](ARCHITECTURE.md#L718-L722)
  - [ ] 15.2 Validate native ABI compatibility — [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — [Architecture L724–L728](ARCHITECTURE.md#L724-L728)
  - [ ] 15.3 Document contribution types — [Architecture L730–L732](ARCHITECTURE.md#L730-L732)
  - [ ] 15.4 Qualify bundled and local QML examples — [Architecture L734–L736](ARCHITECTURE.md#L734-L736)
  - [ ] 15.5 Define capability and dependency contract — [Architecture L738–L740](ARCHITECTURE.md#L738-L740)
  - [ ] 15.6 Maintain API compatibility tests — [Architecture L742–L744](ARCHITECTURE.md#L742-L744)
  - [ ] 15.7 Publish SDK documentation independently — [Architecture L746–L748](ARCHITECTURE.md#L746-L748)

### 16. Signed catalog client and package security (P0)

- [ ] 16.0 Signed catalog client and package security — [Architecture L750–L754](ARCHITECTURE.md#L750-L754)
  - [ ] 16.1 Prevent replay of stale signed index — [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — [Architecture L756–L760](ARCHITECTURE.md#L756-L760)
  - [ ] 16.2 Prevent unintended version downgrade — [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — [Architecture L762–L766](ARCHITECTURE.md#L762-L766)
  - [ ] 16.3 Authenticate signing key rotation — [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — [Architecture L768–L772](ARCHITECTURE.md#L768-L772)
  - [ ] 16.4 Detect withdrawn installed plugins — [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — [Architecture L774–L778](ARCHITECTURE.md#L774-L778)
  - [ ] 16.5 Discover updates with controlled installation — [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — [Architecture L780–L784](ARCHITECTURE.md#L780-L784)
  - [ ] 16.6 Improve catalog detail pages — [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — [Architecture L786–L790](ARCHITECTURE.md#L786-L790)
  - [ ] 16.7 Validate download and archive bounds — [Architecture L792–L794](ARCHITECTURE.md#L792-L794)
  - [ ] 16.8 Qualify catalog client failure recovery — [Architecture L796–L798](ARCHITECTURE.md#L796-L798)

### 17. Catalog server, moderation and operations (P0)

- [ ] 17.0 Catalog server, moderation and operations — [Architecture L800–L804](ARCHITECTURE.md#L800-L804)
  - [ ] 17.1 Align server platform selectors — [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — [Architecture L806–L810](ARCHITECTURE.md#L806-L810)
  - [ ] 17.2 Enforce upload quotas and rate limits — [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — [Architecture L812–L816](ARCHITECTURE.md#L812-L816)
  - [ ] 17.3 Unify manifest validation — [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — [Architecture L818–L822](ARCHITECTURE.md#L818-L822)
  - [ ] 17.4 Scale signed index generation — [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — [Architecture L824–L828](ARCHITECTURE.md#L824-L828)
  - [ ] 17.5 Test backup and disaster recovery — [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — [Architecture L830–L834](ARCHITECTURE.md#L830-L834)
  - [ ] 17.6 Add Django/PostgreSQL CI — [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — [Architecture L836–L840](ARCHITECTURE.md#L836-L840)
  - [ ] 17.7 Qualify developer/moderator workflow — [Architecture L842–L844](ARCHITECTURE.md#L842-L844)
  - [ ] 17.8 Document optional deployment boundary — [Architecture L846–L848](ARCHITECTURE.md#L846-L848)

### 18. Privacy, integrity and failure recovery (P0)

- [ ] 18.0 Privacy, integrity and failure recovery — [Architecture L850–L854](ARCHITECTURE.md#L850-L854)
  - [ ] 18.1 Protect stream URL credentials — [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — [Architecture L856–L860](ARCHITECTURE.md#L856-L860)
  - [ ] 18.2 Validate media and file boundaries — [Architecture L862–L864](ARCHITECTURE.md#L862-L864)
  - [ ] 18.3 Protect local databases and preferences — [Architecture L866–L868](ARCHITECTURE.md#L866-L868)
  - [ ] 18.4 Review executable plugin boundary — [Architecture L870–L872](ARCHITECTURE.md#L870-L872)
  - [ ] 18.5 Fault-inject storage and media failures — [Architecture L874–L876](ARCHITECTURE.md#L874-L876)
  - [ ] 18.6 Keep diagnostic data minimal — [Architecture L878–L880](ARCHITECTURE.md#L878-L880)
  - [ ] 18.7 Preserve license and third-party obligations — [Architecture L882–L884](ARCHITECTURE.md#L882-L884)

### 19. Performance, scalability and architectural boundaries (P0)

- [ ] 19.0 Performance, scalability and architectural boundaries — [Architecture L886–L890](ARCHITECTURE.md#L886-L890)
  - [ ] 19.1 Define repeatable end-to-end workload — [Architecture L892–L894](ARCHITECTURE.md#L892-L894)
  - [ ] 19.2 Measure UI and audio responsiveness — [Architecture L896–L898](ARCHITECTURE.md#L896-L898)
  - [ ] 19.3 Bound work queues and thread ownership — [Architecture L900–L902](ARCHITECTURE.md#L900-L902)
  - [ ] 19.4 Evaluate incremental service extraction — [Architecture L904–L906](ARCHITECTURE.md#L904-L906)
  - [ ] 19.5 Optimize cold and warm startup — [Architecture L908–L910](ARCHITECTURE.md#L908-L910)
  - [ ] 19.6 Define cache and unloading policy — [Architecture L912–L914](ARCHITECTURE.md#L912-L914)
  - [ ] 19.7 Verify compatibility snapshots — [Architecture L916–L918](ARCHITECTURE.md#L916-L918)
  - [ ] 19.8 Record benchmark evidence — [Architecture L920–L922](ARCHITECTURE.md#L920-L922)

### 20. Cross-platform CI and installation qualification (P0)

- [ ] 20.0 Cross-platform CI and installation qualification — [Architecture L924–L928](ARCHITECTURE.md#L924-L928)
  - [x] 20.1 Document actual build baseline — baseline: CMakeLists.txt — [Architecture L930–L934](ARCHITECTURE.md#L930-L934)
  - [x] 20.2 Resolve current Windows x64 CTest failure — [MP-04 evidence](#mp-04-windows-queue-test) — [Architecture L936–L938](ARCHITECTURE.md#L936-L938)
  - [x] 20.3 Record historical green CI — baseline: https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822 — [Architecture L940–L944](ARCHITECTURE.md#L940-L944)
  - [ ] 20.4 Qualify unsigned Android PR validation — [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — [Architecture L946–L950](ARCHITECTURE.md#L946-L950)
  - [ ] 20.5 Smoke-test actual installed packages — [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — [Architecture L952–L956](ARCHITECTURE.md#L952-L956)
  - [ ] 20.6 Qualify desktop platform matrix — [Architecture L958–L960](ARCHITECTURE.md#L958-L960)
  - [ ] 20.7 Qualify Arch/CachyOS workflow — [Architecture L962–L964](ARCHITECTURE.md#L962-L964)
  - [ ] 20.8 Maintain targeted test coverage — [Architecture L966–L968](ARCHITECTURE.md#L966-L968)
  - [ ] 20.9 Qualify Android signing-independent tests — [Architecture L970–L972](ARCHITECTURE.md#L970-L972)

### 21. Release, packaging and shared distribution (P0)

- [ ] 21.0 Release, packaging and shared distribution — [Architecture L974–L978](ARCHITECTURE.md#L974-L978)
  - [x] 21.1 Document verified published version — baseline: https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json — [Architecture L980–L984](ARCHITECTURE.md#L980-L984)
  - [ ] 21.2 Synchronize installation docs with releases — [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — [Architecture L986–L990](ARCHITECTURE.md#L986-L990)
  - [ ] 21.3 Complete authenticated OBS publication — [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — [Architecture L992–L996](ARCHITECTURE.md#L992-L996)
  - [ ] 21.4 Qualify macOS signing/notarization — [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — [Architecture L998–L1002](ARCHITECTURE.md#L998-L1002)
  - [ ] 21.5 Generate actual release SBOM — [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — [Architecture L1004–L1008](ARCHITECTURE.md#L1004-L1008)
  - [ ] 21.6 Merge multi-app package indexes atomically — [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — [Architecture L1010–L1014](ARCHITECTURE.md#L1010-L1014)
  - [ ] 21.7 Validate exact-candidate publication — [Architecture L1016–L1018](ARCHITECTURE.md#L1016-L1018)
  - [ ] 21.8 Qualify Linux channels separately — [Architecture L1020–L1022](ARCHITECTURE.md#L1020-L1022)
  - [ ] 21.9 Qualify Windows/macOS/Android distribution — [Architecture L1024–L1026](ARCHITECTURE.md#L1024-L1026)
  - [ ] 21.10 Optimize package storage and egress — [Architecture L1028–L1030](ARCHITECTURE.md#L1028-L1030)
  - [ ] 21.11 Verify distribution failure recovery — [Architecture L1032–L1034](ARCHITECTURE.md#L1032-L1034)

### 22. Long-term product direction and governance (P2)

- [ ] 22.0 Long-term product direction and governance — [Architecture L1036–L1040](ARCHITECTURE.md#L1036-L1040)
  - [ ] 22.1 Maintain stable references and agent workflow — [Architecture L1042–L1044](ARCHITECTURE.md#L1042-L1044)
  - [ ] 22.2 Map all open issue findings — [Architecture L1046–L1048](ARCHITECTURE.md#L1046-L1048)
  - [ ] 22.3 Preserve existing product constraints — [Architecture L1050–L1052](ARCHITECTURE.md#L1050-L1052)
  - [ ] 22.4 Define proposed stabilization scope — [Architecture L1054–L1056](ARCHITECTURE.md#L1054-L1056)
  - [ ] 22.5 Evaluate optional advanced audio features — [Architecture L1058–L1060](ARCHITECTURE.md#L1058-L1060)
  - [ ] 22.6 Evaluate further local ecosystem integration — [Architecture L1062–L1064](ARCHITECTURE.md#L1062-L1064)
  - [ ] 22.7 Define stable release acceptance — [Architecture L1066–L1068](ARCHITECTURE.md#L1066-L1068)
  - [ ] 22.8 Keep resource strategies visible — [Architecture L1070–L1072](ARCHITECTURE.md#L1070-L1072)

### 23. YoungLion Local Link discovery, sharing and sync (P1)

MP-03 is under development. See [local evidence](#mp-03-development-evidence) and the [two-device checklist](MANUAL_TESTS.md). The following contracts include broader qualification than the Linux process tests.

- [ ] 23.0 YoungLion Local Link discovery, sharing and sync — [Architecture L1074–L1080](ARCHITECTURE.md#L1074-L1080)
  - [ ] 23.1 Define Local Link scope, identities and capabilities — [Architecture L1082–L1086](ARCHITECTURE.md#L1082-L1086)
  - [ ] 23.2 Implement opt-in LAN discovery and availability — [Architecture L1088–L1090](ARCHITECTURE.md#L1088-L1090)
  - [ ] 23.3 Pair peers and enforce scoped access — [Architecture L1092–L1094](ARCHITECTURE.md#L1092-L1094)
  - [ ] 23.4 Version the interoperable Local Link protocol — [Architecture L1096–L1098](ARCHITECTURE.md#L1096-L1098)
  - [ ] 23.5 Model portable playlists, track lists and media manifests — [Architecture L1100–L1102](ARCHITECTURE.md#L1100-L1102)
  - [ ] 23.6 Send and receive one-time collection copies — [Architecture L1104–L1106](ARCHITECTURE.md#L1104-L1106)
  - [ ] 23.7 Link playlists with event-driven owner-to-peer updates — [Architecture L1108–L1110](ARCHITECTURE.md#L1108-L1110)
  - [ ] 23.8 Reconcile offline and conflicting revisions safely — [Architecture L1112–L1114](ARCHITECTURE.md#L1112-L1114)
  - [ ] 23.9 Transfer and cache authorized missing audio — [Architecture L1116–L1118](ARCHITECTURE.md#L1116-L1118)
  - [ ] 23.10 Integrate Studio publishing and existing smart playlist — [Architecture L1120–L1122](ARCHITECTURE.md#L1120-L1122)
  - [ ] 23.11 Apply remote changes through library and linked queue transaction — [Architecture L1124–L1126](ARCHITECTURE.md#L1124-L1126)
  - [ ] 23.12 Expose Local Link controls and transfer diagnostics — [Architecture L1128–L1130](ARCHITECTURE.md#L1128-L1130)
  - [ ] 23.13 Bound performance, background lifecycle and platform permissions — [Architecture L1132–L1134](ARCHITECTURE.md#L1132-L1134)
  - [ ] 23.14 Qualify end-to-end synchronization, trust and recovery — [Architecture L1136–L1138](ARCHITECTURE.md#L1136-L1138)

### 24. Rich track metadata artwork and lyrics (P1)

- [ ] 24.0 Rich track metadata artwork and lyrics — [Architecture L1140–L1144](ARCHITECTURE.md#L1140-L1144)
  - [ ] 24.1 Define canonical track metadata and field visibility — [Architecture L1146–L1148](ARCHITECTURE.md#L1146-L1148)
  - [ ] 24.2 Extract embedded metadata from ordinary and AI-generated audio — [Architecture L1150–L1152](ARCHITECTURE.md#L1150-L1152)
  - [ ] 24.3 Resolve local sidecars and explicit metadata imports safely — [Architecture L1154–L1156](ARCHITECTURE.md#L1154-L1156)
  - [ ] 24.4 Persist metadata enrichment and provenance without altering source media — [Architecture L1158–L1160](ARCHITECTURE.md#L1158-L1160)
  - [ ] 24.5 Handle embedded, imported and shared artwork as bounded assets — [Architecture L1162–L1164](ARCHITECTURE.md#L1162-L1164)
  - [ ] 24.6 Display plain and synchronized song lyrics — [Architecture L1166–L1170](ARCHITECTURE.md#L1166-L1170)
  - [ ] 24.7 Receive Studio published metadata through the local integration — [Architecture L1172–L1176](ARCHITECTURE.md#L1172-L1176)
  - [ ] 24.8 Present track details with progressive disclosure — [Architecture L1178–L1180](ARCHITECTURE.md#L1178-L1180)
  - [ ] 24.9 Support explicit metadata editing and portable export — [Architecture L1182–L1184](ARCHITECTURE.md#L1182-L1184)
  - [ ] 24.10 Synchronize rich metadata, artwork and lyrics through Local Link — [Architecture L1186–L1188](ARCHITECTURE.md#L1186-L1188)
  - [ ] 24.11 Bound indexing, metadata search and UI memory — [Architecture L1190–L1192](ARCHITECTURE.md#L1190-L1192)
  - [ ] 24.12 Qualify metadata round trips and cross-device compatibility — [Architecture L1194–L1196](ARCHITECTURE.md#L1194-L1196)
  - [ ] 24.13 Enforce demand-only metadata lifetime and immediate unloading — [Architecture L1198–L1204](ARCHITECTURE.md#L1198-L1204)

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
| [#71](https://github.com/YoungLionOrganization/Music-Player/issues/71) | 1.5 |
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
