# Working rules

Use [AGENTS.md](AGENTS.md) for engineering constraints and [GOAL.md](GOAL.md) for the current assignment. Use the designated assignment file when the owner specifies another one. An unrelated request does not start, replace or close the assignment.

## Standing owner authorization

The owner pre-authorizes autonomous execution of all current and future development goals in this repository, independent of goal name, ID, version, milestone or filename. Within scope, create and update development goals, architecture, roadmap, implementation, tests, progress and completion records. Fix implementation and CI failures, make incremental Conventional Commits and push completed changes directly to `main` subject to branch protections.

The owner also authorizes clearing a completed goal to its prescribed idle state, committing and pushing that reset and marking the native Codex goal complete. This intentional reset is routine completion work. Proceed without further confirmation for all actions covered here, including documentation synchronization. Preserve unrelated work, historical evidence, manual testing records and newly assigned objectives.

This authorization excludes force pushes, destructive history rewriting, deletion of repositories or unrelated user data, publishing releases, changing production deployments, modifying secrets or signing credentials, bypassing branch protections or platform restrictions, weakening tests and falsifying evidence.

## Start and resume

1. Confirm repository, working tree, branch, remote main revision and applicable instructions. Read the current goal on main, even when implementation runs on another branch. Pin its identifier, file and acceptance criteria in the thread. Check for uncommitted work and newer owner edits before writing.
2. Work only on the selected ID. A queued assignment waits for its stated prerequisite and a separate invocation. A supporting assignment belongs to its named coordinator. Never infer a new assignment from the backlog, the calendar or unused budget.
3. On resume, reconcile the last checkpoint with actual commits, open reviews, CI and tests. Reuse verified work. If the owner changed the objective, preserve their edits and report the mismatch instead of finishing the old ID over the new one.
4. Follow the listed order where dependencies require it. Start with the smallest reproducible failure. Check existing fixes before adding code. If a reported failure is already fixed, prove it on the intended revision with a regression check. Keep the original acceptance criteria intact.

For MP-02, keep [physical acceptance](MANUAL_TESTS.md) separate from development. Preserve MP-01 evidence and continue software work while device results are pending. Only hardware-dependent observations may be deferred. Require implementation, regression tests, measurements, current architecture and roadmap, verified remote delivery and green applicable CI before reset. Preserve the manual record across reset and leave device-dependent issues open until verified.

## Repository boundaries

Check transport from both UI and media controls. Record the source provider, state timeline and entry identity. Test automatic and manual paths separately. Demonstrate progress and audible output without a corrective seek.

## Work and evidence

- Keep one writer per assignment. Preserve unrelated edits and respect the project's branch and review policy. A goal grants no implicit merge, publication, version change, tag, signing, deployment or destructive permission.
- Pair each completed item with the tested revision, command or procedure, fixture/environment, observed result and a durable reference in tests, CI, an existing evidence record or a commit body. Separate real devices from simulation and required results from optional observations.
- Keep a short checkpoint in the thread at each meaningful handoff. Include goal ID, completed items, commits, remaining checks, blockers and next action. Use existing project records for durable evidence. Avoid progress-only commit loops.
- Report the exact cause of any technical blocker and continue independent work in scope. If none remains, report `BLOCKED` with the missing input and how to resume. Keep the goal intact and incomplete. A quota limit, missing device, failed check, pending integration or date is never success. Do not poll endlessly or relax the tests.

## Close exactly once

1. Verify every required item against the delivered revisions. Review the final diff, rerun affected checks after integration and verify that applicable remote CI passed on the exact delivery revision. A plan, draft PR or local-only change does not satisfy delivery. Preserve implementation and test evidence outside the active goal file before clearing it.
2. Re-read remote main and compare the goal with the assignment you accepted. If the file, objective, criteria or ownership changed, preserve the new assignment and reconcile before proceeding. Never overwrite a newer assignment. Use a normal fast-forward or approved review path. Never force an update.
3. Automatically replace only the completed assignment in its designated file with the prescribed idle state. Keep the file and all independent records intact. For the root `GOAL.md`, use exactly the following Markdown with a final newline.

```markdown
# Current goal

No current priority goal.
```

4. Commit the reset as `docs(goal): complete <ID> and clear current priority`. Use the assigned name if there is no ID. Include delivery revisions and verification references in the commit body. Push the reset to `main`, verify the exact remote commit and idle contents, then wait for all applicable reset CI to pass. If delivery or verification is pending, report that status and retain the original criteria from Git history for retry.
5. For the coordinating thread, mark the active Codex goal complete using the native goal control, report `COMPLETED <ID>` with evidence and reset SHA, then stop. Do not start another goal. If the control is unavailable, report `RESET VERIFIED / CODEX COMPLETION UNCONFIRMED`. A Markdown edit cannot change thread state by itself.
6. If already idle, do not create an empty commit or select another task. For an interrupted close, verify the matching reset commit and original evidence before finishing the thread. For a fresh invocation against an idle file, report `NO CURRENT PRIORITY GOAL` and finish the no-op request.
