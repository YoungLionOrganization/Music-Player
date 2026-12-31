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
  - [ ] 1.5 Qualify local audio formats and backend — [Architecture L72–L74](ARCHITECTURE.md#L72-L74)
  - [ ] 1.6 Preserve session restoration — [Architecture L76–L78](ARCHITECTURE.md#L76-L78)
  - [ ] 1.7 Handle corrupted queue entries — [#8](https://github.com/YoungLionOrganization/Music-Player/issues/8) — [Architecture L80–L84](ARCHITECTURE.md#L80-L84)
  - [ ] 1.8 Recover interrupted HTTP(S) streams — [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) — [Architecture L86–L90](ARCHITECTURE.md#L86-L90)
  - [ ] 1.9 Qualify playback speed — [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) — [Architecture L92–L96](ARCHITECTURE.md#L92-L96)

### 2. Extension lifecycle and host registry (P0)

- [ ] 2.0 Extension lifecycle and host registry — [Architecture L98–L102](ARCHITECTURE.md#L98-L102)
  - [ ] 2.1 Register disable and remove fixture contributions — [Architecture L104–L106](ARCHITECTURE.md#L104-L106)
  - [ ] 2.2 Reject duplicate IDs and unsafe paths — [Architecture L108–L110](ARCHITECTURE.md#L108-L110)
  - [ ] 2.3 Persist independent enable/disable state — [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) — [Architecture L112–L116](ARCHITECTURE.md#L112-L116)
  - [ ] 2.4 Resolve dependencies and version constraints — [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) — [Architecture L118–L122](ARCHITECTURE.md#L118-L122)
  - [ ] 2.5 Validate staged runtime initialization — [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) — [Architecture L124–L128](ARCHITECTURE.md#L124-L128)
  - [ ] 2.6 Implement safe native unload and uninstall — [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) — [Architecture L130–L134](ARCHITECTURE.md#L130-L134)
  - [ ] 2.7 Collect unreferenced plugin packages — [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) — [Architecture L136–L140](ARCHITECTURE.md#L136-L140)
  - [ ] 2.8 Define least-privilege trust model — [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) — [Architecture L142–L146](ARCHITECTURE.md#L142-L146)
  - [ ] 2.9 Evaluate crash-isolated extension host — [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) — [Architecture L148–L152](ARCHITECTURE.md#L148-L152)
  - [ ] 2.10 Qualify safe mode — [Architecture L154–L156](ARCHITECTURE.md#L154-L156)

### 3. Android controls and media session (P0)

- [ ] 3.0 Android controls and media session — [Architecture L158–L162](ARCHITECTURE.md#L158-L162)
  - [ ] 3.1 Compare provider metadata and system controls — [Architecture L164–L168](ARCHITECTURE.md#L164-L168)
  - [ ] 3.2 Cancel scan while audio decodes — [Architecture L170–L172](ARCHITECTURE.md#L170-L172)
  - [ ] 3.3 Recover transient audio focus — [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — [Architecture L174–L178](ARCHITECTURE.md#L174-L178)
  - [ ] 3.4 Pause when external route disconnects — [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — [Architecture L180–L184](ARCHITECTURE.md#L180-L184)
  - [ ] 3.5 Handle foreground service start failures — [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — [Architecture L186–L190](ARCHITECTURE.md#L186-L190)
  - [ ] 3.6 Recover persisted URI grants — [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — [Architecture L192–L198](ARCHITECTURE.md#L192-L198)
  - [ ] 3.7 Qualify media-session timing — [Architecture L200–L202](ARCHITECTURE.md#L200-L202)
  - [ ] 3.8 Qualify Android lifecycle — [Architecture L204–L206](ARCHITECTURE.md#L204-L206)
  - [ ] 3.9 Validate Android launcher icon — [Architecture L208–L210](ARCHITECTURE.md#L208-L210)
  - [ ] 3.10 Qualify storage and runtime permissions — [Architecture L212–L214](ARCHITECTURE.md#L212-L214)

### 4. Audio routing, transitions and signal integrity (P0)

- [ ] 4.0 Audio routing, transitions and signal integrity — [Architecture L216–L220](ARCHITECTURE.md#L216-L220)
  - [ ] 4.1 Verify output-device switching and hot plug — [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — [Architecture L222–L226](ARCHITECTURE.md#L222-L226)
  - [ ] 4.2 Diagnose audible transition artifacts — [Architecture L228–L230](ARCHITECTURE.md#L228-L230)
  - [ ] 4.3 Validate gain and headroom envelope — [Architecture L232–L234](ARCHITECTURE.md#L232-L234)
  - [ ] 4.4 Implement compatible true gapless playback — [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — [Architecture L236–L242](ARCHITECTURE.md#L236-L242)
  - [ ] 4.5 Guard dual-deck state transitions — [Architecture L244–L246](ARCHITECTURE.md#L244-L246)
  - [ ] 4.6 Qualify automatic/manual transition settings — [Architecture L248–L250](ARCHITECTURE.md#L248-L250)
  - [ ] 4.7 Validate volume and device recovery — [Architecture L252–L254](ARCHITECTURE.md#L252-L254)
  - [ ] 4.8 Establish audio quality regression — [Architecture L256–L258](ARCHITECTURE.md#L256-L258)

### 5. Queue identity, shuffle and transport (P0)

- [ ] 5.0 Queue identity, shuffle and transport — [Architecture L260–L264](ARCHITECTURE.md#L260-L264)
  - [ ] 5.1 Use a stable shuffle bag — [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — [Architecture L266–L272](ARCHITECTURE.md#L266-L272)
  - [ ] 5.2 Track actual shuffle playback history — [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — [Architecture L274–L278](ARCHITECTURE.md#L274-L278)
  - [ ] 5.3 Define stable queue-entry identity — [Architecture L280–L282](ARCHITECTURE.md#L280-L282)
  - [ ] 5.4 Qualify grouped queue operations — [Architecture L284–L286](ARCHITECTURE.md#L284-L286)
  - [ ] 5.5 Validate clear queue contract — [Architecture L288–L290](ARCHITECTURE.md#L288-L290)
  - [ ] 5.6 Qualify repeat, next, previous and seek — [Architecture L292–L294](ARCHITECTURE.md#L292-L294)
  - [ ] 5.7 Avoid large queue construction stalls — [Architecture L296–L298](ARCHITECTURE.md#L296-L298)
  - [ ] 5.8 Persist queue and recover interrupted writes — [Architecture L300–L302](ARCHITECTURE.md#L300-L302)

### 6. Library import, provenance and reconciliation (P0)

- [ ] 6.0 Library import, provenance and reconciliation — [Architecture L304–L308](ARCHITECTURE.md#L304-L308)
  - [ ] 6.1 Qualify background database writes — [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — [Architecture L310–L314](ARCHITECTURE.md#L310-L314)
    - [ ] 6.1.1 Decouple transport from metadata persistence — [Architecture L316–L318](ARCHITECTURE.md#L316-L318)
  - [ ] 6.2 Detect missing and moved tracks — [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — [Architecture L320–L324](ARCHITECTURE.md#L320-L324)
  - [ ] 6.3 Monitor registered roots incrementally — [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — [Architecture L326–L332](ARCHITECTURE.md#L326-L332)
  - [ ] 6.4 Validate cancellation and progress — [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — [Architecture L334–L338](ARCHITECTURE.md#L334-L338)
  - [ ] 6.5 Qualify filesystem source reconciliation — [Architecture L340–L342](ARCHITECTURE.md#L340-L342)
  - [ ] 6.6 Qualify MediaStore and SAF import — [Architecture L344–L348](ARCHITECTURE.md#L344-L348)
  - [ ] 6.7 Improve cross-provider deduplication — [Architecture L350–L354](ARCHITECTURE.md#L350-L354)
  - [ ] 6.8 Preserve import isolation — [Architecture L356–L358](ARCHITECTURE.md#L356-L358)
  - [x] 6.9 Document existing import architecture — baseline: docs/library-performance.md; docs/android-device-profiling.md — [Architecture L360–L364](ARCHITECTURE.md#L360-L364)

### 7. Metadata, artwork and scalable storage (P0)

- [ ] 7.0 Metadata, artwork and scalable storage — [Architecture L366–L370](ARCHITECTURE.md#L366-L370)
  - [ ] 7.1 Complete rich background metadata — [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — [Architecture L372–L376](ARCHITECTURE.md#L372-L376)
  - [ ] 7.2 Qualify paged library model — [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — [Architecture L378–L384](ARCHITECTURE.md#L378-L384)
  - [ ] 7.3 Surface SQLite initialization errors — [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — [Architecture L386–L390](ARCHITECTURE.md#L386-L390)
  - [ ] 7.4 Validate artwork cache budget — [Architecture L392–L394](ARCHITECTURE.md#L392-L394)
  - [ ] 7.5 Qualify background metadata index — [Architecture L396–L398](ARCHITECTURE.md#L396-L398)
  - [ ] 7.6 Optimize index/search startup — [Architecture L400–L402](ARCHITECTURE.md#L400-L402)
  - [ ] 7.7 Retain reliable tags across sources — [Architecture L404–L406](ARCHITECTURE.md#L404-L406)
  - [ ] 7.8 Qualify storage durability and ownership — [Architecture L408–L410](ARCHITECTURE.md#L408-L410)
  - [x] 7.9 Document source-level cache limits — baseline: src/ArtworkCache.h — [Architecture L412–L416](ARCHITECTURE.md#L412-L416)

### 8. Playlists and durable user data (P0)

- [ ] 8.0 Playlists and durable user data — [Architecture L418–L422](ARCHITECTURE.md#L418-L422)
  - [ ] 8.1 Qualify transactional playlist migration — [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — [Architecture L424–L428](ARCHITECTURE.md#L424-L428)
  - [ ] 8.2 Qualify playlist CRUD and ordering — [Architecture L430–L432](ARCHITECTURE.md#L430-L432)
  - [ ] 8.3 Preserve active queue snapshot — [Architecture L434–L436](ARCHITECTURE.md#L434-L436)
  - [ ] 8.4 Qualify folder playlist creation — [Architecture L438–L440](ARCHITECTURE.md#L438-L440)
  - [ ] 8.5 Validate M3U/M3U8/PLS import and export — [Architecture L442–L444](ARCHITECTURE.md#L442-L444)
  - [ ] 8.6 Qualify Android playlist provider access — [Architecture L446–L448](ARCHITECTURE.md#L446-L448)
  - [ ] 8.7 Recover user state and backups — [Architecture L450–L452](ARCHITECTURE.md#L450-L452)

### 9. Resonance Studio integration (P0)

- [ ] 9.0 Resonance Studio integration — [Architecture L454–L458](ARCHITECTURE.md#L454-L458)
  - [x] 9.1 Document current local integration — baseline: docs/resonance-integration.md — [Architecture L460–L464](ARCHITECTURE.md#L460-L464)
  - [ ] 9.2 Qualify discovery across OS and package layouts — [Architecture L466–L468](ARCHITECTURE.md#L466-L468)
  - [ ] 9.3 Validate completed manifest import — [Architecture L470–L472](ARCHITECTURE.md#L470-L472)
  - [ ] 9.4 Qualify watcher and import coalescing — [Architecture L474–L478](ARCHITECTURE.md#L474-L478)
  - [ ] 9.5 Preserve smart playlist identity and membership — [Architecture L480–L482](ARCHITECTURE.md#L480-L482)
  - [ ] 9.6 Prevent duplicate audio and metadata loss — [Architecture L484–L486](ARCHITECTURE.md#L484-L486)
  - [ ] 9.7 Qualify Flatpak and Snap shared access — [Architecture L488–L490](ARCHITECTURE.md#L488-L490)
  - [ ] 9.8 Design optional mobile export bridge — [Architecture L492–L494](ARCHITECTURE.md#L492-L494)

### 10. Decoded audio analysis pipeline (P0)

- [ ] 10.0 Decoded audio analysis pipeline — [Architecture L496–L500](ARCHITECTURE.md#L496-L500)
  - [ ] 10.1 Move analysis into bounded worker — [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — [Architecture L502–L506](ARCHITECTURE.md#L502-L506)
  - [ ] 10.2 Suspend unused analysis — [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — [Architecture L508–L512](ARCHITECTURE.md#L508-L512)
  - [ ] 10.3 Reuse per-buffer allocations — [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — [Architecture L514–L520](ARCHITECTURE.md#L514-L520)
  - [ ] 10.4 Validate waveform and scope mathematics — [Architecture L522–L524](ARCHITECTURE.md#L522-L524)
  - [ ] 10.5 Validate spectrum and spectrogram — [Architecture L526–L528](ARCHITECTURE.md#L526-L528)
  - [ ] 10.6 Validate stereo and vectorscope — [Architecture L530–L532](ARCHITECTURE.md#L530-L532)
  - [ ] 10.7 Keep analysis capability contract stable — [Architecture L534–L536](ARCHITECTURE.md#L534-L536)
  - [ ] 10.8 Qualify numerical tests with real decode — [Architecture L538–L540](ARCHITECTURE.md#L538-L540)

### 11. Visualizer rendering and adaptive resource policy (P1)

- [ ] 11.0 Visualizer rendering and adaptive resource policy — [Architecture L542–L546](ARCHITECTURE.md#L542-L546)
  - [ ] 11.1 Benchmark visualizer performance — [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — [Architecture L548–L552](ARCHITECTURE.md#L548-L552)
  - [ ] 11.2 Evaluate optional GPU renderer — [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — [Architecture L554–L558](ARCHITECTURE.md#L554-L558)
  - [ ] 11.3 Qualify six built-in visualizers — [Architecture L560–L562](ARCHITECTURE.md#L560-L562)
  - [ ] 11.4 Qualify visual smoothing and transitions — [Architecture L564–L566](ARCHITECTURE.md#L564-L566)
  - [ ] 11.5 Optimize Nebula geometry and particles — [Architecture L568–L570](ARCHITECTURE.md#L568-L570)
  - [ ] 11.6 Verify mobile frame and energy budget — [Architecture L572–L574](ARCHITECTURE.md#L572-L574)
  - [ ] 11.7 Implement adaptive resource lifetime — [Architecture L576–L578](ARCHITECTURE.md#L576-L578)
  - [ ] 11.8 Qualify low-power mode — [Architecture L580–L582](ARCHITECTURE.md#L580-L582)

### 12. Native media controls and desktop integration (P1)

- [ ] 12.0 Native media controls and desktop integration — [Architecture L584–L588](ARCHITECTURE.md#L584-L588)
  - [ ] 12.1 Use stable unique MPRIS track IDs — [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — [Architecture L590–L594](ARCHITECTURE.md#L590-L594)
  - [ ] 12.2 Emit MPRIS Seeked correctly — [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — [Architecture L596–L600](ARCHITECTURE.md#L596-L600)
  - [ ] 12.3 Integrate Windows SMTC — [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — [Architecture L602–L606](ARCHITECTURE.md#L602-L606)
  - [ ] 12.4 Register Linux audio file associations — [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — [Architecture L608–L612](ARCHITECTURE.md#L608-L612)
  - [ ] 12.5 Qualify Plasma controls — [Architecture L614–L616](ARCHITECTURE.md#L614-L616)
  - [ ] 12.6 Evaluate macOS system media controls — [Architecture L618–L620](ARCHITECTURE.md#L618-L620)
  - [ ] 12.7 Qualify media action consistency — [Architecture L622–L624](ARCHITECTURE.md#L622-L624)

### 13. Android TV, mobile and device qualification (P1)

- [ ] 13.0 Android TV, mobile and device qualification — [Architecture L626–L630](ARCHITECTURE.md#L626-L630)
  - [ ] 13.1 Complete TV D-pad focus path — [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — [Architecture L632–L636](ARCHITECTURE.md#L632-L636)
  - [ ] 13.2 Qualify touch and rotation — [Architecture L638–L640](ARCHITECTURE.md#L638-L640)
  - [ ] 13.3 Measure physical Android library scale — [Architecture L642–L644](ARCHITECTURE.md#L642-L644)
  - [ ] 13.4 Qualify Android background battery behavior — [Architecture L646–L648](ARCHITECTURE.md#L646-L648)
  - [ ] 13.5 Validate supported Android ABI/API matrix — [Architecture L650–L652](ARCHITECTURE.md#L650-L652)
  - [ ] 13.6 Preserve Android profile evidence — [Architecture L654–L656](ARCHITECTURE.md#L654-L656)
  - [ ] 13.7 Define store-safe plugin policy — [Architecture L658–L660](ARCHITECTURE.md#L658-L660)

### 14. QML UI, theming and accessibility (P1)

- [ ] 14.0 QML UI, theming and accessibility — [Architecture L662–L666](ARCHITECTURE.md#L662-L666)
  - [ ] 14.1 Complete runtime localization pipeline — [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — [Architecture L668–L672](ARCHITECTURE.md#L668-L672)
  - [ ] 14.2 Automate accessibility and keyboard coverage — [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — [Architecture L674–L678](ARCHITECTURE.md#L674-L678)
  - [ ] 14.3 Repair track overflow menus — [Architecture L680–L682](ARCHITECTURE.md#L680-L682)
  - [ ] 14.4 Qualify visualizer-first responsive layout — [Architecture L684–L686](ARCHITECTURE.md#L684-L686)
  - [ ] 14.5 Qualify complete theme palette — [Architecture L688–L690](ARCHITECTURE.md#L688-L690)
  - [ ] 14.6 Improve settings organization — [Architecture L692–L694](ARCHITECTURE.md#L692-L694)
  - [ ] 14.7 Qualify failure and empty/loading states — [Architecture L696–L698](ARCHITECTURE.md#L696-L698)
  - [ ] 14.8 Preserve UI contract for extensions — [Architecture L700–L702](ARCHITECTURE.md#L700-L702)

### 15. Plugin SDK contracts and compatibility (P0)

- [ ] 15.0 Plugin SDK contracts and compatibility — [Architecture L704–L708](ARCHITECTURE.md#L704-L708)
  - [ ] 15.1 Define versioned SDK metadata — [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — [Architecture L710–L714](ARCHITECTURE.md#L710-L714)
  - [ ] 15.2 Validate native ABI compatibility — [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — [Architecture L716–L720](ARCHITECTURE.md#L716-L720)
  - [ ] 15.3 Document contribution types — [Architecture L722–L724](ARCHITECTURE.md#L722-L724)
  - [ ] 15.4 Qualify bundled and local QML examples — [Architecture L726–L728](ARCHITECTURE.md#L726-L728)
  - [ ] 15.5 Define capability and dependency contract — [Architecture L730–L732](ARCHITECTURE.md#L730-L732)
  - [ ] 15.6 Maintain API compatibility tests — [Architecture L734–L736](ARCHITECTURE.md#L734-L736)
  - [ ] 15.7 Publish SDK documentation independently — [Architecture L738–L740](ARCHITECTURE.md#L738-L740)

### 16. Signed catalog client and package security (P0)

- [ ] 16.0 Signed catalog client and package security — [Architecture L742–L746](ARCHITECTURE.md#L742-L746)
  - [ ] 16.1 Prevent replay of stale signed index — [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — [Architecture L748–L752](ARCHITECTURE.md#L748-L752)
  - [ ] 16.2 Prevent unintended version downgrade — [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — [Architecture L754–L758](ARCHITECTURE.md#L754-L758)
  - [ ] 16.3 Authenticate signing key rotation — [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — [Architecture L760–L764](ARCHITECTURE.md#L760-L764)
  - [ ] 16.4 Detect withdrawn installed plugins — [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — [Architecture L766–L770](ARCHITECTURE.md#L766-L770)
  - [ ] 16.5 Discover updates with controlled installation — [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — [Architecture L772–L776](ARCHITECTURE.md#L772-L776)
  - [ ] 16.6 Improve catalog detail pages — [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — [Architecture L778–L782](ARCHITECTURE.md#L778-L782)
  - [ ] 16.7 Validate download and archive bounds — [Architecture L784–L786](ARCHITECTURE.md#L784-L786)
  - [ ] 16.8 Qualify catalog client failure recovery — [Architecture L788–L790](ARCHITECTURE.md#L788-L790)

### 17. Catalog server, moderation and operations (P0)

- [ ] 17.0 Catalog server, moderation and operations — [Architecture L792–L796](ARCHITECTURE.md#L792-L796)
  - [ ] 17.1 Align server platform selectors — [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — [Architecture L798–L802](ARCHITECTURE.md#L798-L802)
  - [ ] 17.2 Enforce upload quotas and rate limits — [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — [Architecture L804–L808](ARCHITECTURE.md#L804-L808)
  - [ ] 17.3 Unify manifest validation — [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — [Architecture L810–L814](ARCHITECTURE.md#L810-L814)
  - [ ] 17.4 Scale signed index generation — [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — [Architecture L816–L820](ARCHITECTURE.md#L816-L820)
  - [ ] 17.5 Test backup and disaster recovery — [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — [Architecture L822–L826](ARCHITECTURE.md#L822-L826)
  - [ ] 17.6 Add Django/PostgreSQL CI — [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — [Architecture L828–L832](ARCHITECTURE.md#L828-L832)
  - [ ] 17.7 Qualify developer/moderator workflow — [Architecture L834–L836](ARCHITECTURE.md#L834-L836)
  - [ ] 17.8 Document optional deployment boundary — [Architecture L838–L840](ARCHITECTURE.md#L838-L840)

### 18. Privacy, integrity and failure recovery (P0)

- [ ] 18.0 Privacy, integrity and failure recovery — [Architecture L842–L846](ARCHITECTURE.md#L842-L846)
  - [ ] 18.1 Protect stream URL credentials — [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — [Architecture L848–L852](ARCHITECTURE.md#L848-L852)
  - [ ] 18.2 Validate media and file boundaries — [Architecture L854–L856](ARCHITECTURE.md#L854-L856)
  - [ ] 18.3 Protect local databases and preferences — [Architecture L858–L860](ARCHITECTURE.md#L858-L860)
  - [ ] 18.4 Review executable plugin boundary — [Architecture L862–L864](ARCHITECTURE.md#L862-L864)
  - [ ] 18.5 Fault-inject storage and media failures — [Architecture L866–L868](ARCHITECTURE.md#L866-L868)
  - [ ] 18.6 Keep diagnostic data minimal — [Architecture L870–L872](ARCHITECTURE.md#L870-L872)
  - [ ] 18.7 Preserve license and third-party obligations — [Architecture L874–L876](ARCHITECTURE.md#L874-L876)

### 19. Performance, scalability and architectural boundaries (P0)

- [ ] 19.0 Performance, scalability and architectural boundaries — [Architecture L878–L882](ARCHITECTURE.md#L878-L882)
  - [ ] 19.1 Define repeatable end-to-end workload — [Architecture L884–L886](ARCHITECTURE.md#L884-L886)
  - [ ] 19.2 Measure UI and audio responsiveness — [Architecture L888–L890](ARCHITECTURE.md#L888-L890)
  - [ ] 19.3 Bound work queues and thread ownership — [Architecture L892–L894](ARCHITECTURE.md#L892-L894)
  - [ ] 19.4 Evaluate incremental service extraction — [Architecture L896–L898](ARCHITECTURE.md#L896-L898)
  - [ ] 19.5 Optimize cold and warm startup — [Architecture L900–L902](ARCHITECTURE.md#L900-L902)
  - [ ] 19.6 Define cache and unloading policy — [Architecture L904–L906](ARCHITECTURE.md#L904-L906)
  - [ ] 19.7 Verify compatibility snapshots — [Architecture L908–L910](ARCHITECTURE.md#L908-L910)
  - [ ] 19.8 Record benchmark evidence — [Architecture L912–L914](ARCHITECTURE.md#L912-L914)

### 20. Cross-platform CI and installation qualification (P0)

- [ ] 20.0 Cross-platform CI and installation qualification — [Architecture L916–L920](ARCHITECTURE.md#L916-L920)
  - [x] 20.1 Document actual build baseline — baseline: CMakeLists.txt — [Architecture L922–L926](ARCHITECTURE.md#L922-L926)
  - [x] 20.2 Resolve current Windows x64 CTest failure — [MP-04 evidence](#mp-04-windows-queue-test) — [Architecture L928–L930](ARCHITECTURE.md#L928-L930)
  - [x] 20.3 Record historical green CI — baseline: https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822 — [Architecture L932–L936](ARCHITECTURE.md#L932-L936)
  - [ ] 20.4 Qualify unsigned Android PR validation — [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — [Architecture L938–L942](ARCHITECTURE.md#L938-L942)
  - [ ] 20.5 Smoke-test actual installed packages — [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — [Architecture L944–L948](ARCHITECTURE.md#L944-L948)
  - [ ] 20.6 Qualify desktop platform matrix — [Architecture L950–L952](ARCHITECTURE.md#L950-L952)
  - [ ] 20.7 Qualify Arch/CachyOS workflow — [Architecture L954–L956](ARCHITECTURE.md#L954-L956)
  - [ ] 20.8 Maintain targeted test coverage — [Architecture L958–L960](ARCHITECTURE.md#L958-L960)
  - [ ] 20.9 Qualify Android signing-independent tests — [Architecture L962–L964](ARCHITECTURE.md#L962-L964)

### 21. Release, packaging and shared distribution (P0)

- [ ] 21.0 Release, packaging and shared distribution — [Architecture L966–L970](ARCHITECTURE.md#L966-L970)
  - [x] 21.1 Document verified published version — baseline: https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json — [Architecture L972–L976](ARCHITECTURE.md#L972-L976)
  - [ ] 21.2 Synchronize installation docs with releases — [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — [Architecture L978–L982](ARCHITECTURE.md#L978-L982)
  - [ ] 21.3 Complete authenticated OBS publication — [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — [Architecture L984–L988](ARCHITECTURE.md#L984-L988)
  - [ ] 21.4 Qualify macOS signing/notarization — [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — [Architecture L990–L994](ARCHITECTURE.md#L990-L994)
  - [ ] 21.5 Generate actual release SBOM — [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — [Architecture L996–L1000](ARCHITECTURE.md#L996-L1000)
  - [ ] 21.6 Merge multi-app package indexes atomically — [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — [Architecture L1002–L1006](ARCHITECTURE.md#L1002-L1006)
  - [ ] 21.7 Validate exact-candidate publication — [Architecture L1008–L1010](ARCHITECTURE.md#L1008-L1010)
  - [ ] 21.8 Qualify Linux channels separately — [Architecture L1012–L1014](ARCHITECTURE.md#L1012-L1014)
  - [ ] 21.9 Qualify Windows/macOS/Android distribution — [Architecture L1016–L1018](ARCHITECTURE.md#L1016-L1018)
  - [ ] 21.10 Optimize package storage and egress — [Architecture L1020–L1022](ARCHITECTURE.md#L1020-L1022)
  - [ ] 21.11 Verify distribution failure recovery — [Architecture L1024–L1026](ARCHITECTURE.md#L1024-L1026)

### 22. Long-term product direction and governance (P2)

- [ ] 22.0 Long-term product direction and governance — [Architecture L1028–L1032](ARCHITECTURE.md#L1028-L1032)
  - [ ] 22.1 Maintain stable references and agent workflow — [Architecture L1034–L1036](ARCHITECTURE.md#L1034-L1036)
  - [ ] 22.2 Map all open issue findings — [Architecture L1038–L1040](ARCHITECTURE.md#L1038-L1040)
  - [ ] 22.3 Preserve existing product constraints — [Architecture L1042–L1044](ARCHITECTURE.md#L1042-L1044)
  - [ ] 22.4 Define proposed stabilization scope — [Architecture L1046–L1048](ARCHITECTURE.md#L1046-L1048)
  - [ ] 22.5 Evaluate optional advanced audio features — [Architecture L1050–L1052](ARCHITECTURE.md#L1050-L1052)
  - [ ] 22.6 Evaluate further local ecosystem integration — [Architecture L1054–L1056](ARCHITECTURE.md#L1054-L1056)
  - [ ] 22.7 Define stable release acceptance — [Architecture L1058–L1060](ARCHITECTURE.md#L1058-L1060)
  - [ ] 22.8 Keep resource strategies visible — [Architecture L1062–L1064](ARCHITECTURE.md#L1062-L1064)

### 23. YoungLion Local Link discovery, sharing and sync (P1)

MP-03 is under development. See [local evidence](#mp-03-development-evidence) and the [two-device checklist](MANUAL_TESTS.md). The following contracts include broader qualification than the Linux process tests.

- [ ] 23.0 YoungLion Local Link discovery, sharing and sync — [Architecture L1066–L1072](ARCHITECTURE.md#L1066-L1072)
  - [ ] 23.1 Define Local Link scope, identities and capabilities — [Architecture L1074–L1078](ARCHITECTURE.md#L1074-L1078)
  - [ ] 23.2 Implement opt-in LAN discovery and availability — [Architecture L1080–L1082](ARCHITECTURE.md#L1080-L1082)
  - [ ] 23.3 Pair peers and enforce scoped access — [Architecture L1084–L1086](ARCHITECTURE.md#L1084-L1086)
  - [ ] 23.4 Version the interoperable Local Link protocol — [Architecture L1088–L1090](ARCHITECTURE.md#L1088-L1090)
  - [ ] 23.5 Model portable playlists, track lists and media manifests — [Architecture L1092–L1094](ARCHITECTURE.md#L1092-L1094)
  - [ ] 23.6 Send and receive one-time collection copies — [Architecture L1096–L1098](ARCHITECTURE.md#L1096-L1098)
  - [ ] 23.7 Link playlists with event-driven owner-to-peer updates — [Architecture L1100–L1102](ARCHITECTURE.md#L1100-L1102)
  - [ ] 23.8 Reconcile offline and conflicting revisions safely — [Architecture L1104–L1106](ARCHITECTURE.md#L1104-L1106)
  - [ ] 23.9 Transfer and cache authorized missing audio — [Architecture L1108–L1110](ARCHITECTURE.md#L1108-L1110)
  - [ ] 23.10 Integrate Studio publishing and existing smart playlist — [Architecture L1112–L1114](ARCHITECTURE.md#L1112-L1114)
  - [ ] 23.11 Apply remote changes through library and linked queue transaction — [Architecture L1116–L1118](ARCHITECTURE.md#L1116-L1118)
  - [ ] 23.12 Expose Local Link controls and transfer diagnostics — [Architecture L1120–L1122](ARCHITECTURE.md#L1120-L1122)
  - [ ] 23.13 Bound performance, background lifecycle and platform permissions — [Architecture L1124–L1126](ARCHITECTURE.md#L1124-L1126)
  - [ ] 23.14 Qualify end-to-end synchronization, trust and recovery — [Architecture L1128–L1130](ARCHITECTURE.md#L1128-L1130)

### 24. Rich track metadata artwork and lyrics (P1)

- [ ] 24.0 Rich track metadata artwork and lyrics — [Architecture L1132–L1136](ARCHITECTURE.md#L1132-L1136)
  - [ ] 24.1 Define canonical track metadata and field visibility — [Architecture L1138–L1140](ARCHITECTURE.md#L1138-L1140)
  - [ ] 24.2 Extract embedded metadata from ordinary and AI-generated audio — [Architecture L1142–L1144](ARCHITECTURE.md#L1142-L1144)
  - [ ] 24.3 Resolve local sidecars and explicit metadata imports safely — [Architecture L1146–L1148](ARCHITECTURE.md#L1146-L1148)
  - [ ] 24.4 Persist metadata enrichment and provenance without altering source media — [Architecture L1150–L1152](ARCHITECTURE.md#L1150-L1152)
  - [ ] 24.5 Handle embedded, imported and shared artwork as bounded assets — [Architecture L1154–L1156](ARCHITECTURE.md#L1154-L1156)
  - [ ] 24.6 Display plain and synchronized song lyrics — [Architecture L1158–L1162](ARCHITECTURE.md#L1158-L1162)
  - [ ] 24.7 Receive Studio published metadata through the local integration — [Architecture L1164–L1168](ARCHITECTURE.md#L1164-L1168)
  - [ ] 24.8 Present track details with progressive disclosure — [Architecture L1170–L1172](ARCHITECTURE.md#L1170-L1172)
  - [ ] 24.9 Support explicit metadata editing and portable export — [Architecture L1174–L1176](ARCHITECTURE.md#L1174-L1176)
  - [ ] 24.10 Synchronize rich metadata, artwork and lyrics through Local Link — [Architecture L1178–L1180](ARCHITECTURE.md#L1178-L1180)
  - [ ] 24.11 Bound indexing, metadata search and UI memory — [Architecture L1182–L1184](ARCHITECTURE.md#L1182-L1184)
  - [ ] 24.12 Qualify metadata round trips and cross-device compatibility — [Architecture L1186–L1188](ARCHITECTURE.md#L1186-L1188)
  - [ ] 24.13 Enforce demand-only metadata lifetime and immediate unloading — [Architecture L1190–L1196](ARCHITECTURE.md#L1190-L1196)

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
