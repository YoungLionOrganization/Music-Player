# MP-13 · Playback speed

Implement roadmap 1.9 and issue #10 from 7b99ec2. Keep the host in charge of playback, transport intent, routing and existing settings.

- Offer 0.5× to 2× in Playback settings and the player API with 1× as the default. Persist the preferred speed. Reject invalid requests. Report the effective speed and visibly fall back to normal speed for HTTP(S) or a backend rejection without losing the preference.
- Apply the same speed to both local decks. Check position progression on decoded audio and verify manual and automatic transitions. Keep transition durations in wall time and media positions in track time.
- Publish effective speed through MPRIS and Android media sessions. Exercise desktop rate commands, position and stream fallback. Cover the settings control, translated labels, persistence and return to local playback.
- Document pitch limitations and evidence. Run targeted regressions, local CTest, roadmap checks and applicable remote CI. Keep physical device checks separate. Follow RULES.md for delivery and verified reset.
