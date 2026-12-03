# macOS installation

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

Use the ARM64 build on Apple Silicon and x64 on Intel. The binaries use ad-hoc signing, not Apple notarization.

**File:** Download the [Apple Silicon DMG](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-arm64.dmg) or [Intel DMG](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-x64.dmg), open it, and drag the app to Applications. ZIP alternatives are available for [Apple Silicon](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-arm64.zip) and [Intel](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-x64.zip).

**Terminal (automatically download and install for the current user):**
```bash
bash -euo pipefail -c '
  arch=x64; [ "$(uname -m)" != arm64 ] || arch=arm64
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  curl -fL "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-$arch.zip" -o "$tmp/player.zip"
  ditto -x -k "$tmp/player.zip" "$tmp/extracted"
  app=$(find "$tmp/extracted" -type d -name MusicPlayerApp.app -print -quit)
  test -n "$app"
  mkdir -p "$HOME/Applications"
  ditto "$app" "$HOME/Applications/MusicPlayerApp.app"
  open "$HOME/Applications/MusicPlayerApp.app"
'
```

The macOS build is ad-hoc signed, not Apple-notarized. Review any Gatekeeper warning rather than disabling system-wide security.

## Requirements and first launch

Check Apple menu → About This Mac. A chip named Apple M-series uses ARM64; Intel uses x64. Keep the complete `.app` bundle intact. The terminal method installs for the current user in `~/Applications`; the DMG can be copied to the system Applications folder if you have permission.

For the ZIP method, verify the downloaded archive with `shasum -a 256 filename.zip` against the release checksum file. If macOS refuses to open an unnotarized application, consult its Privacy & Security settings only after checking the source and checksum. Do not remove quarantine flags indiscriminately or disable Gatekeeper.

## Update or uninstall

Quit Music Player and replace the old application bundle with the new release. Move the bundle to Trash to uninstall; this does not automatically erase user data.


For download integrity and troubleshooting, see [verification](verification.md) and [troubleshooting](troubleshooting.md).
