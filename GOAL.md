# Current goal

## MP-36 Follow a failed manual skip through queue edits

Under roadmap 4.5.2 and 4.5.2.2, add 4.5.2.2.6 for a queue edit during the notification that closes a failed local preparation. Apply the occurrence identity rules of 5.3 and the command precedence of 4.5.2.1. Limit changes to the host player, regression tests and associated documentation.

- Reproduce the failure on 4edc27e. In Fade, Crossfade and Mix, move the requested entry during notification. Direct fallback must select that occurrence at its new row exactly once, even with duplicate URLs and inside the automatic transition window.
- Removing the target must leave the outgoing entry playing when no automatic transition is due. Preserve newer commands and the natural tail on unopposed automatic preload failure.
- Extend handoff-commands. Run the Linux CTest suite and repeat focused Release checks. Exercise shell and media controls with generated local audio. Measure position and software output independently without a corrective seek.
- Record revision, procedures, outcomes and gaps outside this file. Verify main and applicable CI for delivery and reset. Keep physical routing, Android and slow provider qualification open.
