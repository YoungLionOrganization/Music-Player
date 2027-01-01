# MP-17 · Qualify grouped queue edits

Verify roadmap 5.4 on main at 078c46e, building on 5.3. Keep queue edits separate from saved playlists and source files.

- Exercise group moves, removal and unlinking, including empty and repeated links. Only linked groups follow playlist changes. Preserve active identity, decoder progress and transport intent when the current occurrence survives.
- Cover individual track moves and removal within manual groups. Invalid, cross-group and linked-row requests must leave queue, group boundaries, selection and playback untouched.
- Verify the queue model reports matching group membership during notifications and the bundled shell cannot apply stale row actions after a structural change. Keep navigation controls in sync.
- Reproduce failures and add focused regression tests. Verify manual and automatic playback with real decoded fixtures, desktop controls and measured output. Run local CTest, roadmap checks and applicable remote CI.
- Document behavior and measured evidence outside this file. Keep physical checks separate and follow RULES.md for delivery and verified reset.
