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
  - [ ] 1.8 Recover interrupted HTTP(S) streams — [#7](https://github.com/YoungLionOrganization/Music-Player/issues/7) — [Architecture L122–L126](ARCHITECTURE.md#L122-L126)
  - [ ] 1.9 Qualify playback speed — [#10](https://github.com/YoungLionOrganization/Music-Player/issues/10) — [Architecture L128–L132](ARCHITECTURE.md#L128-L132)

### 2. Extension lifecycle and host registry (P0)

- [ ] 2.0 Extension lifecycle and host registry — [Architecture L134–L138](ARCHITECTURE.md#L134-L138)
  - [ ] 2.1 Register disable and remove fixture contributions — [Architecture L140–L142](ARCHITECTURE.md#L140-L142)
  - [ ] 2.2 Reject duplicate IDs and unsafe paths — [Architecture L144–L146](ARCHITECTURE.md#L144-L146)
  - [ ] 2.3 Persist independent enable/disable state — [#27](https://github.com/YoungLionOrganization/Music-Player/issues/27) — [Architecture L148–L152](ARCHITECTURE.md#L148-L152)
  - [ ] 2.4 Resolve dependencies and version constraints — [#26](https://github.com/YoungLionOrganization/Music-Player/issues/26) — [Architecture L154–L158](ARCHITECTURE.md#L154-L158)
  - [ ] 2.5 Validate staged runtime initialization — [#32](https://github.com/YoungLionOrganization/Music-Player/issues/32) — [Architecture L160–L164](ARCHITECTURE.md#L160-L164)
  - [ ] 2.6 Implement safe native unload and uninstall — [#28](https://github.com/YoungLionOrganization/Music-Player/issues/28) — [Architecture L166–L170](ARCHITECTURE.md#L166-L170)
  - [ ] 2.7 Collect unreferenced plugin packages — [#31](https://github.com/YoungLionOrganization/Music-Player/issues/31) — [Architecture L172–L176](ARCHITECTURE.md#L172-L176)
  - [ ] 2.8 Define least-privilege trust model — [#29](https://github.com/YoungLionOrganization/Music-Player/issues/29) — [Architecture L178–L182](ARCHITECTURE.md#L178-L182)
  - [ ] 2.9 Evaluate crash-isolated extension host — [#30](https://github.com/YoungLionOrganization/Music-Player/issues/30) — [Architecture L184–L188](ARCHITECTURE.md#L184-L188)
  - [ ] 2.10 Qualify safe mode — [Architecture L190–L192](ARCHITECTURE.md#L190-L192)

### 3. Android controls and media session (P0)

- [ ] 3.0 Android controls and media session — [Architecture L194–L198](ARCHITECTURE.md#L194-L198)
  - [ ] 3.1 Compare provider metadata and system controls — [Architecture L200–L204](ARCHITECTURE.md#L200-L204)
  - [ ] 3.2 Cancel scan while audio decodes — [Architecture L206–L208](ARCHITECTURE.md#L206-L208)
  - [ ] 3.3 Recover transient audio focus — [#43](https://github.com/YoungLionOrganization/Music-Player/issues/43) — [Architecture L210–L214](ARCHITECTURE.md#L210-L214)
  - [ ] 3.4 Pause when external route disconnects — [#44](https://github.com/YoungLionOrganization/Music-Player/issues/44) — [Architecture L216–L220](ARCHITECTURE.md#L216-L220)
  - [ ] 3.5 Handle foreground service start failures — [#46](https://github.com/YoungLionOrganization/Music-Player/issues/46) — [Architecture L222–L226](ARCHITECTURE.md#L222-L226)
  - [ ] 3.6 Recover persisted URI grants — [#45](https://github.com/YoungLionOrganization/Music-Player/issues/45) — [Architecture L228–L234](ARCHITECTURE.md#L228-L234)
  - [ ] 3.7 Qualify media-session timing — [Architecture L236–L238](ARCHITECTURE.md#L236-L238)
  - [ ] 3.8 Qualify Android lifecycle — [Architecture L240–L242](ARCHITECTURE.md#L240-L242)
  - [ ] 3.9 Validate Android launcher icon — [Architecture L244–L246](ARCHITECTURE.md#L244-L246)
  - [ ] 3.10 Qualify storage and runtime permissions — [Architecture L248–L250](ARCHITECTURE.md#L248-L250)

### 4. Audio routing, transitions and signal integrity (P0)

- [ ] 4.0 Audio routing, transitions and signal integrity — [Architecture L252–L256](ARCHITECTURE.md#L252-L256)
  - [ ] 4.1 Verify output-device switching and hot plug — [#5](https://github.com/YoungLionOrganization/Music-Player/issues/5) — [Architecture L258–L262](ARCHITECTURE.md#L258-L262)
  - [ ] 4.2 Diagnose audible transition artifacts — [Architecture L264–L266](ARCHITECTURE.md#L264-L266)
  - [ ] 4.3 Validate gain and headroom envelope — [Architecture L268–L270](ARCHITECTURE.md#L268-L270)
  - [ ] 4.4 Implement compatible true gapless playback — [#6](https://github.com/YoungLionOrganization/Music-Player/issues/6) — [Architecture L272–L278](ARCHITECTURE.md#L272-L278)
  - [ ] 4.5 Guard dual-deck state transitions — [Architecture L280–L282](ARCHITECTURE.md#L280-L282)
  - [ ] 4.6 Qualify automatic/manual transition settings — [Architecture L284–L286](ARCHITECTURE.md#L284-L286)
  - [ ] 4.7 Validate volume and device recovery — [Architecture L288–L290](ARCHITECTURE.md#L288-L290)
  - [ ] 4.8 Establish audio quality regression — [Architecture L292–L294](ARCHITECTURE.md#L292-L294)

### 5. Queue identity, shuffle and transport (P0)

- [ ] 5.0 Queue identity, shuffle and transport — [Architecture L296–L300](ARCHITECTURE.md#L296-L300)
  - [ ] 5.1 Use a stable shuffle bag — [#3](https://github.com/YoungLionOrganization/Music-Player/issues/3) — [Architecture L302–L308](ARCHITECTURE.md#L302-L308)
  - [ ] 5.2 Track actual shuffle playback history — [#4](https://github.com/YoungLionOrganization/Music-Player/issues/4) — [Architecture L310–L314](ARCHITECTURE.md#L310-L314)
  - [ ] 5.3 Define stable queue-entry identity — [Architecture L316–L318](ARCHITECTURE.md#L316-L318)
  - [ ] 5.4 Qualify grouped queue operations — [Architecture L320–L322](ARCHITECTURE.md#L320-L322)
  - [ ] 5.5 Validate clear queue contract — [Architecture L324–L326](ARCHITECTURE.md#L324-L326)
  - [ ] 5.6 Qualify repeat, next, previous and seek — [Architecture L328–L330](ARCHITECTURE.md#L328-L330)
  - [ ] 5.7 Avoid large queue construction stalls — [Architecture L332–L334](ARCHITECTURE.md#L332-L334)
  - [ ] 5.8 Persist queue and recover interrupted writes — [Architecture L336–L338](ARCHITECTURE.md#L336-L338)

### 6. Library import, provenance and reconciliation (P0)

- [ ] 6.0 Library import, provenance and reconciliation — [Architecture L340–L344](ARCHITECTURE.md#L340-L344)
  - [ ] 6.1 Qualify background database writes — [#12](https://github.com/YoungLionOrganization/Music-Player/issues/12) — [Architecture L346–L350](ARCHITECTURE.md#L346-L350)
    - [ ] 6.1.1 Decouple transport from metadata persistence — [Architecture L352–L354](ARCHITECTURE.md#L352-L354)
  - [ ] 6.2 Detect missing and moved tracks — [#13](https://github.com/YoungLionOrganization/Music-Player/issues/13) — [Architecture L356–L360](ARCHITECTURE.md#L356-L360)
  - [ ] 6.3 Monitor registered roots incrementally — [#14](https://github.com/YoungLionOrganization/Music-Player/issues/14) — [Architecture L362–L368](ARCHITECTURE.md#L362-L368)
  - [ ] 6.4 Validate cancellation and progress — [#15](https://github.com/YoungLionOrganization/Music-Player/issues/15) — [Architecture L370–L374](ARCHITECTURE.md#L370-L374)
  - [ ] 6.5 Qualify filesystem source reconciliation — [Architecture L376–L378](ARCHITECTURE.md#L376-L378)
  - [ ] 6.6 Qualify MediaStore and SAF import — [Architecture L380–L384](ARCHITECTURE.md#L380-L384)
  - [ ] 6.7 Improve cross-provider deduplication — [Architecture L386–L390](ARCHITECTURE.md#L386-L390)
  - [ ] 6.8 Preserve import isolation — [Architecture L392–L394](ARCHITECTURE.md#L392-L394)
  - [x] 6.9 Document existing import architecture — baseline: docs/library-performance.md; docs/android-device-profiling.md — [Architecture L396–L400](ARCHITECTURE.md#L396-L400)

### 7. Metadata, artwork and scalable storage (P0)

- [ ] 7.0 Metadata, artwork and scalable storage — [Architecture L402–L406](ARCHITECTURE.md#L402-L406)
  - [ ] 7.1 Complete rich background metadata — [#11](https://github.com/YoungLionOrganization/Music-Player/issues/11) — [Architecture L408–L412](ARCHITECTURE.md#L408-L412)
  - [ ] 7.2 Qualify paged library model — [#16](https://github.com/YoungLionOrganization/Music-Player/issues/16) — [Architecture L414–L420](ARCHITECTURE.md#L414-L420)
  - [ ] 7.3 Surface SQLite initialization errors — [#18](https://github.com/YoungLionOrganization/Music-Player/issues/18) — [Architecture L422–L426](ARCHITECTURE.md#L422-L426)
  - [ ] 7.4 Validate artwork cache budget — [Architecture L428–L430](ARCHITECTURE.md#L428-L430)
  - [ ] 7.5 Qualify background metadata index — [Architecture L432–L434](ARCHITECTURE.md#L432-L434)
  - [ ] 7.6 Optimize index/search startup — [Architecture L436–L438](ARCHITECTURE.md#L436-L438)
  - [ ] 7.7 Retain reliable tags across sources — [Architecture L440–L442](ARCHITECTURE.md#L440-L442)
  - [ ] 7.8 Qualify storage durability and ownership — [Architecture L444–L446](ARCHITECTURE.md#L444-L446)
  - [x] 7.9 Document source-level cache limits — baseline: src/ArtworkCache.h — [Architecture L448–L452](ARCHITECTURE.md#L448-L452)

### 8. Playlists and durable user data (P0)

- [ ] 8.0 Playlists and durable user data — [Architecture L454–L458](ARCHITECTURE.md#L454-L458)
  - [ ] 8.1 Qualify transactional playlist migration — [#17](https://github.com/YoungLionOrganization/Music-Player/issues/17) — [Architecture L460–L464](ARCHITECTURE.md#L460-L464)
  - [ ] 8.2 Qualify playlist CRUD and ordering — [Architecture L466–L468](ARCHITECTURE.md#L466-L468)
  - [ ] 8.3 Preserve active queue snapshot — [Architecture L470–L472](ARCHITECTURE.md#L470-L472)
  - [ ] 8.4 Qualify folder playlist creation — [Architecture L474–L476](ARCHITECTURE.md#L474-L476)
  - [ ] 8.5 Validate M3U/M3U8/PLS import and export — [Architecture L478–L480](ARCHITECTURE.md#L478-L480)
  - [ ] 8.6 Qualify Android playlist provider access — [Architecture L482–L484](ARCHITECTURE.md#L482-L484)
  - [ ] 8.7 Recover user state and backups — [Architecture L486–L488](ARCHITECTURE.md#L486-L488)

### 9. Resonance Studio integration (P0)

- [ ] 9.0 Resonance Studio integration — [Architecture L490–L494](ARCHITECTURE.md#L490-L494)
  - [x] 9.1 Document current local integration — baseline: docs/resonance-integration.md — [Architecture L496–L500](ARCHITECTURE.md#L496-L500)
  - [ ] 9.2 Qualify discovery across OS and package layouts — [Architecture L502–L504](ARCHITECTURE.md#L502-L504)
  - [ ] 9.3 Validate completed manifest import — [Architecture L506–L508](ARCHITECTURE.md#L506-L508)
  - [ ] 9.4 Qualify watcher and import coalescing — [Architecture L510–L514](ARCHITECTURE.md#L510-L514)
  - [ ] 9.5 Preserve smart playlist identity and membership — [Architecture L516–L518](ARCHITECTURE.md#L516-L518)
  - [ ] 9.6 Prevent duplicate audio and metadata loss — [Architecture L520–L522](ARCHITECTURE.md#L520-L522)
  - [ ] 9.7 Qualify Flatpak and Snap shared access — [Architecture L524–L526](ARCHITECTURE.md#L524-L526)
  - [ ] 9.8 Design optional mobile export bridge — [Architecture L528–L530](ARCHITECTURE.md#L528-L530)

### 10. Decoded audio analysis pipeline (P0)

- [ ] 10.0 Decoded audio analysis pipeline — [Architecture L532–L536](ARCHITECTURE.md#L532-L536)
  - [ ] 10.1 Move analysis into bounded worker — [#19](https://github.com/YoungLionOrganization/Music-Player/issues/19) — [Architecture L538–L542](ARCHITECTURE.md#L538-L542)
  - [ ] 10.2 Suspend unused analysis — [#20](https://github.com/YoungLionOrganization/Music-Player/issues/20) — [Architecture L544–L548](ARCHITECTURE.md#L544-L548)
  - [ ] 10.3 Reuse per-buffer allocations — [#21](https://github.com/YoungLionOrganization/Music-Player/issues/21) — [Architecture L550–L556](ARCHITECTURE.md#L550-L556)
  - [ ] 10.4 Validate waveform and scope mathematics — [Architecture L558–L560](ARCHITECTURE.md#L558-L560)
  - [ ] 10.5 Validate spectrum and spectrogram — [Architecture L562–L564](ARCHITECTURE.md#L562-L564)
  - [ ] 10.6 Validate stereo and vectorscope — [Architecture L566–L568](ARCHITECTURE.md#L566-L568)
  - [ ] 10.7 Keep analysis capability contract stable — [Architecture L570–L572](ARCHITECTURE.md#L570-L572)
  - [ ] 10.8 Qualify numerical tests with real decode — [Architecture L574–L576](ARCHITECTURE.md#L574-L576)

### 11. Visualizer rendering and adaptive resource policy (P1)

- [ ] 11.0 Visualizer rendering and adaptive resource policy — [Architecture L578–L582](ARCHITECTURE.md#L578-L582)
  - [ ] 11.1 Benchmark visualizer performance — [#23](https://github.com/YoungLionOrganization/Music-Player/issues/23) — [Architecture L584–L588](ARCHITECTURE.md#L584-L588)
  - [ ] 11.2 Evaluate optional GPU renderer — [#22](https://github.com/YoungLionOrganization/Music-Player/issues/22) — [Architecture L590–L594](ARCHITECTURE.md#L590-L594)
  - [ ] 11.3 Qualify six built-in visualizers — [Architecture L596–L598](ARCHITECTURE.md#L596-L598)
  - [ ] 11.4 Qualify visual smoothing and transitions — [Architecture L600–L602](ARCHITECTURE.md#L600-L602)
  - [ ] 11.5 Optimize Nebula geometry and particles — [Architecture L604–L606](ARCHITECTURE.md#L604-L606)
  - [ ] 11.6 Verify mobile frame and energy budget — [Architecture L608–L610](ARCHITECTURE.md#L608-L610)
  - [ ] 11.7 Implement adaptive resource lifetime — [Architecture L612–L614](ARCHITECTURE.md#L612-L614)
  - [ ] 11.8 Qualify low-power mode — [Architecture L616–L618](ARCHITECTURE.md#L616-L618)

### 12. Native media controls and desktop integration (P1)

- [ ] 12.0 Native media controls and desktop integration — [Architecture L620–L624](ARCHITECTURE.md#L620-L624)
  - [ ] 12.1 Use stable unique MPRIS track IDs — [#47](https://github.com/YoungLionOrganization/Music-Player/issues/47) — [Architecture L626–L630](ARCHITECTURE.md#L626-L630)
  - [ ] 12.2 Emit MPRIS Seeked correctly — [#48](https://github.com/YoungLionOrganization/Music-Player/issues/48) — [Architecture L632–L636](ARCHITECTURE.md#L632-L636)
  - [ ] 12.3 Integrate Windows SMTC — [#49](https://github.com/YoungLionOrganization/Music-Player/issues/49) — [Architecture L638–L642](ARCHITECTURE.md#L638-L642)
  - [ ] 12.4 Register Linux audio file associations — [#50](https://github.com/YoungLionOrganization/Music-Player/issues/50) — [Architecture L644–L648](ARCHITECTURE.md#L644-L648)
  - [ ] 12.5 Qualify Plasma controls — [Architecture L650–L652](ARCHITECTURE.md#L650-L652)
  - [ ] 12.6 Evaluate macOS system media controls — [Architecture L654–L656](ARCHITECTURE.md#L654-L656)
  - [ ] 12.7 Qualify media action consistency — [Architecture L658–L660](ARCHITECTURE.md#L658-L660)

### 13. Android TV, mobile and device qualification (P1)

- [ ] 13.0 Android TV, mobile and device qualification — [Architecture L662–L666](ARCHITECTURE.md#L662-L666)
  - [ ] 13.1 Complete TV D-pad focus path — [#51](https://github.com/YoungLionOrganization/Music-Player/issues/51) — [Architecture L668–L672](ARCHITECTURE.md#L668-L672)
  - [ ] 13.2 Qualify touch and rotation — [Architecture L674–L676](ARCHITECTURE.md#L674-L676)
  - [ ] 13.3 Measure physical Android library scale — [Architecture L678–L680](ARCHITECTURE.md#L678-L680)
  - [ ] 13.4 Qualify Android background battery behavior — [Architecture L682–L684](ARCHITECTURE.md#L682-L684)
  - [ ] 13.5 Validate supported Android ABI/API matrix — [Architecture L686–L688](ARCHITECTURE.md#L686-L688)
  - [ ] 13.6 Preserve Android profile evidence — [Architecture L690–L692](ARCHITECTURE.md#L690-L692)
  - [ ] 13.7 Define store-safe plugin policy — [Architecture L694–L696](ARCHITECTURE.md#L694-L696)

### 14. QML UI, theming and accessibility (P1)

- [ ] 14.0 QML UI, theming and accessibility — [Architecture L698–L702](ARCHITECTURE.md#L698-L702)
  - [ ] 14.1 Complete runtime localization pipeline — [#52](https://github.com/YoungLionOrganization/Music-Player/issues/52) — [Architecture L704–L708](ARCHITECTURE.md#L704-L708)
  - [ ] 14.2 Automate accessibility and keyboard coverage — [#53](https://github.com/YoungLionOrganization/Music-Player/issues/53) — [Architecture L710–L714](ARCHITECTURE.md#L710-L714)
  - [ ] 14.3 Repair track overflow menus — [Architecture L716–L718](ARCHITECTURE.md#L716-L718)
  - [ ] 14.4 Qualify visualizer-first responsive layout — [Architecture L720–L722](ARCHITECTURE.md#L720-L722)
  - [ ] 14.5 Qualify complete theme palette — [Architecture L724–L726](ARCHITECTURE.md#L724-L726)
  - [ ] 14.6 Improve settings organization — [Architecture L728–L730](ARCHITECTURE.md#L728-L730)
  - [ ] 14.7 Qualify failure and empty/loading states — [Architecture L732–L734](ARCHITECTURE.md#L732-L734)
  - [ ] 14.8 Preserve UI contract for extensions — [Architecture L736–L738](ARCHITECTURE.md#L736-L738)

### 15. Plugin SDK contracts and compatibility (P0)

- [ ] 15.0 Plugin SDK contracts and compatibility — [Architecture L740–L744](ARCHITECTURE.md#L740-L744)
  - [ ] 15.1 Define versioned SDK metadata — [#24](https://github.com/YoungLionOrganization/Music-Player/issues/24) — [Architecture L746–L750](ARCHITECTURE.md#L746-L750)
  - [ ] 15.2 Validate native ABI compatibility — [#25](https://github.com/YoungLionOrganization/Music-Player/issues/25) — [Architecture L752–L756](ARCHITECTURE.md#L752-L756)
  - [ ] 15.3 Document contribution types — [Architecture L758–L760](ARCHITECTURE.md#L758-L760)
  - [ ] 15.4 Qualify bundled and local QML examples — [Architecture L762–L764](ARCHITECTURE.md#L762-L764)
  - [ ] 15.5 Define capability and dependency contract — [Architecture L766–L768](ARCHITECTURE.md#L766-L768)
  - [ ] 15.6 Maintain API compatibility tests — [Architecture L770–L772](ARCHITECTURE.md#L770-L772)
  - [ ] 15.7 Publish SDK documentation independently — [Architecture L774–L776](ARCHITECTURE.md#L774-L776)

### 16. Signed catalog client and package security (P0)

- [ ] 16.0 Signed catalog client and package security — [Architecture L778–L782](ARCHITECTURE.md#L778-L782)
  - [ ] 16.1 Prevent replay of stale signed index — [#33](https://github.com/YoungLionOrganization/Music-Player/issues/33) — [Architecture L784–L788](ARCHITECTURE.md#L784-L788)
  - [ ] 16.2 Prevent unintended version downgrade — [#34](https://github.com/YoungLionOrganization/Music-Player/issues/34) — [Architecture L790–L794](ARCHITECTURE.md#L790-L794)
  - [ ] 16.3 Authenticate signing key rotation — [#35](https://github.com/YoungLionOrganization/Music-Player/issues/35) — [Architecture L796–L800](ARCHITECTURE.md#L796-L800)
  - [ ] 16.4 Detect withdrawn installed plugins — [#36](https://github.com/YoungLionOrganization/Music-Player/issues/36) — [Architecture L802–L806](ARCHITECTURE.md#L802-L806)
  - [ ] 16.5 Discover updates with controlled installation — [#41](https://github.com/YoungLionOrganization/Music-Player/issues/41) — [Architecture L808–L812](ARCHITECTURE.md#L808-L812)
  - [ ] 16.6 Improve catalog detail pages — [#54](https://github.com/YoungLionOrganization/Music-Player/issues/54) — [Architecture L814–L818](ARCHITECTURE.md#L814-L818)
  - [ ] 16.7 Validate download and archive bounds — [Architecture L820–L822](ARCHITECTURE.md#L820-L822)
  - [ ] 16.8 Qualify catalog client failure recovery — [Architecture L824–L826](ARCHITECTURE.md#L824-L826)

### 17. Catalog server, moderation and operations (P0)

- [ ] 17.0 Catalog server, moderation and operations — [Architecture L828–L832](ARCHITECTURE.md#L828-L832)
  - [ ] 17.1 Align server platform selectors — [#37](https://github.com/YoungLionOrganization/Music-Player/issues/37) — [Architecture L834–L838](ARCHITECTURE.md#L834-L838)
  - [ ] 17.2 Enforce upload quotas and rate limits — [#38](https://github.com/YoungLionOrganization/Music-Player/issues/38) — [Architecture L840–L844](ARCHITECTURE.md#L840-L844)
  - [ ] 17.3 Unify manifest validation — [#39](https://github.com/YoungLionOrganization/Music-Player/issues/39) — [Architecture L846–L850](ARCHITECTURE.md#L846-L850)
  - [ ] 17.4 Scale signed index generation — [#40](https://github.com/YoungLionOrganization/Music-Player/issues/40) — [Architecture L852–L856](ARCHITECTURE.md#L852-L856)
  - [ ] 17.5 Test backup and disaster recovery — [#42](https://github.com/YoungLionOrganization/Music-Player/issues/42) — [Architecture L858–L862](ARCHITECTURE.md#L858-L862)
  - [ ] 17.6 Add Django/PostgreSQL CI — [#57](https://github.com/YoungLionOrganization/Music-Player/issues/57) — [Architecture L864–L868](ARCHITECTURE.md#L864-L868)
  - [ ] 17.7 Qualify developer/moderator workflow — [Architecture L870–L872](ARCHITECTURE.md#L870-L872)
  - [ ] 17.8 Document optional deployment boundary — [Architecture L874–L876](ARCHITECTURE.md#L874-L876)

### 18. Privacy, integrity and failure recovery (P0)

- [ ] 18.0 Privacy, integrity and failure recovery — [Architecture L878–L882](ARCHITECTURE.md#L878-L882)
  - [ ] 18.1 Protect stream URL credentials — [#9](https://github.com/YoungLionOrganization/Music-Player/issues/9) — [Architecture L884–L888](ARCHITECTURE.md#L884-L888)
  - [ ] 18.2 Validate media and file boundaries — [Architecture L890–L892](ARCHITECTURE.md#L890-L892)
  - [ ] 18.3 Protect local databases and preferences — [Architecture L894–L896](ARCHITECTURE.md#L894-L896)
  - [ ] 18.4 Review executable plugin boundary — [Architecture L898–L900](ARCHITECTURE.md#L898-L900)
  - [ ] 18.5 Fault-inject storage and media failures — [Architecture L902–L904](ARCHITECTURE.md#L902-L904)
  - [ ] 18.6 Keep diagnostic data minimal — [Architecture L906–L908](ARCHITECTURE.md#L906-L908)
  - [ ] 18.7 Preserve license and third-party obligations — [Architecture L910–L912](ARCHITECTURE.md#L910-L912)

### 19. Performance, scalability and architectural boundaries (P0)

- [ ] 19.0 Performance, scalability and architectural boundaries — [Architecture L914–L918](ARCHITECTURE.md#L914-L918)
  - [ ] 19.1 Define repeatable end-to-end workload — [Architecture L920–L922](ARCHITECTURE.md#L920-L922)
  - [ ] 19.2 Measure UI and audio responsiveness — [Architecture L924–L926](ARCHITECTURE.md#L924-L926)
  - [ ] 19.3 Bound work queues and thread ownership — [Architecture L928–L930](ARCHITECTURE.md#L928-L930)
  - [ ] 19.4 Evaluate incremental service extraction — [Architecture L932–L934](ARCHITECTURE.md#L932-L934)
  - [ ] 19.5 Optimize cold and warm startup — [Architecture L936–L938](ARCHITECTURE.md#L936-L938)
  - [ ] 19.6 Define cache and unloading policy — [Architecture L940–L942](ARCHITECTURE.md#L940-L942)
  - [ ] 19.7 Verify compatibility snapshots — [Architecture L944–L946](ARCHITECTURE.md#L944-L946)
  - [ ] 19.8 Record benchmark evidence — [Architecture L948–L950](ARCHITECTURE.md#L948-L950)

### 20. Cross-platform CI and installation qualification (P0)

- [ ] 20.0 Cross-platform CI and installation qualification — [Architecture L952–L956](ARCHITECTURE.md#L952-L956)
  - [x] 20.1 Document actual build baseline — baseline: CMakeLists.txt — [Architecture L958–L962](ARCHITECTURE.md#L958-L962)
  - [x] 20.2 Resolve current Windows x64 CTest failure — [MP-04 evidence](#mp-04-windows-queue-test) — [Architecture L964–L966](ARCHITECTURE.md#L964-L966)
  - [x] 20.3 Record historical green CI — baseline: https://github.com/YoungLionOrganization/Music-Player/actions/runs/48849339822 — [Architecture L968–L972](ARCHITECTURE.md#L968-L972)
  - [ ] 20.4 Qualify unsigned Android PR validation — [#56](https://github.com/YoungLionOrganization/Music-Player/issues/56) — [Architecture L974–L978](ARCHITECTURE.md#L974-L978)
  - [ ] 20.5 Smoke-test actual installed packages — [#58](https://github.com/YoungLionOrganization/Music-Player/issues/58) — [Architecture L980–L984](ARCHITECTURE.md#L980-L984)
  - [ ] 20.6 Qualify desktop platform matrix — [Architecture L986–L988](ARCHITECTURE.md#L986-L988)
  - [ ] 20.7 Qualify Arch/CachyOS workflow — [Architecture L990–L992](ARCHITECTURE.md#L990-L992)
  - [ ] 20.8 Maintain targeted test coverage — [Architecture L994–L996](ARCHITECTURE.md#L994-L996)
  - [ ] 20.9 Qualify Android signing-independent tests — [Architecture L998–L1000](ARCHITECTURE.md#L998-L1000)

### 21. Release, packaging and shared distribution (P0)

- [ ] 21.0 Release, packaging and shared distribution — [Architecture L1002–L1006](ARCHITECTURE.md#L1002-L1006)
  - [x] 21.1 Document verified published version — baseline: https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.3.0; releases/release.json — [Architecture L1008–L1012](ARCHITECTURE.md#L1008-L1012)
  - [ ] 21.2 Synchronize installation docs with releases — [#62](https://github.com/YoungLionOrganization/Music-Player/issues/62) — [Architecture L1014–L1018](ARCHITECTURE.md#L1014-L1018)
  - [ ] 21.3 Complete authenticated OBS publication — [#61](https://github.com/YoungLionOrganization/Music-Player/issues/61) — [Architecture L1020–L1024](ARCHITECTURE.md#L1020-L1024)
  - [ ] 21.4 Qualify macOS signing/notarization — [#60](https://github.com/YoungLionOrganization/Music-Player/issues/60) — [Architecture L1026–L1030](ARCHITECTURE.md#L1026-L1030)
  - [ ] 21.5 Generate actual release SBOM — [#59](https://github.com/YoungLionOrganization/Music-Player/issues/59) — [Architecture L1032–L1036](ARCHITECTURE.md#L1032-L1036)
  - [ ] 21.6 Merge multi-app package indexes atomically — [#55](https://github.com/YoungLionOrganization/Music-Player/issues/55) — [Architecture L1038–L1042](ARCHITECTURE.md#L1038-L1042)
  - [ ] 21.7 Validate exact-candidate publication — [Architecture L1044–L1046](ARCHITECTURE.md#L1044-L1046)
  - [ ] 21.8 Qualify Linux channels separately — [Architecture L1048–L1050](ARCHITECTURE.md#L1048-L1050)
  - [ ] 21.9 Qualify Windows/macOS/Android distribution — [Architecture L1052–L1054](ARCHITECTURE.md#L1052-L1054)
  - [ ] 21.10 Optimize package storage and egress — [Architecture L1056–L1058](ARCHITECTURE.md#L1056-L1058)
  - [ ] 21.11 Verify distribution failure recovery — [Architecture L1060–L1062](ARCHITECTURE.md#L1060-L1062)

### 22. Long-term product direction and governance (P2)

- [ ] 22.0 Long-term product direction and governance — [Architecture L1064–L1068](ARCHITECTURE.md#L1064-L1068)
  - [ ] 22.1 Maintain stable references and agent workflow — [Architecture L1070–L1072](ARCHITECTURE.md#L1070-L1072)
  - [ ] 22.2 Map all open issue findings — [Architecture L1074–L1076](ARCHITECTURE.md#L1074-L1076)
  - [ ] 22.3 Preserve existing product constraints — [Architecture L1078–L1080](ARCHITECTURE.md#L1078-L1080)
  - [ ] 22.4 Define proposed stabilization scope — [Architecture L1082–L1084](ARCHITECTURE.md#L1082-L1084)
  - [ ] 22.5 Evaluate optional advanced audio features — [Architecture L1086–L1088](ARCHITECTURE.md#L1086-L1088)
  - [ ] 22.6 Evaluate further local ecosystem integration — [Architecture L1090–L1092](ARCHITECTURE.md#L1090-L1092)
  - [ ] 22.7 Define stable release acceptance — [Architecture L1094–L1096](ARCHITECTURE.md#L1094-L1096)
  - [ ] 22.8 Keep resource strategies visible — [Architecture L1098–L1100](ARCHITECTURE.md#L1098-L1100)

### 23. YoungLion Local Link discovery, sharing and sync (P1)

MP-03 is under development. See [local evidence](#mp-03-development-evidence) and the [two-device checklist](MANUAL_TESTS.md). The following contracts include broader qualification than the Linux process tests.

- [ ] 23.0 YoungLion Local Link discovery, sharing and sync — [Architecture L1102–L1108](ARCHITECTURE.md#L1102-L1108)
  - [ ] 23.1 Define Local Link scope, identities and capabilities — [Architecture L1110–L1114](ARCHITECTURE.md#L1110-L1114)
  - [ ] 23.2 Implement opt-in LAN discovery and availability — [Architecture L1116–L1118](ARCHITECTURE.md#L1116-L1118)
  - [ ] 23.3 Pair peers and enforce scoped access — [Architecture L1120–L1122](ARCHITECTURE.md#L1120-L1122)
  - [ ] 23.4 Version the interoperable Local Link protocol — [Architecture L1124–L1126](ARCHITECTURE.md#L1124-L1126)
  - [ ] 23.5 Model portable playlists, track lists and media manifests — [Architecture L1128–L1130](ARCHITECTURE.md#L1128-L1130)
  - [ ] 23.6 Send and receive one-time collection copies — [Architecture L1132–L1134](ARCHITECTURE.md#L1132-L1134)
  - [ ] 23.7 Link playlists with event-driven owner-to-peer updates — [Architecture L1136–L1138](ARCHITECTURE.md#L1136-L1138)
  - [ ] 23.8 Reconcile offline and conflicting revisions safely — [Architecture L1140–L1142](ARCHITECTURE.md#L1140-L1142)
  - [ ] 23.9 Transfer and cache authorized missing audio — [Architecture L1144–L1146](ARCHITECTURE.md#L1144-L1146)
  - [ ] 23.10 Integrate Studio publishing and existing smart playlist — [Architecture L1148–L1150](ARCHITECTURE.md#L1148-L1150)
  - [ ] 23.11 Apply remote changes through library and linked queue transaction — [Architecture L1152–L1154](ARCHITECTURE.md#L1152-L1154)
  - [ ] 23.12 Expose Local Link controls and transfer diagnostics — [Architecture L1156–L1158](ARCHITECTURE.md#L1156-L1158)
  - [ ] 23.13 Bound performance, background lifecycle and platform permissions — [Architecture L1160–L1162](ARCHITECTURE.md#L1160-L1162)
  - [ ] 23.14 Qualify end-to-end synchronization, trust and recovery — [Architecture L1164–L1166](ARCHITECTURE.md#L1164-L1166)

### 24. Rich track metadata artwork and lyrics (P1)

- [ ] 24.0 Rich track metadata artwork and lyrics — [Architecture L1168–L1172](ARCHITECTURE.md#L1168-L1172)
  - [ ] 24.1 Define canonical track metadata and field visibility — [Architecture L1174–L1176](ARCHITECTURE.md#L1174-L1176)
  - [ ] 24.2 Extract embedded metadata from ordinary and AI-generated audio — [Architecture L1178–L1180](ARCHITECTURE.md#L1178-L1180)
  - [ ] 24.3 Resolve local sidecars and explicit metadata imports safely — [Architecture L1182–L1184](ARCHITECTURE.md#L1182-L1184)
  - [ ] 24.4 Persist metadata enrichment and provenance without altering source media — [Architecture L1186–L1188](ARCHITECTURE.md#L1186-L1188)
  - [ ] 24.5 Handle embedded, imported and shared artwork as bounded assets — [Architecture L1190–L1192](ARCHITECTURE.md#L1190-L1192)
  - [ ] 24.6 Display plain and synchronized song lyrics — [Architecture L1194–L1198](ARCHITECTURE.md#L1194-L1198)
  - [ ] 24.7 Receive Studio published metadata through the local integration — [Architecture L1200–L1204](ARCHITECTURE.md#L1200-L1204)
  - [ ] 24.8 Present track details with progressive disclosure — [Architecture L1206–L1208](ARCHITECTURE.md#L1206-L1208)
  - [ ] 24.9 Support explicit metadata editing and portable export — [Architecture L1210–L1212](ARCHITECTURE.md#L1210-L1212)
  - [ ] 24.10 Synchronize rich metadata, artwork and lyrics through Local Link — [Architecture L1214–L1216](ARCHITECTURE.md#L1214-L1216)
  - [ ] 24.11 Bound indexing, metadata search and UI memory — [Architecture L1218–L1220](ARCHITECTURE.md#L1218-L1220)
  - [ ] 24.12 Qualify metadata round trips and cross-device compatibility — [Architecture L1222–L1224](ARCHITECTURE.md#L1222-L1224)
  - [ ] 24.13 Enforce demand-only metadata lifetime and immediate unloading — [Architecture L1226–L1232](ARCHITECTURE.md#L1226-L1232)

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
