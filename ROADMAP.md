# YoungLion Music Player — Granular Delivery Roadmap

Audit baseline: `04070e30f856d17693da39ce4051f35c0760b0d2` (2026-12-13). [Architecture](ARCHITECTURE.md), [agent contract](AGENT.md), [agent workflow](AGENTS.md). v0.3.0 is published, not a new release authorization. All 60 open issues mapped; current CI #311 failed Windows x64 CTest.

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
  - [ ] 1.5 Qualify local audio formats and backend — [Architecture L68–L70](ARCHITECTURE.md#L68-L70)
  - [ ] 1.6 Preserve session restoration — [Architecture L72–L74](ARCHITECTURE.md#L72-L74)
  - [ ] 1.7 Handle corrupted queue entries — [#8](https://github.com/YoungLionOrganization/Music-Player/issues/8) — [Architecture L76–L80](ARCHITECTURE.md#L76-L80)
  - [ ] 1.8 Recover interrupted HTTP(S) streams — [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) — [Architecture L82–L86](ARCHITECTURE.md#L82-L86)
  - [ ] 1.9 Qualify playback speed — [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) — [Architecture L88–L92](ARCHITECTURE.md#L88-L92)

### 2. Extension lifecycle and host registry (P0)

- [ ] 2.0 Extension lifecycle and host registry — [Architecture L94–L98](ARCHITECTURE.md#L94-L98)
  - [ ] 2.1 Register disable and remove fixture contributions — [Architecture L100–L102](ARCHITECTURE.md#L100-L102)
  - [ ] 2.2 Reject duplicate IDs and unsafe paths — [Architecture L104–L106](ARCHITECTURE.md#L104-L106)
  - [ ] 2.3 Persist independent enable/disable state — [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) — [Architecture L108–L112](ARCHITECTURE.md#L108-L112)
  - [ ] 2.4 Resolve dependencies and version constraints — [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) — [Architecture L114–L118](ARCHITECTURE.md#L114-L118)
  - [ ] 2.5 Validate staged runtime initialization — [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) — [Architecture L120–L124](ARCHITECTURE.md#L120-L124)
  - [ ] 2.6 Implement safe native unload and uninstall — [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) — [Architecture L126–L130](ARCHITECTURE.md#L126-L130)
  - [ ] 2.7 Collect unreferenced plugin packages — [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) — [Architecture L132–L136](ARCHITECTURE.md#L132-L136)
  - [ ] 2.8 Define least-privilege trust model — [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) — [Architecture L138–L142](ARCHITECTURE.md#L138-L142)
  - [ ] 2.9 Evaluate crash-isolated extension host — [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) — [Architecture L144–L148](ARCHITECTURE.md#L144-L148)
  - [ ] 2.10 Qualify safe mode — [Architecture L150–L152](ARCHITECTURE.md#L150-L152)

### 3. Android controls and media session (P0)

- [ ] 3.0 Android controls and media session — [Architecture L154–L158](ARCHITECTURE.md#L154-L158)
  - [ ] 3.1 Compare provider metadata and system controls — [Architecture L160–L162](ARCHITECTURE.md#L160-L162)
  - [ ] 3.2 Cancel scan while audio decodes — [Architecture L164–L166](ARCHITECTURE.md#L164-L166)
  - [ ] 3.3 Recover transient audio focus — [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — [Architecture L168–L172](ARCHITECTURE.md#L168-L172)
  - [ ] 3.4 Pause when external route disconnects — [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — [Architecture L174–L178](ARCHITECTURE.md#L174-L178)
  - [ ] 3.5 Handle foreground service start failures — [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — [Architecture L180–L184](ARCHITECTURE.md#L180-L184)
  - [ ] 3.6 Recover persisted URI grants — [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — [Architecture L186–L190](ARCHITECTURE.md#L186-L190)
  - [ ] 3.7 Qualify media-session timing — [Architecture L192–L194](ARCHITECTURE.md#L192-L194)
  - [ ] 3.8 Qualify Android lifecycle — [Architecture L196–L198](ARCHITECTURE.md#L196-L198)
  - [ ] 3.9 Validate Android launcher icon — [Architecture L200–L202](ARCHITECTURE.md#L200-L202)
  - [ ] 3.10 Qualify storage and runtime permissions — [Architecture L204–L206](ARCHITECTURE.md#L204-L206)

### 4. Audio routing, transitions and signal integrity (P0)

- [ ] 4.0 Audio routing, transitions and signal integrity — [Architecture L208–L212](ARCHITECTURE.md#L208-L212)
  - [ ] 4.1 Verify output-device switching and hot plug — [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — [Architecture L214–L218](ARCHITECTURE.md#L214-L218)
  - [ ] 4.2 Diagnose audible transition artifacts — [Architecture L220–L222](ARCHITECTURE.md#L220-L222)
  - [ ] 4.3 Validate gain and headroom envelope — [Architecture L224–L226](ARCHITECTURE.md#L224-L226)
  - [ ] 4.4 Implement compatible true gapless playback — [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — [Architecture L228–L232](ARCHITECTURE.md#L228-L232)
  - [ ] 4.5 Guard dual-deck state transitions — [Architecture L234–L236](ARCHITECTURE.md#L234-L236)
  - [ ] 4.6 Qualify automatic/manual transition settings — [Architecture L238–L240](ARCHITECTURE.md#L238-L240)
  - [ ] 4.7 Validate volume and device recovery — [Architecture L242–L244](ARCHITECTURE.md#L242-L244)
  - [ ] 4.8 Establish audio quality regression — [Architecture L246–L248](ARCHITECTURE.md#L246-L248)

### 5. Queue identity, shuffle and transport (P0)

- [ ] 5.0 Queue identity, shuffle and transport — [Architecture L250–L254](ARCHITECTURE.md#L250-L254)
  - [ ] 5.1 Use a stable shuffle bag — [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — [Architecture L256–L260](ARCHITECTURE.md#L256-L260)
  - [ ] 5.2 Track actual shuffle playback history — [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — [Architecture L262–L266](ARCHITECTURE.md#L262-L266)
  - [ ] 5.3 Define stable queue-entry identity — [Architecture L268–L270](ARCHITECTURE.md#L268-L270)
  - [ ] 5.4 Qualify grouped queue operations — [Architecture L272–L274](ARCHITECTURE.md#L272-L274)
  - [ ] 5.5 Validate clear queue contract — [Architecture L276–L278](ARCHITECTURE.md#L276-L278)
  - [ ] 5.6 Qualify repeat, next, previous and seek — [Architecture L280–L282](ARCHITECTURE.md#L280-L282)
  - [ ] 5.7 Avoid large queue construction stalls — [Architecture L284–L286](ARCHITECTURE.md#L284-L286)
  - [ ] 5.8 Persist queue and recover interrupted writes — [Architecture L288–L290](ARCHITECTURE.md#L288-L290)

### 6. Library import, provenance and reconciliation (P0)

- [ ] 6.0 Library import, provenance and reconciliation — [Architecture L292–L296](ARCHITECTURE.md#L292-L296)
  - [ ] 6.1 Qualify background database writes — [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — [Architecture L298–L302](ARCHITECTURE.md#L298-L302)
  - [ ] 6.2 Detect missing and moved tracks — [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — [Architecture L304–L308](ARCHITECTURE.md#L304-L308)
  - [ ] 6.3 Monitor registered roots incrementally — [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — [Architecture L310–L314](ARCHITECTURE.md#L310-L314)
  - [ ] 6.4 Validate cancellation and progress — [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — [Architecture L316–L320](ARCHITECTURE.md#L316-L320)
  - [ ] 6.5 Qualify filesystem source reconciliation — [Architecture L322–L324](ARCHITECTURE.md#L322-L324)
  - [ ] 6.6 Qualify MediaStore and SAF import — [Architecture L326–L328](ARCHITECTURE.md#L326-L328)
  - [ ] 6.7 Improve cross-provider deduplication — [Architecture L330–L332](ARCHITECTURE.md#L330-L332)
  - [ ] 6.8 Preserve import isolation — [Architecture L334–L336](ARCHITECTURE.md#L334-L336)
  - [x] 6.9 Document existing import architecture — baseline: docs/library-performance.md; docs/android-device-profiling.md — [Architecture L338–L342](ARCHITECTURE.md#L338-L342)

### 7. Metadata, artwork and scalable storage (P0)

- [ ] 7.0 Metadata, artwork and scalable storage — [Architecture L344–L348](ARCHITECTURE.md#L344-L348)
  - [ ] 7.1 Complete rich background metadata — [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — [Architecture L350–L354](ARCHITECTURE.md#L350-L354)
  - [ ] 7.2 Qualify paged library model — [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — [Architecture L356–L360](ARCHITECTURE.md#L356-L360)
  - [ ] 7.3 Surface SQLite initialization errors — [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — [Architecture L362–L366](ARCHITECTURE.md#L362-L366)
  - [ ] 7.4 Validate artwork cache budget — [Architecture L368–L370](ARCHITECTURE.md#L368-L370)
  - [ ] 7.5 Qualify background metadata index — [Architecture L372–L374](ARCHITECTURE.md#L372-L374)
  - [ ] 7.6 Optimize index/search startup — [Architecture L376–L378](ARCHITECTURE.md#L376-L378)
  - [ ] 7.7 Retain reliable tags across sources — [Architecture L380–L382](ARCHITECTURE.md#L380-L382)
  - [ ] 7.8 Qualify storage durability and ownership — [Architecture L384–L386](ARCHITECTURE.md#L384-L386)
  - [x] 7.9 Document source-level cache limits — baseline: src/ArtworkCache.h — [Architecture L388–L392](ARCHITECTURE.md#L388-L392)

### 8. Playlists and durable user data (P0)

- [ ] 8.0 Playlists and durable user data — [Architecture L394–L398](ARCHITECTURE.md#L394-L398)
  - [ ] 8.1 Qualify transactional playlist migration — [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — [Architecture L400–L404](ARCHITECTURE.md#L400-L404)
  - [ ] 8.2 Qualify playlist CRUD and ordering — [Architecture L406–L408](ARCHITECTURE.md#L406-L408)
  - [ ] 8.3 Preserve active queue snapshot — [Architecture L410–L412](ARCHITECTURE.md#L410-L412)
  - [ ] 8.4 Qualify folder playlist creation — [Architecture L414–L416](ARCHITECTURE.md#L414-L416)
  - [ ] 8.5 Validate M3U/M3U8/PLS import and export — [Architecture L418–L420](ARCHITECTURE.md#L418-L420)
  - [ ] 8.6 Qualify Android playlist provider access — [Architecture L422–L424](ARCHITECTURE.md#L422-L424)
  - [ ] 8.7 Recover user state and backups — [Architecture L426–L428](ARCHITECTURE.md#L426-L428)

### 9. Resonance Studio integration (P0)

- [ ] 9.0 Resonance Studio integration — [Architecture L430–L434](ARCHITECTURE.md#L430-L434)
  - [x] 9.1 Document current local integration — baseline: docs/resonance-integration.md — [Architecture L436–L440](ARCHITECTURE.md#L436-L440)
  - [ ] 9.2 Qualify discovery across OS and package layouts — [Architecture L442–L444](ARCHITECTURE.md#L442-L444)
  - [ ] 9.3 Validate completed manifest import — [Architecture L446–L448](ARCHITECTURE.md#L446-L448)
  - [ ] 9.4 Qualify watcher and import coalescing — [Architecture L450–L452](ARCHITECTURE.md#L450-L452)
  - [ ] 9.5 Preserve smart playlist identity and membership — [Architecture L454–L456](ARCHITECTURE.md#L454-L456)
  - [ ] 9.6 Prevent duplicate audio and metadata loss — [Architecture L458–L460](ARCHITECTURE.md#L458-L460)
  - [ ] 9.7 Qualify Flatpak and Snap shared access — [Architecture L462–L464](ARCHITECTURE.md#L462-L464)
  - [ ] 9.8 Design optional mobile export bridge — [Architecture L466–L468](ARCHITECTURE.md#L466-L468)

### 10. Decoded audio analysis pipeline (P0)

- [ ] 10.0 Decoded audio analysis pipeline — [Architecture L470–L474](ARCHITECTURE.md#L470-L474)
  - [ ] 10.1 Move analysis into bounded worker — [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — [Architecture L476–L480](ARCHITECTURE.md#L476-L480)
  - [ ] 10.2 Suspend unused analysis — [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — [Architecture L482–L486](ARCHITECTURE.md#L482-L486)
  - [ ] 10.3 Reuse per-buffer allocations — [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — [Architecture L488–L492](ARCHITECTURE.md#L488-L492)
  - [ ] 10.4 Validate waveform and scope mathematics — [Architecture L494–L496](ARCHITECTURE.md#L494-L496)
  - [ ] 10.5 Validate spectrum and spectrogram — [Architecture L498–L500](ARCHITECTURE.md#L498-L500)
  - [ ] 10.6 Validate stereo and vectorscope — [Architecture L502–L504](ARCHITECTURE.md#L502-L504)
  - [ ] 10.7 Keep analysis capability contract stable — [Architecture L506–L508](ARCHITECTURE.md#L506-L508)
  - [ ] 10.8 Qualify numerical tests with real decode — [Architecture L510–L512](ARCHITECTURE.md#L510-L512)

### 11. Visualizer rendering and adaptive resource policy (P1)

- [ ] 11.0 Visualizer rendering and adaptive resource policy — [Architecture L514–L518](ARCHITECTURE.md#L514-L518)
  - [ ] 11.1 Benchmark visualizer performance — [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — [Architecture L520–L524](ARCHITECTURE.md#L520-L524)
  - [ ] 11.2 Evaluate optional GPU renderer — [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — [Architecture L526–L530](ARCHITECTURE.md#L526-L530)
  - [ ] 11.3 Qualify six built-in visualizers — [Architecture L532–L534](ARCHITECTURE.md#L532-L534)
  - [ ] 11.4 Qualify visual smoothing and transitions — [Architecture L536–L538](ARCHITECTURE.md#L536-L538)
  - [ ] 11.5 Optimize Nebula geometry and particles — [Architecture L540–L542](ARCHITECTURE.md#L540-L542)
  - [ ] 11.6 Verify mobile frame and energy budget — [Architecture L544–L546](ARCHITECTURE.md#L544-L546)
  - [ ] 11.7 Implement adaptive resource lifetime — [Architecture L548–L550](ARCHITECTURE.md#L548-L550)
  - [ ] 11.8 Qualify low-power mode — [Architecture L552–L554](ARCHITECTURE.md#L552-L554)

### 12. Native media controls and desktop integration (P1)

- [ ] 12.0 Native media controls and desktop integration — [Architecture L556–L560](ARCHITECTURE.md#L556-L560)
  - [ ] 12.1 Use stable unique MPRIS track IDs — [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — [Architecture L562–L566](ARCHITECTURE.md#L562-L566)
  - [ ] 12.2 Emit MPRIS Seeked correctly — [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — [Architecture L568–L572](ARCHITECTURE.md#L568-L572)
  - [ ] 12.3 Integrate Windows SMTC — [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — [Architecture L574–L578](ARCHITECTURE.md#L574-L578)
  - [ ] 12.4 Register Linux audio file associations — [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — [Architecture L580–L584](ARCHITECTURE.md#L580-L584)
  - [ ] 12.5 Qualify Plasma controls — [Architecture L586–L588](ARCHITECTURE.md#L586-L588)
  - [ ] 12.6 Evaluate macOS system media controls — [Architecture L590–L592](ARCHITECTURE.md#L590-L592)
  - [ ] 12.7 Qualify media action consistency — [Architecture L594–L596](ARCHITECTURE.md#L594-L596)

### 13. Android TV, mobile and device qualification (P1)

- [ ] 13.0 Android TV, mobile and device qualification — [Architecture L598–L602](ARCHITECTURE.md#L598-L602)
  - [ ] 13.1 Complete TV D-pad focus path — [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — [Architecture L604–L608](ARCHITECTURE.md#L604-L608)
  - [ ] 13.2 Qualify touch and rotation — [Architecture L610–L612](ARCHITECTURE.md#L610-L612)
  - [ ] 13.3 Measure physical Android library scale — [Architecture L614–L616](ARCHITECTURE.md#L614-L616)
  - [ ] 13.4 Qualify Android background battery behavior — [Architecture L618–L620](ARCHITECTURE.md#L618-L620)
  - [ ] 13.5 Validate supported Android ABI/API matrix — [Architecture L622–L624](ARCHITECTURE.md#L622-L624)
  - [ ] 13.6 Preserve Android profile evidence — [Architecture L626–L628](ARCHITECTURE.md#L626-L628)
  - [ ] 13.7 Define store-safe plugin policy — [Architecture L630–L632](ARCHITECTURE.md#L630-L632)

### 14. QML UI, theming and accessibility (P1)

- [ ] 14.0 QML UI, theming and accessibility — [Architecture L634–L638](ARCHITECTURE.md#L634-L638)
  - [ ] 14.1 Complete runtime localization pipeline — [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — [Architecture L640–L644](ARCHITECTURE.md#L640-L644)
  - [ ] 14.2 Automate accessibility and keyboard coverage — [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — [Architecture L646–L650](ARCHITECTURE.md#L646-L650)
  - [ ] 14.3 Repair track overflow menus — [Architecture L652–L654](ARCHITECTURE.md#L652-L654)
  - [ ] 14.4 Qualify visualizer-first responsive layout — [Architecture L656–L658](ARCHITECTURE.md#L656-L658)
  - [ ] 14.5 Qualify complete theme palette — [Architecture L660–L662](ARCHITECTURE.md#L660-L662)
  - [ ] 14.6 Improve settings organization — [Architecture L664–L666](ARCHITECTURE.md#L664-L666)
  - [ ] 14.7 Qualify failure and empty/loading states — [Architecture L668–L670](ARCHITECTURE.md#L668-L670)
  - [ ] 14.8 Preserve UI contract for extensions — [Architecture L672–L674](ARCHITECTURE.md#L672-L674)

### 15. Plugin SDK contracts and compatibility (P0)

- [ ] 15.0 Plugin SDK contracts and compatibility — [Architecture L676–L680](ARCHITECTURE.md#L676-L680)
  - [ ] 15.1 Define versioned SDK metadata — [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — [Architecture L682–L686](ARCHITECTURE.md#L682-L686)
  - [ ] 15.2 Validate native ABI compatibility — [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — [Architecture L688–L692](ARCHITECTURE.md#L688-L692)
  - [ ] 15.3 Document contribution types — [Architecture L694–L696](ARCHITECTURE.md#L694-L696)
  - [ ] 15.4 Qualify bundled and local QML examples — [Architecture L698–L700](ARCHITECTURE.md#L698-L700)
  - [ ] 15.5 Define capability and dependency contract — [Architecture L702–L704](ARCHITECTURE.md#L702-L704)
  - [ ] 15.6 Maintain API compatibility tests — [Architecture L706–L708](ARCHITECTURE.md#L706-L708)
  - [ ] 15.7 Publish SDK documentation independently — [Architecture L710–L712](ARCHITECTURE.md#L710-L712)

### 16. Signed catalog client and package security (P0)

- [ ] 16.0 Signed catalog client and package security — [Architecture L714–L718](ARCHITECTURE.md#L714-L718)
  - [ ] 16.1 Prevent replay of stale signed index — [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — [Architecture L720–L724](ARCHITECTURE.md#L720-L724)
  - [ ] 16.2 Prevent unintended version downgrade — [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — [Architecture L726–L730](ARCHITECTURE.md#L726-L730)
  - [ ] 16.3 Authenticate signing key rotation — [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — [Architecture L732–L736](ARCHITECTURE.md#L732-L736)
  - [ ] 16.4 Detect withdrawn installed plugins — [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — [Architecture L738–L742](ARCHITECTURE.md#L738-L742)
  - [ ] 16.5 Discover updates with controlled installation — [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — [Architecture L744–L748](ARCHITECTURE.md#L744-L748)
  - [ ] 16.6 Improve catalog detail pages — [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — [Architecture L750–L754](ARCHITECTURE.md#L750-L754)
  - [ ] 16.7 Validate download and archive bounds — [Architecture L756–L758](ARCHITECTURE.md#L756-L758)
  - [ ] 16.8 Qualify catalog client failure recovery — [Architecture L760–L762](ARCHITECTURE.md#L760-L762)

### 17. Catalog server, moderation and operations (P0)

- [ ] 17.0 Catalog server, moderation and operations — [Architecture L764–L768](ARCHITECTURE.md#L764-L768)
  - [ ] 17.1 Align server platform selectors — [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — [Architecture L770–L774](ARCHITECTURE.md#L770-L774)
  - [ ] 17.2 Enforce upload quotas and rate limits — [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — [Architecture L776–L780](ARCHITECTURE.md#L776-L780)
  - [ ] 17.3 Unify manifest validation — [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — [Architecture L782–L786](ARCHITECTURE.md#L782-L786)
  - [ ] 17.4 Scale signed index generation — [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — [Architecture L788–L792](ARCHITECTURE.md#L788-L792)
  - [ ] 17.5 Test backup and disaster recovery — [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — [Architecture L794–L798](ARCHITECTURE.md#L794-L798)
  - [ ] 17.6 Add Django/PostgreSQL CI — [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — [Architecture L800–L804](ARCHITECTURE.md#L800-L804)
  - [ ] 17.7 Qualify developer/moderator workflow — [Architecture L806–L808](ARCHITECTURE.md#L806-L808)
  - [ ] 17.8 Document optional deployment boundary — [Architecture L810–L812](ARCHITECTURE.md#L810-L812)

### 18. Privacy, integrity and failure recovery (P0)

- [ ] 18.0 Privacy, integrity and failure recovery — [Architecture L814–L818](ARCHITECTURE.md#L814-L818)
  - [ ] 18.1 Protect stream URL credentials — [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — [Architecture L820–L824](ARCHITECTURE.md#L820-L824)
  - [ ] 18.2 Validate media and file boundaries — [Architecture L826–L828](ARCHITECTURE.md#L826-L828)
  - [ ] 18.3 Protect local databases and preferences — [Architecture L830–L832](ARCHITECTURE.md#L830-L832)
  - [ ] 18.4 Review executable plugin boundary — [Architecture L834–L836](ARCHITECTURE.md#L834-L836)
  - [ ] 18.5 Fault-inject storage and media failures — [Architecture L838–L840](ARCHITECTURE.md#L838-L840)
  - [ ] 18.6 Keep diagnostic data minimal — [Architecture L842–L844](ARCHITECTURE.md#L842-L844)
  - [ ] 18.7 Preserve license and third-party obligations — [Architecture L846–L848](ARCHITECTURE.md#L846-L848)

### 19. Performance, scalability and architectural boundaries (P0)

- [ ] 19.0 Performance, scalability and architectural boundaries — [Architecture L850–L854](ARCHITECTURE.md#L850-L854)
  - [ ] 19.1 Define repeatable end-to-end workload — [Architecture L856–L858](ARCHITECTURE.md#L856-L858)
  - [ ] 19.2 Measure UI and audio responsiveness — [Architecture L860–L862](ARCHITECTURE.md#L860-L862)
  - [ ] 19.3 Bound work queues and thread ownership — [Architecture L864–L866](ARCHITECTURE.md#L864-L866)
  - [ ] 19.4 Evaluate incremental service extraction — [Architecture L868–L870](ARCHITECTURE.md#L868-L870)
  - [ ] 19.5 Optimize cold and warm startup — [Architecture L872–L874](ARCHITECTURE.md#L872-L874)
  - [ ] 19.6 Define cache and unloading policy — [Architecture L876–L878](ARCHITECTURE.md#L876-L878)
  - [ ] 19.7 Verify compatibility snapshots — [Architecture L880–L882](ARCHITECTURE.md#L880-L882)
  - [ ] 19.8 Record benchmark evidence — [Architecture L884–L886](ARCHITECTURE.md#L884-L886)

### 20. Cross-platform CI and installation qualification (P0)

- [ ] 20.0 Cross-platform CI and installation qualification — [Architecture L888–L892](ARCHITECTURE.md#L888-L892)
  - [x] 20.1 Document actual build baseline — baseline: CMakeLists.txt — [Architecture L894–L898](ARCHITECTURE.md#L894-L898)
  - [ ] 20.2 Resolve current Windows x64 CTest failure — [Architecture L900–L902](ARCHITECTURE.md#L900-L902)
  - [x] 20.3 Record historical green CI — baseline: https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822 — [Architecture L904–L908](ARCHITECTURE.md#L904-L908)
  - [ ] 20.4 Qualify unsigned Android PR validation — [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — [Architecture L910–L914](ARCHITECTURE.md#L910-L914)
  - [ ] 20.5 Smoke-test actual installed packages — [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — [Architecture L916–L920](ARCHITECTURE.md#L916-L920)
  - [ ] 20.6 Qualify desktop platform matrix — [Architecture L922–L924](ARCHITECTURE.md#L922-L924)
  - [ ] 20.7 Qualify Arch/CachyOS workflow — [Architecture L926–L928](ARCHITECTURE.md#L926-L928)
  - [ ] 20.8 Maintain targeted test coverage — [Architecture L930–L932](ARCHITECTURE.md#L930-L932)
  - [ ] 20.9 Qualify Android signing-independent tests — [Architecture L934–L936](ARCHITECTURE.md#L934-L936)

### 21. Release, packaging and shared distribution (P0)

- [ ] 21.0 Release, packaging and shared distribution — [Architecture L938–L942](ARCHITECTURE.md#L938-L942)
  - [x] 21.1 Document verified published version — baseline: https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json — [Architecture L944–L948](ARCHITECTURE.md#L944-L948)
  - [ ] 21.2 Synchronize installation docs with releases — [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — [Architecture L950–L954](ARCHITECTURE.md#L950-L954)
  - [ ] 21.3 Complete authenticated OBS publication — [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — [Architecture L956–L960](ARCHITECTURE.md#L956-L960)
  - [ ] 21.4 Qualify macOS signing/notarization — [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — [Architecture L962–L966](ARCHITECTURE.md#L962-L966)
  - [ ] 21.5 Generate actual release SBOM — [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — [Architecture L968–L972](ARCHITECTURE.md#L968-L972)
  - [ ] 21.6 Merge multi-app package indexes atomically — [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — [Architecture L974–L978](ARCHITECTURE.md#L974-L978)
  - [ ] 21.7 Validate exact-candidate publication — [Architecture L980–L982](ARCHITECTURE.md#L980-L982)
  - [ ] 21.8 Qualify Linux channels separately — [Architecture L984–L986](ARCHITECTURE.md#L984-L986)
  - [ ] 21.9 Qualify Windows/macOS/Android distribution — [Architecture L988–L990](ARCHITECTURE.md#L988-L990)
  - [ ] 21.10 Optimize package storage and egress — [Architecture L992–L994](ARCHITECTURE.md#L992-L994)
  - [ ] 21.11 Verify distribution failure recovery — [Architecture L996–L998](ARCHITECTURE.md#L996-L998)

### 22. Long-term product direction and governance (P2)

- [ ] 22.0 Long-term product direction and governance — [Architecture L1000–L1004](ARCHITECTURE.md#L1000-L1004)
  - [ ] 22.1 Maintain stable references and agent workflow — [Architecture L1006–L1008](ARCHITECTURE.md#L1006-L1008)
  - [ ] 22.2 Map all open issue findings — [Architecture L1010–L1012](ARCHITECTURE.md#L1010-L1012)
  - [ ] 22.3 Preserve existing product constraints — [Architecture L1014–L1016](ARCHITECTURE.md#L1014-L1016)
  - [ ] 22.4 Define proposed stabilization scope — [Architecture L1018–L1020](ARCHITECTURE.md#L1018-L1020)
  - [ ] 22.5 Evaluate optional advanced audio features — [Architecture L1022–L1024](ARCHITECTURE.md#L1022-L1024)
  - [ ] 22.6 Evaluate further local ecosystem integration — [Architecture L1026–L1028](ARCHITECTURE.md#L1026-L1028)
  - [ ] 22.7 Define stable release acceptance — [Architecture L1030–L1032](ARCHITECTURE.md#L1030-L1032)
  - [ ] 22.8 Keep resource strategies visible — [Architecture L1034–L1036](ARCHITECTURE.md#L1034-L1036)

### 23. YoungLion Local Link discovery, sharing and sync (P1)

- [ ] 23.0 YoungLion Local Link discovery, sharing and sync — [Architecture L1038–L1042](ARCHITECTURE.md#L1038-L1042)
  - [ ] 23.1 Define Local Link scope, identities and capabilities — [Architecture L1044–L1048](ARCHITECTURE.md#L1044-L1048)
  - [ ] 23.2 Implement opt-in LAN discovery and availability — [Architecture L1050–L1052](ARCHITECTURE.md#L1050-L1052)
  - [ ] 23.3 Pair peers and enforce scoped access — [Architecture L1054–L1056](ARCHITECTURE.md#L1054-L1056)
  - [ ] 23.4 Version the interoperable Local Link protocol — [Architecture L1058–L1060](ARCHITECTURE.md#L1058-L1060)
  - [ ] 23.5 Model portable playlists, track lists and media manifests — [Architecture L1062–L1064](ARCHITECTURE.md#L1062-L1064)
  - [ ] 23.6 Send and receive one-time collection copies — [Architecture L1066–L1068](ARCHITECTURE.md#L1066-L1068)
  - [ ] 23.7 Link playlists with event-driven owner-to-peer updates — [Architecture L1070–L1072](ARCHITECTURE.md#L1070-L1072)
  - [ ] 23.8 Reconcile offline and conflicting revisions safely — [Architecture L1074–L1076](ARCHITECTURE.md#L1074-L1076)
  - [ ] 23.9 Transfer and cache authorized missing audio — [Architecture L1078–L1080](ARCHITECTURE.md#L1078-L1080)
  - [ ] 23.10 Integrate Studio publishing and existing smart playlist — [Architecture L1082–L1084](ARCHITECTURE.md#L1082-L1084)
  - [ ] 23.11 Apply remote changes through library and linked queue transaction — [Architecture L1086–L1088](ARCHITECTURE.md#L1086-L1088)
  - [ ] 23.12 Expose Local Link controls and transfer diagnostics — [Architecture L1090–L1092](ARCHITECTURE.md#L1090-L1092)
  - [ ] 23.13 Bound performance, background lifecycle and platform permissions — [Architecture L1094–L1096](ARCHITECTURE.md#L1094-L1096)
  - [ ] 23.14 Qualify end-to-end synchronization, trust and recovery — [Architecture L1098–L1100](ARCHITECTURE.md#L1098-L1100)

### 24. Rich track metadata artwork and lyrics (P1)

- [ ] 24.0 Rich track metadata artwork and lyrics — [Architecture L1102–L1106](ARCHITECTURE.md#L1102-L1106)
  - [ ] 24.1 Define canonical track metadata and field visibility — [Architecture L1108–L1110](ARCHITECTURE.md#L1108-L1110)
  - [ ] 24.2 Extract embedded metadata from ordinary and AI-generated audio — [Architecture L1112–L1114](ARCHITECTURE.md#L1112-L1114)
  - [ ] 24.3 Resolve local sidecars and explicit metadata imports safely — [Architecture L1116–L1118](ARCHITECTURE.md#L1116-L1118)
  - [ ] 24.4 Persist metadata enrichment and provenance without altering source media — [Architecture L1120–L1122](ARCHITECTURE.md#L1120-L1122)
  - [ ] 24.5 Handle embedded, imported and shared artwork as bounded assets — [Architecture L1124–L1126](ARCHITECTURE.md#L1124-L1126)
  - [ ] 24.6 Display plain and synchronized song lyrics — [Architecture L1128–L1130](ARCHITECTURE.md#L1128-L1130)
  - [ ] 24.7 Receive Studio published metadata through the local integration — [Architecture L1132–L1134](ARCHITECTURE.md#L1132-L1134)
  - [ ] 24.8 Present track details with progressive disclosure — [Architecture L1136–L1138](ARCHITECTURE.md#L1136-L1138)
  - [ ] 24.9 Support explicit metadata editing and portable export — [Architecture L1140–L1142](ARCHITECTURE.md#L1140-L1142)
  - [ ] 24.10 Synchronize rich metadata, artwork and lyrics through Local Link — [Architecture L1144–L1146](ARCHITECTURE.md#L1144-L1146)
  - [ ] 24.11 Bound indexing, metadata search and UI memory — [Architecture L1148–L1150](ARCHITECTURE.md#L1148-L1150)
  - [ ] 24.12 Qualify metadata round trips and cross-device compatibility — [Architecture L1152–L1154](ARCHITECTURE.md#L1152-L1154)
  - [ ] 24.13 Enforce demand-only metadata lifetime and immediate unloading — [Architecture L1156–L1162](ARCHITECTURE.md#L1156-L1162)

## Open issue coverage

Snapshot: 2026-12-13; 60 open issues, not pull requests. No issue mutations. Several audit reports predate newer implementations; acceptance, not blind reimplementation, is the objective.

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

## Evidence maintenance

Record completed evidence beside the brief or linked report. Keep specialized docs current when contracts or observed results change. Reconcile future issues without renumbering. No release metadata, request or package changes are implied.
