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
  - [ ] 1.1 Switch shells during reference-tone playback — [Architecture L50–L52](ARCHITECTURE.md#L50-L52)
  - [ ] 1.2 Recover from failed shell initialization — [Architecture L54–L56](ARCHITECTURE.md#L54-L56)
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
  - [ ] 3.1 Compare provider metadata and system controls — [Architecture L164–L166](ARCHITECTURE.md#L164-L166)
  - [ ] 3.2 Cancel scan while audio decodes — [Architecture L168–L170](ARCHITECTURE.md#L168-L170)
  - [ ] 3.3 Recover transient audio focus — [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — [Architecture L172–L176](ARCHITECTURE.md#L172-L176)
  - [ ] 3.4 Pause when external route disconnects — [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — [Architecture L178–L182](ARCHITECTURE.md#L178-L182)
  - [ ] 3.5 Handle foreground service start failures — [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — [Architecture L184–L188](ARCHITECTURE.md#L184-L188)
  - [ ] 3.6 Recover persisted URI grants — [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — [Architecture L190–L194](ARCHITECTURE.md#L190-L194)
  - [ ] 3.7 Qualify media-session timing — [Architecture L196–L198](ARCHITECTURE.md#L196-L198)
  - [ ] 3.8 Qualify Android lifecycle — [Architecture L200–L202](ARCHITECTURE.md#L200-L202)
  - [ ] 3.9 Validate Android launcher icon — [Architecture L204–L206](ARCHITECTURE.md#L204-L206)
  - [ ] 3.10 Qualify storage and runtime permissions — [Architecture L208–L210](ARCHITECTURE.md#L208-L210)

### 4. Audio routing, transitions and signal integrity (P0)

- [ ] 4.0 Audio routing, transitions and signal integrity — [Architecture L212–L216](ARCHITECTURE.md#L212-L216)
  - [ ] 4.1 Verify output-device switching and hot plug — [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — [Architecture L218–L222](ARCHITECTURE.md#L218-L222)
  - [ ] 4.2 Diagnose audible transition artifacts — [Architecture L224–L226](ARCHITECTURE.md#L224-L226)
  - [ ] 4.3 Validate gain and headroom envelope — [Architecture L228–L230](ARCHITECTURE.md#L228-L230)
  - [ ] 4.4 Implement compatible true gapless playback — [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — [Architecture L232–L236](ARCHITECTURE.md#L232-L236)
  - [ ] 4.5 Guard dual-deck state transitions — [Architecture L238–L240](ARCHITECTURE.md#L238-L240)
  - [ ] 4.6 Qualify automatic/manual transition settings — [Architecture L242–L244](ARCHITECTURE.md#L242-L244)
  - [ ] 4.7 Validate volume and device recovery — [Architecture L246–L248](ARCHITECTURE.md#L246-L248)
  - [ ] 4.8 Establish audio quality regression — [Architecture L250–L252](ARCHITECTURE.md#L250-L252)

### 5. Queue identity, shuffle and transport (P0)

- [ ] 5.0 Queue identity, shuffle and transport — [Architecture L254–L258](ARCHITECTURE.md#L254-L258)
  - [ ] 5.1 Use a stable shuffle bag — [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — [Architecture L260–L266](ARCHITECTURE.md#L260-L266)
  - [ ] 5.2 Track actual shuffle playback history — [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — [Architecture L268–L272](ARCHITECTURE.md#L268-L272)
  - [ ] 5.3 Define stable queue-entry identity — [Architecture L274–L276](ARCHITECTURE.md#L274-L276)
  - [ ] 5.4 Qualify grouped queue operations — [Architecture L278–L280](ARCHITECTURE.md#L278-L280)
  - [ ] 5.5 Validate clear queue contract — [Architecture L282–L284](ARCHITECTURE.md#L282-L284)
  - [ ] 5.6 Qualify repeat, next, previous and seek — [Architecture L286–L288](ARCHITECTURE.md#L286-L288)
  - [ ] 5.7 Avoid large queue construction stalls — [Architecture L290–L292](ARCHITECTURE.md#L290-L292)
  - [ ] 5.8 Persist queue and recover interrupted writes — [Architecture L294–L296](ARCHITECTURE.md#L294-L296)

### 6. Library import, provenance and reconciliation (P0)

- [ ] 6.0 Library import, provenance and reconciliation — [Architecture L298–L302](ARCHITECTURE.md#L298-L302)
  - [ ] 6.1 Qualify background database writes — [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — [Architecture L304–L308](ARCHITECTURE.md#L304-L308)
    - [ ] 6.1.1 Decouple transport from metadata persistence — [Architecture L310–L312](ARCHITECTURE.md#L310-L312)
  - [ ] 6.2 Detect missing and moved tracks — [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — [Architecture L314–L318](ARCHITECTURE.md#L314-L318)
  - [ ] 6.3 Monitor registered roots incrementally — [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — [Architecture L320–L324](ARCHITECTURE.md#L320-L324)
  - [ ] 6.4 Validate cancellation and progress — [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — [Architecture L326–L330](ARCHITECTURE.md#L326-L330)
  - [ ] 6.5 Qualify filesystem source reconciliation — [Architecture L332–L334](ARCHITECTURE.md#L332-L334)
  - [ ] 6.6 Qualify MediaStore and SAF import — [Architecture L336–L338](ARCHITECTURE.md#L336-L338)
  - [ ] 6.7 Improve cross-provider deduplication — [Architecture L340–L342](ARCHITECTURE.md#L340-L342)
  - [ ] 6.8 Preserve import isolation — [Architecture L344–L346](ARCHITECTURE.md#L344-L346)
  - [x] 6.9 Document existing import architecture — baseline: docs/library-performance.md; docs/android-device-profiling.md — [Architecture L348–L352](ARCHITECTURE.md#L348-L352)

### 7. Metadata, artwork and scalable storage (P0)

- [ ] 7.0 Metadata, artwork and scalable storage — [Architecture L354–L358](ARCHITECTURE.md#L354-L358)
  - [ ] 7.1 Complete rich background metadata — [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — [Architecture L360–L364](ARCHITECTURE.md#L360-L364)
  - [ ] 7.2 Qualify paged library model — [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — [Architecture L366–L370](ARCHITECTURE.md#L366-L370)
  - [ ] 7.3 Surface SQLite initialization errors — [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — [Architecture L372–L376](ARCHITECTURE.md#L372-L376)
  - [ ] 7.4 Validate artwork cache budget — [Architecture L378–L380](ARCHITECTURE.md#L378-L380)
  - [ ] 7.5 Qualify background metadata index — [Architecture L382–L384](ARCHITECTURE.md#L382-L384)
  - [ ] 7.6 Optimize index/search startup — [Architecture L386–L388](ARCHITECTURE.md#L386-L388)
  - [ ] 7.7 Retain reliable tags across sources — [Architecture L390–L392](ARCHITECTURE.md#L390-L392)
  - [ ] 7.8 Qualify storage durability and ownership — [Architecture L394–L396](ARCHITECTURE.md#L394-L396)
  - [x] 7.9 Document source-level cache limits — baseline: src/ArtworkCache.h — [Architecture L398–L402](ARCHITECTURE.md#L398-L402)

### 8. Playlists and durable user data (P0)

- [ ] 8.0 Playlists and durable user data — [Architecture L404–L408](ARCHITECTURE.md#L404-L408)
  - [ ] 8.1 Qualify transactional playlist migration — [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — [Architecture L410–L414](ARCHITECTURE.md#L410-L414)
  - [ ] 8.2 Qualify playlist CRUD and ordering — [Architecture L416–L418](ARCHITECTURE.md#L416-L418)
  - [ ] 8.3 Preserve active queue snapshot — [Architecture L420–L422](ARCHITECTURE.md#L420-L422)
  - [ ] 8.4 Qualify folder playlist creation — [Architecture L424–L426](ARCHITECTURE.md#L424-L426)
  - [ ] 8.5 Validate M3U/M3U8/PLS import and export — [Architecture L428–L430](ARCHITECTURE.md#L428-L430)
  - [ ] 8.6 Qualify Android playlist provider access — [Architecture L432–L434](ARCHITECTURE.md#L432-L434)
  - [ ] 8.7 Recover user state and backups — [Architecture L436–L438](ARCHITECTURE.md#L436-L438)

### 9. Resonance Studio integration (P0)

- [ ] 9.0 Resonance Studio integration — [Architecture L440–L444](ARCHITECTURE.md#L440-L444)
  - [x] 9.1 Document current local integration — baseline: docs/resonance-integration.md — [Architecture L446–L450](ARCHITECTURE.md#L446-L450)
  - [ ] 9.2 Qualify discovery across OS and package layouts — [Architecture L452–L454](ARCHITECTURE.md#L452-L454)
  - [ ] 9.3 Validate completed manifest import — [Architecture L456–L458](ARCHITECTURE.md#L456-L458)
  - [ ] 9.4 Qualify watcher and import coalescing — [Architecture L460–L462](ARCHITECTURE.md#L460-L462)
  - [ ] 9.5 Preserve smart playlist identity and membership — [Architecture L464–L466](ARCHITECTURE.md#L464-L466)
  - [ ] 9.6 Prevent duplicate audio and metadata loss — [Architecture L468–L470](ARCHITECTURE.md#L468-L470)
  - [ ] 9.7 Qualify Flatpak and Snap shared access — [Architecture L472–L474](ARCHITECTURE.md#L472-L474)
  - [ ] 9.8 Design optional mobile export bridge — [Architecture L476–L478](ARCHITECTURE.md#L476-L478)

### 10. Decoded audio analysis pipeline (P0)

- [ ] 10.0 Decoded audio analysis pipeline — [Architecture L480–L484](ARCHITECTURE.md#L480-L484)
  - [ ] 10.1 Move analysis into bounded worker — [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — [Architecture L486–L490](ARCHITECTURE.md#L486-L490)
  - [ ] 10.2 Suspend unused analysis — [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — [Architecture L492–L496](ARCHITECTURE.md#L492-L496)
  - [ ] 10.3 Reuse per-buffer allocations — [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — [Architecture L498–L502](ARCHITECTURE.md#L498-L502)
  - [ ] 10.4 Validate waveform and scope mathematics — [Architecture L504–L506](ARCHITECTURE.md#L504-L506)
  - [ ] 10.5 Validate spectrum and spectrogram — [Architecture L508–L510](ARCHITECTURE.md#L508-L510)
  - [ ] 10.6 Validate stereo and vectorscope — [Architecture L512–L514](ARCHITECTURE.md#L512-L514)
  - [ ] 10.7 Keep analysis capability contract stable — [Architecture L516–L518](ARCHITECTURE.md#L516-L518)
  - [ ] 10.8 Qualify numerical tests with real decode — [Architecture L520–L522](ARCHITECTURE.md#L520-L522)

### 11. Visualizer rendering and adaptive resource policy (P1)

- [ ] 11.0 Visualizer rendering and adaptive resource policy — [Architecture L524–L528](ARCHITECTURE.md#L524-L528)
  - [ ] 11.1 Benchmark visualizer performance — [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — [Architecture L530–L534](ARCHITECTURE.md#L530-L534)
  - [ ] 11.2 Evaluate optional GPU renderer — [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — [Architecture L536–L540](ARCHITECTURE.md#L536-L540)
  - [ ] 11.3 Qualify six built-in visualizers — [Architecture L542–L544](ARCHITECTURE.md#L542-L544)
  - [ ] 11.4 Qualify visual smoothing and transitions — [Architecture L546–L548](ARCHITECTURE.md#L546-L548)
  - [ ] 11.5 Optimize Nebula geometry and particles — [Architecture L550–L552](ARCHITECTURE.md#L550-L552)
  - [ ] 11.6 Verify mobile frame and energy budget — [Architecture L554–L556](ARCHITECTURE.md#L554-L556)
  - [ ] 11.7 Implement adaptive resource lifetime — [Architecture L558–L560](ARCHITECTURE.md#L558-L560)
  - [ ] 11.8 Qualify low-power mode — [Architecture L562–L564](ARCHITECTURE.md#L562-L564)

### 12. Native media controls and desktop integration (P1)

- [ ] 12.0 Native media controls and desktop integration — [Architecture L566–L570](ARCHITECTURE.md#L566-L570)
  - [ ] 12.1 Use stable unique MPRIS track IDs — [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — [Architecture L572–L576](ARCHITECTURE.md#L572-L576)
  - [ ] 12.2 Emit MPRIS Seeked correctly — [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — [Architecture L578–L582](ARCHITECTURE.md#L578-L582)
  - [ ] 12.3 Integrate Windows SMTC — [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — [Architecture L584–L588](ARCHITECTURE.md#L584-L588)
  - [ ] 12.4 Register Linux audio file associations — [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — [Architecture L590–L594](ARCHITECTURE.md#L590-L594)
  - [ ] 12.5 Qualify Plasma controls — [Architecture L596–L598](ARCHITECTURE.md#L596-L598)
  - [ ] 12.6 Evaluate macOS system media controls — [Architecture L600–L602](ARCHITECTURE.md#L600-L602)
  - [ ] 12.7 Qualify media action consistency — [Architecture L604–L606](ARCHITECTURE.md#L604-L606)

### 13. Android TV, mobile and device qualification (P1)

- [ ] 13.0 Android TV, mobile and device qualification — [Architecture L608–L612](ARCHITECTURE.md#L608-L612)
  - [ ] 13.1 Complete TV D-pad focus path — [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — [Architecture L614–L618](ARCHITECTURE.md#L614-L618)
  - [ ] 13.2 Qualify touch and rotation — [Architecture L620–L622](ARCHITECTURE.md#L620-L622)
  - [ ] 13.3 Measure physical Android library scale — [Architecture L624–L626](ARCHITECTURE.md#L624-L626)
  - [ ] 13.4 Qualify Android background battery behavior — [Architecture L628–L630](ARCHITECTURE.md#L628-L630)
  - [ ] 13.5 Validate supported Android ABI/API matrix — [Architecture L632–L634](ARCHITECTURE.md#L632-L634)
  - [ ] 13.6 Preserve Android profile evidence — [Architecture L636–L638](ARCHITECTURE.md#L636-L638)
  - [ ] 13.7 Define store-safe plugin policy — [Architecture L640–L642](ARCHITECTURE.md#L640-L642)

### 14. QML UI, theming and accessibility (P1)

- [ ] 14.0 QML UI, theming and accessibility — [Architecture L644–L648](ARCHITECTURE.md#L644-L648)
  - [ ] 14.1 Complete runtime localization pipeline — [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — [Architecture L650–L654](ARCHITECTURE.md#L650-L654)
  - [ ] 14.2 Automate accessibility and keyboard coverage — [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — [Architecture L656–L660](ARCHITECTURE.md#L656-L660)
  - [ ] 14.3 Repair track overflow menus — [Architecture L662–L664](ARCHITECTURE.md#L662-L664)
  - [ ] 14.4 Qualify visualizer-first responsive layout — [Architecture L666–L668](ARCHITECTURE.md#L666-L668)
  - [ ] 14.5 Qualify complete theme palette — [Architecture L670–L672](ARCHITECTURE.md#L670-L672)
  - [ ] 14.6 Improve settings organization — [Architecture L674–L676](ARCHITECTURE.md#L674-L676)
  - [ ] 14.7 Qualify failure and empty/loading states — [Architecture L678–L680](ARCHITECTURE.md#L678-L680)
  - [ ] 14.8 Preserve UI contract for extensions — [Architecture L682–L684](ARCHITECTURE.md#L682-L684)

### 15. Plugin SDK contracts and compatibility (P0)

- [ ] 15.0 Plugin SDK contracts and compatibility — [Architecture L686–L690](ARCHITECTURE.md#L686-L690)
  - [ ] 15.1 Define versioned SDK metadata — [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — [Architecture L692–L696](ARCHITECTURE.md#L692-L696)
  - [ ] 15.2 Validate native ABI compatibility — [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — [Architecture L698–L702](ARCHITECTURE.md#L698-L702)
  - [ ] 15.3 Document contribution types — [Architecture L704–L706](ARCHITECTURE.md#L704-L706)
  - [ ] 15.4 Qualify bundled and local QML examples — [Architecture L708–L710](ARCHITECTURE.md#L708-L710)
  - [ ] 15.5 Define capability and dependency contract — [Architecture L712–L714](ARCHITECTURE.md#L712-L714)
  - [ ] 15.6 Maintain API compatibility tests — [Architecture L716–L718](ARCHITECTURE.md#L716-L718)
  - [ ] 15.7 Publish SDK documentation independently — [Architecture L720–L722](ARCHITECTURE.md#L720-L722)

### 16. Signed catalog client and package security (P0)

- [ ] 16.0 Signed catalog client and package security — [Architecture L724–L728](ARCHITECTURE.md#L724-L728)
  - [ ] 16.1 Prevent replay of stale signed index — [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — [Architecture L730–L734](ARCHITECTURE.md#L730-L734)
  - [ ] 16.2 Prevent unintended version downgrade — [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — [Architecture L736–L740](ARCHITECTURE.md#L736-L740)
  - [ ] 16.3 Authenticate signing key rotation — [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — [Architecture L742–L746](ARCHITECTURE.md#L742-L746)
  - [ ] 16.4 Detect withdrawn installed plugins — [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — [Architecture L748–L752](ARCHITECTURE.md#L748-L752)
  - [ ] 16.5 Discover updates with controlled installation — [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — [Architecture L754–L758](ARCHITECTURE.md#L754-L758)
  - [ ] 16.6 Improve catalog detail pages — [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — [Architecture L760–L764](ARCHITECTURE.md#L760-L764)
  - [ ] 16.7 Validate download and archive bounds — [Architecture L766–L768](ARCHITECTURE.md#L766-L768)
  - [ ] 16.8 Qualify catalog client failure recovery — [Architecture L770–L772](ARCHITECTURE.md#L770-L772)

### 17. Catalog server, moderation and operations (P0)

- [ ] 17.0 Catalog server, moderation and operations — [Architecture L774–L778](ARCHITECTURE.md#L774-L778)
  - [ ] 17.1 Align server platform selectors — [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — [Architecture L780–L784](ARCHITECTURE.md#L780-L784)
  - [ ] 17.2 Enforce upload quotas and rate limits — [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — [Architecture L786–L790](ARCHITECTURE.md#L786-L790)
  - [ ] 17.3 Unify manifest validation — [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — [Architecture L792–L796](ARCHITECTURE.md#L792-L796)
  - [ ] 17.4 Scale signed index generation — [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — [Architecture L798–L802](ARCHITECTURE.md#L798-L802)
  - [ ] 17.5 Test backup and disaster recovery — [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — [Architecture L804–L808](ARCHITECTURE.md#L804-L808)
  - [ ] 17.6 Add Django/PostgreSQL CI — [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — [Architecture L810–L814](ARCHITECTURE.md#L810-L814)
  - [ ] 17.7 Qualify developer/moderator workflow — [Architecture L816–L818](ARCHITECTURE.md#L816-L818)
  - [ ] 17.8 Document optional deployment boundary — [Architecture L820–L822](ARCHITECTURE.md#L820-L822)

### 18. Privacy, integrity and failure recovery (P0)

- [ ] 18.0 Privacy, integrity and failure recovery — [Architecture L824–L828](ARCHITECTURE.md#L824-L828)
  - [ ] 18.1 Protect stream URL credentials — [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — [Architecture L830–L834](ARCHITECTURE.md#L830-L834)
  - [ ] 18.2 Validate media and file boundaries — [Architecture L836–L838](ARCHITECTURE.md#L836-L838)
  - [ ] 18.3 Protect local databases and preferences — [Architecture L840–L842](ARCHITECTURE.md#L840-L842)
  - [ ] 18.4 Review executable plugin boundary — [Architecture L844–L846](ARCHITECTURE.md#L844-L846)
  - [ ] 18.5 Fault-inject storage and media failures — [Architecture L848–L850](ARCHITECTURE.md#L848-L850)
  - [ ] 18.6 Keep diagnostic data minimal — [Architecture L852–L854](ARCHITECTURE.md#L852-L854)
  - [ ] 18.7 Preserve license and third-party obligations — [Architecture L856–L858](ARCHITECTURE.md#L856-L858)

### 19. Performance, scalability and architectural boundaries (P0)

- [ ] 19.0 Performance, scalability and architectural boundaries — [Architecture L860–L864](ARCHITECTURE.md#L860-L864)
  - [ ] 19.1 Define repeatable end-to-end workload — [Architecture L866–L868](ARCHITECTURE.md#L866-L868)
  - [ ] 19.2 Measure UI and audio responsiveness — [Architecture L870–L872](ARCHITECTURE.md#L870-L872)
  - [ ] 19.3 Bound work queues and thread ownership — [Architecture L874–L876](ARCHITECTURE.md#L874-L876)
  - [ ] 19.4 Evaluate incremental service extraction — [Architecture L878–L880](ARCHITECTURE.md#L878-L880)
  - [ ] 19.5 Optimize cold and warm startup — [Architecture L882–L884](ARCHITECTURE.md#L882-L884)
  - [ ] 19.6 Define cache and unloading policy — [Architecture L886–L888](ARCHITECTURE.md#L886-L888)
  - [ ] 19.7 Verify compatibility snapshots — [Architecture L890–L892](ARCHITECTURE.md#L890-L892)
  - [ ] 19.8 Record benchmark evidence — [Architecture L894–L896](ARCHITECTURE.md#L894-L896)

### 20. Cross-platform CI and installation qualification (P0)

- [ ] 20.0 Cross-platform CI and installation qualification — [Architecture L898–L902](ARCHITECTURE.md#L898-L902)
  - [x] 20.1 Document actual build baseline — baseline: CMakeLists.txt — [Architecture L904–L908](ARCHITECTURE.md#L904-L908)
  - [ ] 20.2 Resolve current Windows x64 CTest failure — [Architecture L910–L912](ARCHITECTURE.md#L910-L912)
  - [x] 20.3 Record historical green CI — baseline: https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822 — [Architecture L914–L918](ARCHITECTURE.md#L914-L918)
  - [ ] 20.4 Qualify unsigned Android PR validation — [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — [Architecture L920–L924](ARCHITECTURE.md#L920-L924)
  - [ ] 20.5 Smoke-test actual installed packages — [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — [Architecture L926–L930](ARCHITECTURE.md#L926-L930)
  - [ ] 20.6 Qualify desktop platform matrix — [Architecture L932–L934](ARCHITECTURE.md#L932-L934)
  - [ ] 20.7 Qualify Arch/CachyOS workflow — [Architecture L936–L938](ARCHITECTURE.md#L936-L938)
  - [ ] 20.8 Maintain targeted test coverage — [Architecture L940–L942](ARCHITECTURE.md#L940-L942)
  - [ ] 20.9 Qualify Android signing-independent tests — [Architecture L944–L946](ARCHITECTURE.md#L944-L946)

### 21. Release, packaging and shared distribution (P0)

- [ ] 21.0 Release, packaging and shared distribution — [Architecture L948–L952](ARCHITECTURE.md#L948-L952)
  - [x] 21.1 Document verified published version — baseline: https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json — [Architecture L954–L958](ARCHITECTURE.md#L954-L958)
  - [ ] 21.2 Synchronize installation docs with releases — [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — [Architecture L960–L964](ARCHITECTURE.md#L960-L964)
  - [ ] 21.3 Complete authenticated OBS publication — [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — [Architecture L966–L970](ARCHITECTURE.md#L966-L970)
  - [ ] 21.4 Qualify macOS signing/notarization — [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — [Architecture L972–L976](ARCHITECTURE.md#L972-L976)
  - [ ] 21.5 Generate actual release SBOM — [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — [Architecture L978–L982](ARCHITECTURE.md#L978-L982)
  - [ ] 21.6 Merge multi-app package indexes atomically — [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — [Architecture L984–L988](ARCHITECTURE.md#L984-L988)
  - [ ] 21.7 Validate exact-candidate publication — [Architecture L990–L992](ARCHITECTURE.md#L990-L992)
  - [ ] 21.8 Qualify Linux channels separately — [Architecture L994–L996](ARCHITECTURE.md#L994-L996)
  - [ ] 21.9 Qualify Windows/macOS/Android distribution — [Architecture L998–L1000](ARCHITECTURE.md#L998-L1000)
  - [ ] 21.10 Optimize package storage and egress — [Architecture L1002–L1004](ARCHITECTURE.md#L1002-L1004)
  - [ ] 21.11 Verify distribution failure recovery — [Architecture L1006–L1008](ARCHITECTURE.md#L1006-L1008)

### 22. Long-term product direction and governance (P2)

- [ ] 22.0 Long-term product direction and governance — [Architecture L1010–L1014](ARCHITECTURE.md#L1010-L1014)
  - [ ] 22.1 Maintain stable references and agent workflow — [Architecture L1016–L1018](ARCHITECTURE.md#L1016-L1018)
  - [ ] 22.2 Map all open issue findings — [Architecture L1020–L1022](ARCHITECTURE.md#L1020-L1022)
  - [ ] 22.3 Preserve existing product constraints — [Architecture L1024–L1026](ARCHITECTURE.md#L1024-L1026)
  - [ ] 22.4 Define proposed stabilization scope — [Architecture L1028–L1030](ARCHITECTURE.md#L1028-L1030)
  - [ ] 22.5 Evaluate optional advanced audio features — [Architecture L1032–L1034](ARCHITECTURE.md#L1032-L1034)
  - [ ] 22.6 Evaluate further local ecosystem integration — [Architecture L1036–L1038](ARCHITECTURE.md#L1036-L1038)
  - [ ] 22.7 Define stable release acceptance — [Architecture L1040–L1042](ARCHITECTURE.md#L1040-L1042)
  - [ ] 22.8 Keep resource strategies visible — [Architecture L1044–L1046](ARCHITECTURE.md#L1044-L1046)

### 23. YoungLion Local Link discovery, sharing and sync (P1)

- [ ] 23.0 YoungLion Local Link discovery, sharing and sync — [Architecture L1048–L1052](ARCHITECTURE.md#L1048-L1052)
  - [ ] 23.1 Define Local Link scope, identities and capabilities — [Architecture L1054–L1058](ARCHITECTURE.md#L1054-L1058)
  - [ ] 23.2 Implement opt-in LAN discovery and availability — [Architecture L1060–L1062](ARCHITECTURE.md#L1060-L1062)
  - [ ] 23.3 Pair peers and enforce scoped access — [Architecture L1064–L1066](ARCHITECTURE.md#L1064-L1066)
  - [ ] 23.4 Version the interoperable Local Link protocol — [Architecture L1068–L1070](ARCHITECTURE.md#L1068-L1070)
  - [ ] 23.5 Model portable playlists, track lists and media manifests — [Architecture L1072–L1074](ARCHITECTURE.md#L1072-L1074)
  - [ ] 23.6 Send and receive one-time collection copies — [Architecture L1076–L1078](ARCHITECTURE.md#L1076-L1078)
  - [ ] 23.7 Link playlists with event-driven owner-to-peer updates — [Architecture L1080–L1082](ARCHITECTURE.md#L1080-L1082)
  - [ ] 23.8 Reconcile offline and conflicting revisions safely — [Architecture L1084–L1086](ARCHITECTURE.md#L1084-L1086)
  - [ ] 23.9 Transfer and cache authorized missing audio — [Architecture L1088–L1090](ARCHITECTURE.md#L1088-L1090)
  - [ ] 23.10 Integrate Studio publishing and existing smart playlist — [Architecture L1092–L1094](ARCHITECTURE.md#L1092-L1094)
  - [ ] 23.11 Apply remote changes through library and linked queue transaction — [Architecture L1096–L1098](ARCHITECTURE.md#L1096-L1098)
  - [ ] 23.12 Expose Local Link controls and transfer diagnostics — [Architecture L1100–L1102](ARCHITECTURE.md#L1100-L1102)
  - [ ] 23.13 Bound performance, background lifecycle and platform permissions — [Architecture L1104–L1106](ARCHITECTURE.md#L1104-L1106)
  - [ ] 23.14 Qualify end-to-end synchronization, trust and recovery — [Architecture L1108–L1110](ARCHITECTURE.md#L1108-L1110)

### 24. Rich track metadata artwork and lyrics (P1)

- [ ] 24.0 Rich track metadata artwork and lyrics — [Architecture L1112–L1116](ARCHITECTURE.md#L1112-L1116)
  - [ ] 24.1 Define canonical track metadata and field visibility — [Architecture L1118–L1120](ARCHITECTURE.md#L1118-L1120)
  - [ ] 24.2 Extract embedded metadata from ordinary and AI-generated audio — [Architecture L1122–L1124](ARCHITECTURE.md#L1122-L1124)
  - [ ] 24.3 Resolve local sidecars and explicit metadata imports safely — [Architecture L1126–L1128](ARCHITECTURE.md#L1126-L1128)
  - [ ] 24.4 Persist metadata enrichment and provenance without altering source media — [Architecture L1130–L1132](ARCHITECTURE.md#L1130-L1132)
  - [ ] 24.5 Handle embedded, imported and shared artwork as bounded assets — [Architecture L1134–L1136](ARCHITECTURE.md#L1134-L1136)
  - [ ] 24.6 Display plain and synchronized song lyrics — [Architecture L1138–L1142](ARCHITECTURE.md#L1138-L1142)
  - [ ] 24.7 Receive Studio published metadata through the local integration — [Architecture L1144–L1146](ARCHITECTURE.md#L1144-L1146)
  - [ ] 24.8 Present track details with progressive disclosure — [Architecture L1148–L1150](ARCHITECTURE.md#L1148-L1150)
  - [ ] 24.9 Support explicit metadata editing and portable export — [Architecture L1152–L1154](ARCHITECTURE.md#L1152-L1154)
  - [ ] 24.10 Synchronize rich metadata, artwork and lyrics through Local Link — [Architecture L1156–L1158](ARCHITECTURE.md#L1156-L1158)
  - [ ] 24.11 Bound indexing, metadata search and UI memory — [Architecture L1160–L1162](ARCHITECTURE.md#L1160-L1162)
  - [ ] 24.12 Qualify metadata round trips and cross-device compatibility — [Architecture L1164–L1166](ARCHITECTURE.md#L1164-L1166)
  - [ ] 24.13 Enforce demand-only metadata lifetime and immediate unloading — [Architecture L1168–L1174](ARCHITECTURE.md#L1168-L1174)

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

## Evidence maintenance

Record completed evidence beside the brief or linked report. Keep specialized docs current when contracts or observed results change. Reconcile future issues without renumbering. No release metadata, request or package changes are implied.
