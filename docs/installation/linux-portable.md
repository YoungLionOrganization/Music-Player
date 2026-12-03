# Linux — portable ZIP

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

For users who prefer a file, cannot install a system package, or want a user-local installation. Requires compatible system Qt and libraries; not a self-contained AppImage.

## Requirements and installation

Install curl and unzip for the terminal method. Check `uname -m`; x86_64 uses x64 and aarch64 uses arm64. Install your distribution's Qt 6.8+ Quick/Quick Controls, Multimedia (including its backend), SQL/SQLite, SVG, D-Bus, OpenSSL and libarchive dependencies. Package names differ by distribution.

**File:** [x64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.zip) or [ARM64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.zip). Extract it and run `bin/MusicPlayerApp`.

**Terminal:** with `curl`, `unzip` and compatible system Qt libraries installed:
```bash
bash -euo pipefail -c '
  case "$(uname -m)" in x86_64) arch=x64;; aarch64) arch=arm64;; *) echo "Unsupported architecture"; exit 1;; esac
  dest="$HOME/.local/opt/younglion-music-player/0.2.0"
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  mkdir -p "$dest"
  curl -fL "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-$arch.zip" -o "$tmp/player.zip"
  unzip -o "$tmp/player.zip" -d "$dest"
  chmod +x "$dest/bin/MusicPlayerApp"
  "$dest/bin/MusicPlayerApp"
'
```

The ZIP requires system Qt 6.8+ (Quick, Quick Controls, Multimedia, SQL, SVG and D-Bus), compatible system libraries, and a matching CPU architecture. It is not an AppImage.

## Launch and manage versions

The ZIP preserves its directory layout; do not move only the executable. For a user-local terminal installation, run:

```bash
"$HOME/.local/opt/younglion-music-player/0.2.0/bin/MusicPlayerApp"
```

Use a separate version directory for each future release. Remove the old extracted directory to uninstall that version. Keep user settings and music files unless you intend to delete them. For a missing library, inspect `ldd` on the executable and install the correct distribution dependency; do not copy random shared libraries into the system.


See [verification](verification.md) and [troubleshooting](troubleshooting.md) for integrity and common installation errors.
