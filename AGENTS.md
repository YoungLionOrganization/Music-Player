# Music-Player · agent instructions

## Standing owner authorization

For every current and future development goal in this repository, regardless of name, ID, version, milestone or filename, the owner authorizes autonomous execution through completion. Within the assigned scope, create and update goal files, implementation, tests, architecture, roadmap, progress and completion records. Resolve implementation and CI failures, make incremental Conventional Commits and push completed changes directly to `main` where branch protections permit. Do not ask again for these actions.

Follow [the completion procedure](RULES.md#close-exactly-once) automatically. Verify the delivered work, tests and remote CI. Preserve evidence outside the active goal file. Check remote `main` again before clearing only the completed assignment to its prescribed idle state. Commit and push the reset, verify it remotely and wait for applicable CI to pass. Mark the native Codex goal complete, report the result and stop. Preserve unrelated work, history, manual test records and any newer assignment. Never overwrite a replacement goal.

This authority excludes force pushes, destructive history rewrites, deletion of repositories or unrelated user data, release publication, production deployment changes, secret or signing credential changes, bypassing branch protections or platform restrictions, weakening tests and falsifying evidence. Report the exact cause of any technical blocker and continue independent work in scope.

## Current assignment and handoff

Read [RULES.md](RULES.md) and [GOAL.md](GOAL.md) before selecting work. For a file-driven `/goal`, use the named outcomes to limit roadmap selection. Follow explicit owner requests independently. An idle goal authorizes no backlog work.

Follow AGENT.md. Trace user intent across queue, deck, audio focus and output. Preserve the smallest playable regression fixture.

On every resume compare remote main, your working revision and existing evidence. Record the next unmet check before yielding. Preserve the goal on failure or interruption. Verify the reset on main before marking the Codex goal complete. Stop there, even if more roadmap items remain.

For MP-02, keep [physical acceptance](MANUAL_TESTS.md) separate from development. Preserve MP-01 evidence and continue software work while device results are pending. Only hardware-dependent observations may be deferred. Require implementation, regression tests, measurements, current architecture and roadmap, verified remote delivery and green applicable CI before reset. Preserve the manual record across reset and leave device-dependent issues open until verified.

## Repository contract

Follow all of AGENT.md. C++ owns playback, persistence and plugin registration. Use Material and YoungLion tokens. Keep a bundled recovery shell. Validate local entry paths before executing trusted external QML or native code. Build out of tree, use SemVer and qualify targets separately.

Read the applicable local sources before editing — [AGENT.md](AGENT.md), [docs/plugin-sdk.md](docs/plugin-sdk.md), [ROADMAP.md](ROADMAP.md), [LICENSE](LICENSE), [README.md](README.md).

Read the [architecture](ARCHITECTURE.md) preamble once. Pick the smallest relevant open ID in the [roadmap](ROADMAP.md), then read its linked section, ancestors and prerequisites. Keep IDs stable. Add children for partial work. Refresh line references after edits. Check a leaf only with its source, test or fixture, revision and observed result; named documentary/historical facts are not fresh runtime evidence. Reopen contradicted claims. Check a parent only after every child passes.

## Roadmap-driven development and context budget

1. Confirm repository, branch, exact SHA, AGENT.md, AGENTS.md, open issues/PRs and release authorization. Read shared preamble and roadmap rules once per task; retrieve only selected leaf ranges, ancestors, dependencies and relevant source/tests from same SHA. Avoid reading full architecture for narrow work.
2. Select smallest applicable open brief(s), prioritizing playback continuity/routing, current CI failures, storage integrity, Android and executable extension safety. Reproduce issue against current implementation, especially older library/Android/output reports; do not redo existing code blindly. Add children and map new issues without renumbering. Never close solely on documentation.
3. Identify resource/thread ownership and trust boundary, user behavior and measurable acceptance. Write targeted regression where feasible, preserve working paths, use smallest maintainable increment, review diff and run relevant tests. Root CMake runtime is authoritative; QDS generated project is separate.
4. Record exact revision, source/test path, environment, command, expected/actual result and coverage gap. Real audio, synthetic PCM/empty media fixtures, desktop build, Android emulator/physical device/TV, installed artifact, catalog signature and release qualification are separate evidence. Do not label gain math as audible artifact fix or build as real device pass.
5. Keep ARCHITECTURE.md/ROADMAP.md and specialized library, Android, integration, SDK, catalog and release docs consistent. Run `python3 tools/sync_roadmap_refs.py`, `python3 tools/sync_roadmap_refs.py --check`, and `python3 tests/test_roadmap_refs.py`. Commit coupled requirements/references together. Reopen failed leaves, parent complete only with every child checked.
6. Report requirement IDs, commits, actual tests, unresolved issues and platform gaps. Use the standing authorization above for delivery to `main`. Release publication requires separate authorization.

## Music Player engineering constraints

- Follow the product invariants in AGENT.md. One host-owned C++ player and registry, two owned decks, one coherent queue/route/volume policy. Preserve state across shell failure, media session requests and device changes; reject stale callbacks by generation. Keep transitions separate from actual gapless playback and verify audible defects on real decoded/output fixtures.
- Separate persistent library, saved playlists, smart Studio membership and active queue snapshots. Stable per-entry identity for duplicates, source provenance and conservative missing-file reconciliation. Bound worker tasks, cancellation and progress; SQLite connections owned by their thread, transactional migrations and atomic persistence. Keep explicit compatibility snapshots without materializing all rows in built-in QML.
- Use Offloading (move heavy I/O/analysis off GUI), Unloading (release inactive effects/resources), Lazy Loading (load visible metadata/art/pages/effects on demand), Unloading + Lazy and measured Automatic Selection where relevant. No model-specific inference policy or unnecessary GPU dependency. Bound caches and scratch memory; preserve playback quality and user data. Measure CPU/PSS/RSS, scan and frame times, actual glitches, storage I/O and device conditions separately. Use real 400/5k/10k-track Android workloads, fixed android-perf root and repeatable comparisons; synthetic 100k-row models are not real audio benchmarks.
- Android: use explicit platform permissions and official provider identity, recover revoked grants without data loss, preserve user intent on focus/route changes and foreground service failure. Test phone/tablet/TV separately, actual launcher/adaptive icon and D-pad navigation; no claim of independent background decoding or seamless process-death playback.
- Keep visualizer analysis tied to actual consumers and decoded PCM, no fabricated metrics. Preserve API, low-power/static fallback and independent appearance controls. Theme tokens, Light/Dark and proposed System support, runtime i18n, compact/wide/touch/keyboard/reduced motion require functional tests; fix menu clipping at source.
- External QML and native extensions run with account privileges; validate paths, archive bounds, SDK/ABI and compatibility, signed index freshness/digest, consent, staged activation and rollback. No false sandbox claim or silent updates/downgrades. Catalog server is optional; enforce permissions, quotas, key custody and privacy server-side. Never log stream tokens or upload private listening history.
- Resonance Studio local history is a read-only integration. Watch atomic file events, coalesce imports, preserve user metadata and additive library, keep smart playlist distinct. No automatic queue append, audio copies, mandatory server/model/process or mobile private storage bypass.
- Preserve license and third-party obligations. Arch/CachyOS primary hands-on target; qualify Windows/macOS and Android separately. Verify actual package assets, signing, exact-SHA CI and channel availability independently. No new release, version/tag, request, credentials, publisher changes or external upload from this documentation task.

## Owner workflow · Atomic & Incremental Commits

These defaults apply to every personal and organization project unless the owner explicitly changes them. Keep repository-specific constraints in force. Inspect the tree, working changes, history, relevant policies and nearest instructions before editing. Preserve unrelated work. Break the task into observable increments with a check for each.

- Review the diff, run relevant checks and commit each meaningful increment promptly during development. Never save the entire task for a final batch. Prefer a single file when independent. Keep coupled changes together so each commit remains coherent, reviewable, traceable, reversible, testable and buildable. Never split just to increase the count.
- Separate features (`feat`), fixes (`fix`), architecture and restructuring (`refactor`), formatting and visual changes (`style`), optimization (`perf`), tests (`test`), documentation (`docs`), build and packaging (`build`), automation (`ci`), maintenance (`chore`) and reversions (`revert`) when independent. Isolate dependencies, cleanup, security, platform compatibility and newly discovered defects by purpose. Update tests and documentation alongside behavior.
- Use short, specific English Conventional Commits. Add a scope, explanation of why or breaking change notice where useful. Check staged files for unrelated edits, secrets, temporary files and unnecessary build output.
- Use a development branch when needed for review or branch protection. Before a PR review changes, build status and relevant test results. Preserve the incremental history in review. Avoid unnecessary squash. Keep delivery updates fast-forward only.

## Working with the engineering plugins

Apply each practice within its scope. Follow the project's own release, compatibility and review rules even when a tool is unavailable.

- **GitHub** · Confirm owner, repository, branch and revision. Read applicable issues, reviews and checks. Link changes to requirement IDs and evidence. Separate local results from remote CI. Never infer permission to publish, merge or change protection from write access.
- **Superpowers** · Select relevant skills first. Clarify material design choices and acceptance criteria before substantial implementation. Plan small verifiable steps. Reproduce bugs and trace the cause before fixing. For behavior changes, run a failing test, make it pass, then refactor. Check review feedback against the source. Run fresh verification and read its output before claiming completion.
- **Ponytail** · Question speculative scope. Reuse local code, then standard library and native capabilities before adding dependencies or custom machinery. Choose the smallest maintainable change that meets the contract. Preserve error handling, security, accessibility and tests. Measure before optimizing.
- **No AI Slop** · Keep the author's voice, vocabulary, uncertainty and meaning. Make minimal edits. Replace generic claims, filler and canned contrasts with concrete behavior, paths and results. Never invent citations, numbers or endorsements. For detection alone, quote the pattern and suggest a fix without rewriting or guessing authorship.
- **Elephant-Goldfish Model** · As builder, capture goals, assumptions, decisions and evidence. As reviewer, check the artifact against requirements with fresh context, looking for counterexamples, omissions and drift. Resolve findings with evidence and repeat affected checks. Distinguish self-review from independent review. When a phased protocol is invoked, respect its explicit checkpoints and approval boundaries.

## Security and evidence

Use the YoungLion security review approach within authorized scope. Trace data across trust boundaries, check permissions, dependency provenance, logs and CI exposure. Use synthetic fixtures, redact sensitive data and report private findings privately. Separate verified impact from hypotheses. Record the affected path, conditions, minimal fix, regression check and remaining risk. Keep credentials and personal data out of examples.

## Interface work · YoungLion UI and frontend

- Preserve the product's own identity, supplied references, native stack and extension points. Never impose a shared palette or framework. Use clear hierarchy, readable type, restrained motion and real actions. On brand sites keep the hero concise and brand-led, products below it and the footer curated and responsive.
- For new UI foundations offer reachable Light, Dark and System modes, persist the selection and follow OS changes in System. Use semantic tokens. Localize from the first language with stable keys, interpolation, fallback, locale formatting and glyph checks. Show a language selector only when there is a choice. Preserve existing catalogs and platform conventions.
- Separate editable prose (Markdown), diagrams (MMD), structured content and translations (JSON where appropriate) from behavior. Preserve live API or CMS ownership. Validate content and render it safely. Keep authorization outside the client.
- Verify the primary journey, loading, empty, error, disabled and success states, late responses, navigation, focus and retained input. Exercise narrow and wide layouts, large text, contrast, keyboard, touch and reduced motion as applicable. Fix overflow at its source. Defer expensive decoration. Keep narrow repairs scoped and report unverified devices or remaining gaps. Deliver working behavior and usage notes.
