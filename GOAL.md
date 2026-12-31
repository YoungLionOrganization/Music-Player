# MP-10 · Preserve local sessions across restart

Base `6195d07`. Verify the host software portion of [roadmap 1.6](ARCHITECTURE.md#L104-L106) and [#68](https://github.com/YoungLionOrganization/Music-Player/issues/68).

1. Restore the same queue occurrence, valid mid-track offset, volume, shuffle, repeat and transition settings in a fresh process. Stay stopped until Play and leave independent saved playlists intact.
2. Protect pending restoration through asynchronous loading and intervening saves. Explicit navigation or Stop must supersede the saved seek. Never transfer an offset to a replacement or use a corrupt selection or out-of-range offset to seek a different timeline.
3. Test real WAV, FLAC, MP3 and AAC/M4A restarts at 2500 ms on Linux with Qt FFmpeg. Check progress after Play, startup without autoplay, duplicate entries and invalid snapshots. Run affected regressions and the full local suite.
4. Record results, verify main delivery and CI, then follow RULES.md through a verified reset and stop. Keep physical Android MediaStore and delayed provider checks open.
