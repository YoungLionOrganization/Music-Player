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
| Library and integration | 6–9, 19 | Transactional and cancellable scale, metadata/artwork, source reconciliation, Studio integration and real-device resource evidence |
| Visualization and native UX | 10–14 | Analysis isolated, low-power and visualizer budgets, media controls, mobile/TV navigation, localization and accessibility |
| Trusted extension ecosystem | 2, 15–18 | Compatibility, activation/rollback, signed freshness, server validation and privacy; critical safety may proceed immediately |
| Distribution and future | 20–22 | Exact release artifacts and channel qualification, owner-approved next scope only |

Dependencies: 1/5 before 4 and platform transport; 6/7 before 8/9; 10 before 11; 2/15 before 16; 16/17/18 before catalog publication; 20 before 21. 19/22 apply throughout. Preserve specialized docs and legacy snapshot/API compatibility.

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
    - [x] 1.7.1 Retry the selected local file on Linux — [Architecture L82–L84](ARCHITECTURE.md#L82-L84)
    - [ ] 1.7.2 Qualify failure reporting across entries and platforms — [UI verification](#queue-error-visibility-172) — [Architecture L86–L88](ARCHITECTURE.md#L86-L88)
  - [ ] 1.8 Recover interrupted HTTP(S) streams — [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) — [Architecture L90–L94](ARCHITECTURE.md#L90-L94)
  - [ ] 1.9 Qualify playback speed — [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) — [Architecture L96–L100](ARCHITECTURE.md#L96-L100)

### 2. Extension lifecycle and host registry (P0)

- [ ] 2.0 Extension lifecycle and host registry — [Architecture L102–L106](ARCHITECTURE.md#L102-L106)
  - [ ] 2.1 Register disable and remove fixture contributions — [Architecture L108–L110](ARCHITECTURE.md#L108-L110)
  - [ ] 2.2 Reject duplicate IDs and unsafe paths — [Architecture L112–L114](ARCHITECTURE.md#L112-L114)
  - [ ] 2.3 Persist independent enable/disable state — [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) — [Architecture L116–L120](ARCHITECTURE.md#L116-L120)
  - [ ] 2.4 Resolve dependencies and version constraints — [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) — [Architecture L122–L126](ARCHITECTURE.md#L122-L126)
  - [ ] 2.5 Validate staged runtime initialization — [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) — [Architecture L128–L132](ARCHITECTURE.md#L128-L132)
  - [ ] 2.6 Implement safe native unload and uninstall — [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) — [Architecture L134–L138](ARCHITECTURE.md#L134-L138)
  - [ ] 2.7 Collect unreferenced plugin packages — [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) — [Architecture L140–L144](ARCHITECTURE.md#L140-L144)
  - [ ] 2.8 Define least-privilege trust model — [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) — [Architecture L146–L150](ARCHITECTURE.md#L146-L150)
  - [ ] 2.9 Evaluate crash-isolated extension host — [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) — [Architecture L152–L156](ARCHITECTURE.md#L152-L156)
  - [ ] 2.10 Qualify safe mode — [Architecture L158–L160](ARCHITECTURE.md#L158-L160)

### 3. Android controls and media session (P0)

- [ ] 3.0 Android controls and media session — [Architecture L162–L166](ARCHITECTURE.md#L162-L166)
  - [ ] 3.1 Compare provider metadata and system controls — [Architecture L168–L170](ARCHITECTURE.md#L168-L170)
  - [ ] 3.2 Cancel scan while audio decodes — [Architecture L172–L174](ARCHITECTURE.md#L172-L174)
  - [ ] 3.3 Recover transient audio focus — [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — [Architecture L176–L180](ARCHITECTURE.md#L176-L180)
  - [ ] 3.4 Pause when external route disconnects — [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — [Architecture L182–L186](ARCHITECTURE.md#L182-L186)
  - [ ] 3.5 Handle foreground service start failures — [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — [Architecture L188–L192](ARCHITECTURE.md#L188-L192)
  - [ ] 3.6 Recover persisted URI grants — [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — [Architecture L194–L198](ARCHITECTURE.md#L194-L198)
  - [ ] 3.7 Qualify media-session timing — [Architecture L200–L202](ARCHITECTURE.md#L200-L202)
  - [ ] 3.8 Qualify Android lifecycle — [Architecture L204–L206](ARCHITECTURE.md#L204-L206)
  - [ ] 3.9 Validate Android launcher icon — [Architecture L208–L210](ARCHITECTURE.md#L208-L210)
  - [ ] 3.10 Qualify storage and runtime permissions — [Architecture L212–L214](ARCHITECTURE.md#L212-L214)

### 4. Audio routing, transitions and signal integrity (P0)

- [ ] 4.0 Audio routing, transitions and signal integrity — [Architecture L216–L220](ARCHITECTURE.md#L216-L220)
  - [ ] 4.1 Verify output-device switching and hot plug — [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — [Architecture L222–L226](ARCHITECTURE.md#L222-L226)
  - [ ] 4.2 Diagnose audible transition artifacts — [Architecture L228–L230](ARCHITECTURE.md#L228-L230)
  - [ ] 4.3 Validate gain and headroom envelope — [Architecture L232–L234](ARCHITECTURE.md#L232-L234)
  - [ ] 4.4 Implement compatible true gapless playback — [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — [Architecture L236–L240](ARCHITECTURE.md#L236-L240)
  - [ ] 4.5 Guard dual-deck state transitions — [Architecture L242–L244](ARCHITECTURE.md#L242-L244)
  - [ ] 4.6 Qualify automatic/manual transition settings — [Architecture L246–L248](ARCHITECTURE.md#L246-L248)
  - [ ] 4.7 Validate volume and device recovery — [Architecture L250–L252](ARCHITECTURE.md#L250-L252)
  - [ ] 4.8 Establish audio quality regression — [Architecture L254–L256](ARCHITECTURE.md#L254-L256)

### 5. Queue identity, shuffle and transport (P0)

- [ ] 5.0 Queue identity, shuffle and transport — [Architecture L258–L262](ARCHITECTURE.md#L258-L262)
  - [ ] 5.1 Use a stable shuffle bag — [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — [Architecture L264–L268](ARCHITECTURE.md#L264-L268)
  - [ ] 5.2 Track actual shuffle playback history — [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — [Architecture L270–L274](ARCHITECTURE.md#L270-L274)
  - [ ] 5.3 Define stable queue-entry identity — [Architecture L276–L278](ARCHITECTURE.md#L276-L278)
  - [ ] 5.4 Qualify grouped queue operations — [Architecture L280–L282](ARCHITECTURE.md#L280-L282)
  - [ ] 5.5 Validate clear queue contract — [Architecture L284–L286](ARCHITECTURE.md#L284-L286)
  - [ ] 5.6 Qualify repeat, next, previous and seek — [Architecture L288–L290](ARCHITECTURE.md#L288-L290)
  - [ ] 5.7 Avoid large queue construction stalls — [Architecture L292–L294](ARCHITECTURE.md#L292-L294)
  - [ ] 5.8 Persist queue and recover interrupted writes — [Architecture L296–L298](ARCHITECTURE.md#L296-L298)

### 6. Library import, provenance and reconciliation (P0)

- [ ] 6.0 Library import, provenance and reconciliation — [Architecture L300–L304](ARCHITECTURE.md#L300-L304)
  - [ ] 6.1 Qualify background database writes — [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — [Architecture L306–L310](ARCHITECTURE.md#L306-L310)
  - [ ] 6.2 Detect missing and moved tracks — [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — [Architecture L312–L316](ARCHITECTURE.md#L312-L316)
  - [ ] 6.3 Monitor registered roots incrementally — [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — [Architecture L318–L322](ARCHITECTURE.md#L318-L322)
  - [ ] 6.4 Validate cancellation and progress — [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — [Architecture L324–L328](ARCHITECTURE.md#L324-L328)
  - [ ] 6.5 Qualify filesystem source reconciliation — [Architecture L330–L332](ARCHITECTURE.md#L330-L332)
  - [ ] 6.6 Qualify MediaStore and SAF import — [Architecture L334–L336](ARCHITECTURE.md#L334-L336)
  - [ ] 6.7 Improve cross-provider deduplication — [Architecture L338–L340](ARCHITECTURE.md#L338-L340)
  - [ ] 6.8 Preserve import isolation — [Architecture L342–L344](ARCHITECTURE.md#L342-L344)
  - [x] 6.9 Document existing import architecture — baseline: docs/library-performance.md; docs/android-device-profiling.md — [Architecture L346–L350](ARCHITECTURE.md#L346-L350)

### 7. Metadata, artwork and scalable storage (P0)

- [ ] 7.0 Metadata, artwork and scalable storage — [Architecture L352–L356](ARCHITECTURE.md#L352-L356)
  - [ ] 7.1 Complete rich background metadata — [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — [Architecture L358–L362](ARCHITECTURE.md#L358-L362)
  - [ ] 7.2 Qualify paged library model — [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — [Architecture L364–L368](ARCHITECTURE.md#L364-L368)
  - [ ] 7.3 Surface SQLite initialization errors — [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — [Architecture L370–L374](ARCHITECTURE.md#L370-L374)
  - [ ] 7.4 Validate artwork cache budget — [Architecture L376–L378](ARCHITECTURE.md#L376-L378)
  - [ ] 7.5 Qualify background metadata index — [Architecture L380–L382](ARCHITECTURE.md#L380-L382)
  - [ ] 7.6 Optimize index/search startup — [Architecture L384–L386](ARCHITECTURE.md#L384-L386)
  - [ ] 7.7 Retain reliable tags across sources — [Architecture L388–L390](ARCHITECTURE.md#L388-L390)
  - [ ] 7.8 Qualify storage durability and ownership — [Architecture L392–L394](ARCHITECTURE.md#L392-L394)
  - [x] 7.9 Document source-level cache limits — baseline: src/ArtworkCache.h — [Architecture L396–L400](ARCHITECTURE.md#L396-L400)

### 8. Playlists and durable user data (P0)

- [ ] 8.0 Playlists and durable user data — [Architecture L402–L406](ARCHITECTURE.md#L402-L406)
  - [ ] 8.1 Qualify transactional playlist migration — [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — [Architecture L408–L412](ARCHITECTURE.md#L408-L412)
  - [ ] 8.2 Qualify playlist CRUD and ordering — [Architecture L414–L416](ARCHITECTURE.md#L414-L416)
  - [ ] 8.3 Preserve active queue snapshot — [Architecture L418–L420](ARCHITECTURE.md#L418-L420)
  - [ ] 8.4 Qualify folder playlist creation — [Architecture L422–L424](ARCHITECTURE.md#L422-L424)
  - [ ] 8.5 Validate M3U/M3U8/PLS import and export — [Architecture L426–L428](ARCHITECTURE.md#L426-L428)
  - [ ] 8.6 Qualify Android playlist provider access — [Architecture L430–L432](ARCHITECTURE.md#L430-L432)
  - [ ] 8.7 Recover user state and backups — [Architecture L434–L436](ARCHITECTURE.md#L434-L436)

### 9. Resonance Studio integration (P0)

- [ ] 9.0 Resonance Studio integration — [Architecture L438–L442](ARCHITECTURE.md#L438-L442)
  - [x] 9.1 Document current local integration — baseline: docs/resonance-integration.md — [Architecture L444–L448](ARCHITECTURE.md#L444-L448)
  - [ ] 9.2 Qualify discovery across OS and package layouts — [Architecture L450–L452](ARCHITECTURE.md#L450-L452)
  - [ ] 9.3 Validate completed manifest import — [Architecture L454–L456](ARCHITECTURE.md#L454-L456)
  - [ ] 9.4 Qualify watcher and import coalescing — [Architecture L458–L460](ARCHITECTURE.md#L458-L460)
  - [ ] 9.5 Preserve smart playlist identity and membership — [Architecture L462–L464](ARCHITECTURE.md#L462-L464)
  - [ ] 9.6 Prevent duplicate audio and metadata loss — [Architecture L466–L468](ARCHITECTURE.md#L466-L468)
  - [ ] 9.7 Qualify Flatpak and Snap shared access — [Architecture L470–L472](ARCHITECTURE.md#L470-L472)
  - [ ] 9.8 Design optional mobile export bridge — [Architecture L474–L476](ARCHITECTURE.md#L474-L476)

### 10. Decoded audio analysis pipeline (P0)

- [ ] 10.0 Decoded audio analysis pipeline — [Architecture L478–L482](ARCHITECTURE.md#L478-L482)
  - [ ] 10.1 Move analysis into bounded worker — [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — [Architecture L484–L488](ARCHITECTURE.md#L484-L488)
  - [ ] 10.2 Suspend unused analysis — [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — [Architecture L490–L494](ARCHITECTURE.md#L490-L494)
  - [ ] 10.3 Reuse per-buffer allocations — [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — [Architecture L496–L500](ARCHITECTURE.md#L496-L500)
  - [ ] 10.4 Validate waveform and scope mathematics — [Architecture L502–L504](ARCHITECTURE.md#L502-L504)
  - [ ] 10.5 Validate spectrum and spectrogram — [Architecture L506–L508](ARCHITECTURE.md#L506-L508)
  - [ ] 10.6 Validate stereo and vectorscope — [Architecture L510–L512](ARCHITECTURE.md#L510-L512)
  - [ ] 10.7 Keep analysis capability contract stable — [Architecture L514–L516](ARCHITECTURE.md#L514-L516)
  - [ ] 10.8 Qualify numerical tests with real decode — [Architecture L518–L520](ARCHITECTURE.md#L518-L520)

### 11. Visualizer rendering and adaptive resource policy (P1)

- [ ] 11.0 Visualizer rendering and adaptive resource policy — [Architecture L522–L526](ARCHITECTURE.md#L522-L526)
  - [ ] 11.1 Benchmark visualizer performance — [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — [Architecture L528–L532](ARCHITECTURE.md#L528-L532)
  - [ ] 11.2 Evaluate optional GPU renderer — [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — [Architecture L534–L538](ARCHITECTURE.md#L534-L538)
  - [ ] 11.3 Qualify six built-in visualizers — [Architecture L540–L542](ARCHITECTURE.md#L540-L542)
  - [ ] 11.4 Qualify visual smoothing and transitions — [Architecture L544–L546](ARCHITECTURE.md#L544-L546)
  - [ ] 11.5 Optimize Nebula geometry and particles — [Architecture L548–L550](ARCHITECTURE.md#L548-L550)
  - [ ] 11.6 Verify mobile frame and energy budget — [Architecture L552–L554](ARCHITECTURE.md#L552-L554)
  - [ ] 11.7 Implement adaptive resource lifetime — [Architecture L556–L558](ARCHITECTURE.md#L556-L558)
  - [ ] 11.8 Qualify low-power mode — [Architecture L560–L562](ARCHITECTURE.md#L560-L562)

### 12. Native media controls and desktop integration (P1)

- [ ] 12.0 Native media controls and desktop integration — [Architecture L564–L568](ARCHITECTURE.md#L564-L568)
  - [ ] 12.1 Use stable unique MPRIS track IDs — [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — [Architecture L570–L574](ARCHITECTURE.md#L570-L574)
  - [ ] 12.2 Emit MPRIS Seeked correctly — [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — [Architecture L576–L580](ARCHITECTURE.md#L576-L580)
  - [ ] 12.3 Integrate Windows SMTC — [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — [Architecture L582–L586](ARCHITECTURE.md#L582-L586)
  - [ ] 12.4 Register Linux audio file associations — [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — [Architecture L588–L592](ARCHITECTURE.md#L588-L592)
  - [ ] 12.5 Qualify Plasma controls — [Architecture L594–L596](ARCHITECTURE.md#L594-L596)
  - [ ] 12.6 Evaluate macOS system media controls — [Architecture L598–L600](ARCHITECTURE.md#L598-L600)
  - [ ] 12.7 Qualify media action consistency — [Architecture L602–L604](ARCHITECTURE.md#L602-L604)

### 13. Android TV, mobile and device qualification (P1)

- [ ] 13.0 Android TV, mobile and device qualification — [Architecture L606–L610](ARCHITECTURE.md#L606-L610)
  - [ ] 13.1 Complete TV D-pad focus path — [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — [Architecture L612–L616](ARCHITECTURE.md#L612-L616)
  - [ ] 13.2 Qualify touch and rotation — [Architecture L618–L620](ARCHITECTURE.md#L618-L620)
  - [ ] 13.3 Measure physical Android library scale — [Architecture L622–L624](ARCHITECTURE.md#L622-L624)
  - [ ] 13.4 Qualify Android background battery behavior — [Architecture L626–L628](ARCHITECTURE.md#L626-L628)
  - [ ] 13.5 Validate supported Android ABI/API matrix — [Architecture L630–L632](ARCHITECTURE.md#L630-L632)
  - [ ] 13.6 Preserve Android profile evidence — [Architecture L634–L636](ARCHITECTURE.md#L634-L636)
  - [ ] 13.7 Define store-safe plugin policy — [Architecture L638–L640](ARCHITECTURE.md#L638-L640)

### 14. QML UI, theming and accessibility (P1)

- [ ] 14.0 QML UI, theming and accessibility — [Architecture L642–L646](ARCHITECTURE.md#L642-L646)
  - [ ] 14.1 Complete runtime localization pipeline — [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — [Architecture L648–L652](ARCHITECTURE.md#L648-L652)
  - [ ] 14.2 Automate accessibility and keyboard coverage — [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — [Architecture L654–L658](ARCHITECTURE.md#L654-L658)
  - [ ] 14.3 Repair track overflow menus — [Architecture L660–L662](ARCHITECTURE.md#L660-L662)
  - [ ] 14.4 Qualify visualizer-first responsive layout — [Architecture L664–L666](ARCHITECTURE.md#L664-L666)
  - [ ] 14.5 Qualify complete theme palette — [Architecture L668–L670](ARCHITECTURE.md#L668-L670)
  - [ ] 14.6 Improve settings organization — [Architecture L672–L674](ARCHITECTURE.md#L672-L674)
  - [ ] 14.7 Qualify failure and empty/loading states — [Architecture L676–L678](ARCHITECTURE.md#L676-L678)
  - [ ] 14.8 Preserve UI contract for extensions — [Architecture L680–L682](ARCHITECTURE.md#L680-L682)

### 15. Plugin SDK contracts and compatibility (P0)

- [ ] 15.0 Plugin SDK contracts and compatibility — [Architecture L684–L688](ARCHITECTURE.md#L684-L688)
  - [ ] 15.1 Define versioned SDK metadata — [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — [Architecture L690–L694](ARCHITECTURE.md#L690-L694)
  - [ ] 15.2 Validate native ABI compatibility — [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — [Architecture L696–L700](ARCHITECTURE.md#L696-L700)
  - [ ] 15.3 Document contribution types — [Architecture L702–L704](ARCHITECTURE.md#L702-L704)
  - [ ] 15.4 Qualify bundled and local QML examples — [Architecture L706–L708](ARCHITECTURE.md#L706-L708)
  - [ ] 15.5 Define capability and dependency contract — [Architecture L710–L712](ARCHITECTURE.md#L710-L712)
  - [ ] 15.6 Maintain API compatibility tests — [Architecture L714–L716](ARCHITECTURE.md#L714-L716)
  - [ ] 15.7 Publish SDK documentation independently — [Architecture L718–L720](ARCHITECTURE.md#L718-L720)

### 16. Signed catalog client and package security (P0)

- [ ] 16.0 Signed catalog client and package security — [Architecture L722–L726](ARCHITECTURE.md#L722-L726)
  - [ ] 16.1 Prevent replay of stale signed index — [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — [Architecture L728–L732](ARCHITECTURE.md#L728-L732)
  - [ ] 16.2 Prevent unintended version downgrade — [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — [Architecture L734–L738](ARCHITECTURE.md#L734-L738)
  - [ ] 16.3 Authenticate signing key rotation — [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — [Architecture L740–L744](ARCHITECTURE.md#L740-L744)
  - [ ] 16.4 Detect withdrawn installed plugins — [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — [Architecture L746–L750](ARCHITECTURE.md#L746-L750)
  - [ ] 16.5 Discover updates with controlled installation — [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — [Architecture L752–L756](ARCHITECTURE.md#L752-L756)
  - [ ] 16.6 Improve catalog detail pages — [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — [Architecture L758–L762](ARCHITECTURE.md#L758-L762)
  - [ ] 16.7 Validate download and archive bounds — [Architecture L764–L766](ARCHITECTURE.md#L764-L766)
  - [ ] 16.8 Qualify catalog client failure recovery — [Architecture L768–L770](ARCHITECTURE.md#L768-L770)

### 17. Catalog server, moderation and operations (P0)

- [ ] 17.0 Catalog server, moderation and operations — [Architecture L772–L776](ARCHITECTURE.md#L772-L776)
  - [ ] 17.1 Align server platform selectors — [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — [Architecture L778–L782](ARCHITECTURE.md#L778-L782)
  - [ ] 17.2 Enforce upload quotas and rate limits — [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — [Architecture L784–L788](ARCHITECTURE.md#L784-L788)
  - [ ] 17.3 Unify manifest validation — [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — [Architecture L790–L794](ARCHITECTURE.md#L790-L794)
  - [ ] 17.4 Scale signed index generation — [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — [Architecture L796–L800](ARCHITECTURE.md#L796-L800)
  - [ ] 17.5 Test backup and disaster recovery — [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — [Architecture L802–L806](ARCHITECTURE.md#L802-L806)
  - [ ] 17.6 Add Django/PostgreSQL CI — [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — [Architecture L808–L812](ARCHITECTURE.md#L808-L812)
  - [ ] 17.7 Qualify developer/moderator workflow — [Architecture L814–L816](ARCHITECTURE.md#L814-L816)
  - [ ] 17.8 Document optional deployment boundary — [Architecture L818–L820](ARCHITECTURE.md#L818-L820)

### 18. Privacy, integrity and failure recovery (P0)

- [ ] 18.0 Privacy, integrity and failure recovery — [Architecture L822–L826](ARCHITECTURE.md#L822-L826)
  - [ ] 18.1 Protect stream URL credentials — [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — [Architecture L828–L832](ARCHITECTURE.md#L828-L832)
  - [ ] 18.2 Validate media and file boundaries — [Architecture L834–L836](ARCHITECTURE.md#L834-L836)
  - [ ] 18.3 Protect local databases and preferences — [Architecture L838–L840](ARCHITECTURE.md#L838-L840)
  - [ ] 18.4 Review executable plugin boundary — [Architecture L842–L844](ARCHITECTURE.md#L842-L844)
  - [ ] 18.5 Fault-inject storage and media failures — [Architecture L846–L848](ARCHITECTURE.md#L846-L848)
  - [ ] 18.6 Keep diagnostic data minimal — [Architecture L850–L852](ARCHITECTURE.md#L850-L852)
  - [ ] 18.7 Preserve license and third-party obligations — [Architecture L854–L856](ARCHITECTURE.md#L854-L856)

### 19. Performance, scalability and architectural boundaries (P0)

- [ ] 19.0 Performance, scalability and architectural boundaries — [Architecture L858–L862](ARCHITECTURE.md#L858-L862)
  - [ ] 19.1 Define repeatable end-to-end workload — [Architecture L864–L866](ARCHITECTURE.md#L864-L866)
  - [ ] 19.2 Measure UI and audio responsiveness — [Architecture L868–L870](ARCHITECTURE.md#L868-L870)
  - [ ] 19.3 Bound work queues and thread ownership — [Architecture L872–L874](ARCHITECTURE.md#L872-L874)
  - [ ] 19.4 Evaluate incremental service extraction — [Architecture L876–L878](ARCHITECTURE.md#L876-L878)
  - [ ] 19.5 Optimize cold and warm startup — [Architecture L880–L882](ARCHITECTURE.md#L880-L882)
  - [ ] 19.6 Define cache and unloading policy — [Architecture L884–L886](ARCHITECTURE.md#L884-L886)
  - [ ] 19.7 Verify compatibility snapshots — [Architecture L888–L890](ARCHITECTURE.md#L888-L890)
  - [ ] 19.8 Record benchmark evidence — [Architecture L892–L894](ARCHITECTURE.md#L892-L894)

### 20. Cross-platform CI and installation qualification (P0)

- [ ] 20.0 Cross-platform CI and installation qualification — [Architecture L896–L900](ARCHITECTURE.md#L896-L900)
  - [x] 20.1 Document actual build baseline — baseline: CMakeLists.txt — [Architecture L902–L906](ARCHITECTURE.md#L902-L906)
  - [ ] 20.2 Resolve current Windows x64 CTest failure — [Architecture L908–L910](ARCHITECTURE.md#L908-L910)
  - [x] 20.3 Record historical green CI — baseline: https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822 — [Architecture L912–L916](ARCHITECTURE.md#L912-L916)
  - [ ] 20.4 Qualify unsigned Android PR validation — [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — [Architecture L918–L922](ARCHITECTURE.md#L918-L922)
  - [ ] 20.5 Smoke-test actual installed packages — [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — [Architecture L924–L928](ARCHITECTURE.md#L924-L928)
  - [ ] 20.6 Qualify desktop platform matrix — [Architecture L930–L932](ARCHITECTURE.md#L930-L932)
  - [ ] 20.7 Qualify Arch/CachyOS workflow — [Architecture L934–L936](ARCHITECTURE.md#L934-L936)
  - [ ] 20.8 Maintain targeted test coverage — [Architecture L938–L940](ARCHITECTURE.md#L938-L940)
  - [ ] 20.9 Qualify Android signing-independent tests — [Architecture L942–L944](ARCHITECTURE.md#L942-L944)

### 21. Release, packaging and shared distribution (P0)

- [ ] 21.0 Release, packaging and shared distribution — [Architecture L946–L950](ARCHITECTURE.md#L946-L950)
  - [x] 21.1 Document verified published version — baseline: https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json — [Architecture L952–L956](ARCHITECTURE.md#L952-L956)
  - [ ] 21.2 Synchronize installation docs with releases — [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — [Architecture L958–L962](ARCHITECTURE.md#L958-L962)
  - [ ] 21.3 Complete authenticated OBS publication — [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — [Architecture L964–L968](ARCHITECTURE.md#L964-L968)
  - [ ] 21.4 Qualify macOS signing/notarization — [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — [Architecture L970–L974](ARCHITECTURE.md#L970-L974)
  - [ ] 21.5 Generate actual release SBOM — [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — [Architecture L976–L980](ARCHITECTURE.md#L976-L980)
  - [ ] 21.6 Merge multi-app package indexes atomically — [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — [Architecture L982–L986](ARCHITECTURE.md#L982-L986)
  - [ ] 21.7 Validate exact-candidate publication — [Architecture L988–L990](ARCHITECTURE.md#L988-L990)
  - [ ] 21.8 Qualify Linux channels separately — [Architecture L992–L994](ARCHITECTURE.md#L992-L994)
  - [ ] 21.9 Qualify Windows/macOS/Android distribution — [Architecture L996–L998](ARCHITECTURE.md#L996-L998)
  - [ ] 21.10 Optimize package storage and egress — [Architecture L1000–L1002](ARCHITECTURE.md#L1000-L1002)
  - [ ] 21.11 Verify distribution failure recovery — [Architecture L1004–L1006](ARCHITECTURE.md#L1004-L1006)

### 22. Long-term product direction and governance (P2)

- [ ] 22.0 Long-term product direction and governance — [Architecture L1008–L1012](ARCHITECTURE.md#L1008-L1012)
  - [ ] 22.1 Maintain stable references and agent workflow — [Architecture L1014–L1016](ARCHITECTURE.md#L1014-L1016)
  - [ ] 22.2 Map all open issue findings — [Architecture L1018–L1020](ARCHITECTURE.md#L1018-L1020)
  - [ ] 22.3 Preserve existing product constraints — [Architecture L1022–L1024](ARCHITECTURE.md#L1022-L1024)
  - [ ] 22.4 Define proposed stabilization scope — [Architecture L1026–L1028](ARCHITECTURE.md#L1026-L1028)
  - [ ] 22.5 Evaluate optional advanced audio features — [Architecture L1030–L1032](ARCHITECTURE.md#L1030-L1032)
  - [ ] 22.6 Evaluate further local ecosystem integration — [Architecture L1034–L1036](ARCHITECTURE.md#L1034-L1036)
  - [ ] 22.7 Define stable release acceptance — [Architecture L1038–L1040](ARCHITECTURE.md#L1038-L1040)
  - [ ] 22.8 Keep resource strategies visible — [Architecture L1042–L1044](ARCHITECTURE.md#L1042-L1044)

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

### Windows x64 CTest (20.2)

[CI #311](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49031720587/job/150817037061) stopped `player-queue` with `Cannot publish Studio fixture: Access is denied.` The failed replacement prevented the live queue group from receiving the new snapshot. The fixture in `tests/player-queue.cpp` retries failed atomic renames up to 20 attempts and includes a Windows case that holds the history file open for the first attempt.

Local verification used Debian 13 x86_64, Qt 6.8.3 and a PulseAudio null sink, with the change based on `2902f97bccd3a65b61f327bd2b4649551211c4c9`. `ctest --test-dir /workspace/work/music-build --output-on-failure` passed all eight tests with isolated Qt test data. A synthetic `EACCES` on the Studio history rename failed before the retry and passed with it. A persistent `EACCES` still failed after 20 attempts. The changed revision still needs a Windows x64 CI run.

### Local-file recovery (1.7)

On Debian 13 x86_64 with Qt 6.8.3, FFmpeg and a PulseAudio null sink, `ctest --test-dir /workspace/work/music-build -R '^player-queue$' --output-on-failure` reproduced the failure on `d6f048f267cf247e9871ba022c417fb59267c0f4` with the new cases in `tests/player-queue.cpp`. Both a missing WAV and a corrupt WAV stayed selected with an error under Repeat One. Replacing either with valid PCM at the same path left Play stalled until `Player::play()` reloaded `InvalidMedia` for the selected local file. The repaired file started playing with its error cleared and queue preserved.

### Queue error visibility (1.7.2)

An offscreen Qt Quick check at `a4a1e61030dc8a867f37d092e81678c85eb5438e` exercised the bundled `MusicPlayerContent/PlayerShell.qml` on Debian 13 x86_64 with Qt 6.8.3 and FFmpeg. The queue contained a valid PCM WAV, a missing path, a corrupt WAV and a valid WAV with mode `000`. The check activated each row and returned to the valid track at 400×720 and 1120×720.

At that revision, the playback bar showed `Could not open file` and also showed `Live` in the wide layout. Switching tracks cleared the error, and the queue had no row-level indicator.

With the change based on `65f3a076215bd61e925dbd4efa12c43056f24d81`, the same six cases showed `Playback failed` on the affected rows. The label fit in each row and stayed visible after switching to the valid track. The failed local files showed neither `Live` nor the previous track's duration. `tests/player-queue.cpp` also verified reordering, duplicate rows for the same URL and clearing the mark after a successful reload. `ctest --test-dir /workspace/work/music-build --output-on-failure` passed all eight tests.

Revision `a9a95ab325dbd873a788e31435ba32a087a1096c` adds `queue-errors-ui` to the desktop CTest matrix. The test activates missing and corrupt WAV rows in the bundled shell at 400×720 and 1120×720, checks the visible row label and empty playback end label, then selects the valid track and confirms that the failure mark remains. The Android test build also exercises an unavailable MediaStore `content:` URI.

| Target | Observed result |
| --- | --- |
| Debian 13 x86_64, Qt 6.8.3, FFmpeg, PulseAudio null sink | `ctest --test-dir /workspace/work/music-build -R '^queue-errors-ui$' -V` passed all four layout and file cases. The full suite passed 9/9. |
| Windows ARM64 | `queue-errors-ui` passed. CTest passed 8/8. [CI #315 job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49165169040/job/151242895246) |
| Windows x64 | `queue-errors-ui` passed. CTest passed 8/8. [CI #315 job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49165169040/job/151242895296) |
| macOS ARM64 | `queue-errors-ui` passed. CTest passed 8/8. [CI #315 job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49165169040/job/151242895326) |
| macOS x64 | `queue-errors-ui` passed. CTest passed 8/8. [CI #315 job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49165169040/job/151242895228) |
| Android arm64-v8a | Unsigned APK build and package checks passed. [CI #315 build job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49165169040/job/151242895242) |
| Android 35 x86_64 emulator | The debug APK built with Qt 6.8.3 and `BUILD_TESTING=ON` logged `YLQueueErrors PASS` in both 400×648 and 1120×1360 logical-pixel layouts. Each run checked a missing WAV, a corrupt WAV and an unavailable MediaStore URI. The failure label remained on the inactive row and the playback end label was empty for the failed source. |

The local Android emulator used software CPU emulation. The GitHub emulator job stopped during APK packaging when Maven Central returned HTTP 429. Physical Android ARM64 runtime validation remains blocked because no device is accessible. The emulator runtime and ARM64 APK build results above provide separate evidence. [GitHub emulator attempt](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49167259735/job/151249579022)

The desktop follow-up at `b478deaeade3ea3d33014618bbcb2ecb87f46ea3` adds a valid WAV with read access denied. `tests/queue-errors-ui.h` uses an NTFS read-data deny rule for the test user on Windows and mode `000` on macOS and Linux. The fixture must exist and reject a read before the UI test can proceed. On Debian 13 x86_64, Qt 6.8.3 and FFmpeg, `ctest --test-dir /workspace/work/music-build -R '^queue-errors-ui$' -V` logged `Permission denied` and passed the unreadable-file case at 400×720 and 1120×720. With a PulseAudio null sink, the full suite passed 9/9. [CI #316](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49370259846)

| Read-permission target | Observed result at 400×720 and 1120×720 |
| --- | --- |
| Windows ARM64 | `queue-errors-ui` passed the NTFS read-data denial case. CTest passed 8/8. [CI job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49370259846/job/151940850405) |
| Windows x64 | `queue-errors-ui` passed the NTFS read-data denial case. CTest passed 8/8. [CI job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49370259846/job/151940850750) |
| macOS ARM64 | `queue-errors-ui` passed the unreadable WAV case. CTest passed 8/8. [CI job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49370259846/job/151940850494) |
| macOS x64 | `queue-errors-ui` passed the unreadable WAV case. CTest passed 8/8. [CI job](https://github.com/YoungLionOrganization/Music-Player/actions/runs/49370259846/job/151940850787) |
