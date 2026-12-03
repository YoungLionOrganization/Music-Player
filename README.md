# YoungLion Music Player

<img src="MusicPlayerContent/images/musicplayer.svg" alt="YoungLion Music Player logo" width="96">

[![CI](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/ci.yml/badge.svg)](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/ci.yml)
[![Build release artifacts](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/build-artifacts.yml/badge.svg)](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/build-artifacts.yml)
[![Publish release](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/publish-release.yml/badge.svg)](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/publish-release.yml)
[![Distribute published release](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/distribute-release.yml/badge.svg)](https://github.com/YoungLionOrganization/Music-Player/actions/workflows/distribute-release.yml)
[![Latest release](https://img.shields.io/github/v/release/YoungLionOrganization/Music-Player?label=latest%20release)](https://github.com/YoungLionOrganization/Music-Player/releases/latest)
[![Release downloads](https://img.shields.io/github/downloads/YoungLionOrganization/Music-Player/total?label=downloads)](https://github.com/YoungLionOrganization/Music-Player/releases)
[![GPL-3.0](https://img.shields.io/github/license/YoungLionOrganization/Music-Player)](LICENSE)
[![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)](https://www.qt.io/product/qt6)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake&logoColor=white)](https://cmake.org/)
[![Open issues](https://img.shields.io/github/issues/YoungLionOrganization/Music-Player)](https://github.com/YoungLionOrganization/Music-Player/issues)

Play local audio files and direct HTTP(S) streams in a Qt Quick Material player. Organize your music in a searchable folder library, save queues as playlists, and choose from four built-in visualizers driven by the playing audio.

## Installation

Current stable release: **v0.2.0**. Choose either a downloadable package or a terminal installation that downloads the package automatically. You do not need to build the application from source for the supported binary targets.

### Quick selection

| Platform | Download / file installation | Install without a manual download |
| --- | --- | --- |
| Windows x64 / ARM64 | ZIP | PowerShell |
| macOS Intel / Apple Silicon | DMG or ZIP | Terminal |
| Android | Signed APK | ADB from a computer |
| Arch Linux / CachyOS / EndeavourOS (x86_64) | Signed `.pkg.tar.zst` | Pacman / Snap / Flatpak |
| Debian 13 (amd64 / arm64) | `.deb` | APT / direct download / Flatpak / Snap |
| Ubuntu / Mint | `.deb` if compatible | Snap / Flatpak; Launchpad after publication |
| Fedora 43 (x86_64 / aarch64) | `.rpm` | COPR / DNF / Flatpak |
| Alpine 3.23 / compatible NuraOS (x86_64 / aarch64) | Signed native `.apk` | Alpine repository |
| Other compatible Linux distributions | ZIP | Flatpak / Snap / source build |

Downloads: [all release assets](https://github.com/YoungLionOrganization/Music-Player/releases/tag/v0.2.0) · [SHA-256 checksums](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-SHA256SUMS.txt) · [signed APT/RPM repository index](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/distribution.json).

Linux terminal blocks below use **Bash**. If your default shell is Fish (e.g. CachyOS), run `bash` first. Install `curl`, `gpg` (where required), `jq` (for APT/RPM repository setup), `openssl` (for Alpine key verification) and the relevant package manager if they are not already installed. All repository signing checks must remain enabled.

### Windows

**File:** Download [x64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-x64.zip) or [ARM64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-arm64.zip), extract it, and open `bin/MusicPlayerApp.exe`.

**PowerShell (automatic download):**
```powershell
$arch = if ([System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture -eq 'Arm64') { 'arm64' } else { 'x64' }
$url = "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-$arch.zip"
$zip = Join-Path $env:TEMP 'younglion-music-player-v0.2.0.zip'
$dest = Join-Path $env:LOCALAPPDATA 'YoungLion/MusicPlayer/0.2.0'
Invoke-WebRequest -Uri $url -OutFile $zip
Expand-Archive -LiteralPath $zip -DestinationPath $dest -Force
& (Join-Path $dest 'bin/MusicPlayerApp.exe')
```

### macOS

**File:** Download the [Apple Silicon DMG](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-arm64.dmg) or [Intel DMG](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-x64.dmg), open it, and drag the app to Applications. ZIP alternatives are available for [Apple Silicon](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-arm64.zip) and [Intel](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-x64.zip).

**Terminal (automatically download and install for the current user):**
```bash
(
  set -e
  arch=x64; [ "$(uname -m)" != arm64 ] || arch=arm64
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  curl -fL "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-$arch.zip" -o "$tmp/player.zip"
  ditto -x -k "$tmp/player.zip" "$tmp/extracted"
  app=$(find "$tmp/extracted" -type d -name MusicPlayerApp.app -print -quit)
  test -n "$app"
  mkdir -p "$HOME/Applications"
  ditto "$app" "$HOME/Applications/MusicPlayerApp.app"
  open "$HOME/Applications/MusicPlayerApp.app"
)
```

The macOS build is ad-hoc signed, not Apple-notarized. Review any Gatekeeper warning rather than disabling system-wide security.

### Android

**File:** Download the signed APK matching your device: [ARM64 (most modern phones and tablets)](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-arm64-v8a.apk), [ARM32](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-armeabi-v7a.apk), [x86](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86.apk), or [x86_64](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86_64.apk). Open it using Android's package installer and authorize installation from that source if prompted.

**ADB (automatic download from a computer):** Install Android platform-tools, enable USB debugging on your own device, connect it and authorize the computer. Run in Bash on Linux/macOS (or WSL with working ADB device access):
```bash
abi=$(adb shell getprop ro.product.cpu.abi | tr -d '\r')
case "$abi" in arm64-v8a|armeabi-v7a|x86|x86_64) ;; *) echo "Unsupported ABI: $abi"; exit 1;; esac
curl -fL "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-$abi.apk" -o /tmp/younglion-music-player.apk && adb install -r /tmp/younglion-music-player.apk
```

Google Play, Microsoft Store and the Apple App Store are not currently confirmed distribution channels. iOS/iPadOS is not supported by this release.

### Linux — Snap Store (no YoungLion repository required)

On systems with Snap installed and enabled, install the published AMD64 stable revision directly:
```bash
sudo snap install younglion-music-player
```

[Snap Store page](https://snapcraft.io/younglion-music-player) · [verified stable publication](https://github.com/YoungLionOrganization/Music-Player/actions/runs/47046379928). ARM64 Snap builds are not currently available.

### Linux — Fedora COPR

Fedora 43 users can install using the Fedora-hosted COPR repository. The [COPR build #11426041](https://copr.fedorainfracloud.org/coprs/build/11426041) succeeded. No YoungLion-hosted repository is necessary:
```bash
sudo dnf copr enable younglion/stable
sudo dnf install younglion-music-player
```

If the `copr` subcommand is missing, install the DNF COPR plugin for your Fedora version. Check the [COPR project](https://copr.fedorainfracloud.org/coprs/younglion/stable/) for available Fedora releases and architectures.

### Linux — Arch / CachyOS / EndeavourOS (Pacman, x86_64)

**File:** Download the [native package](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/arch/x86_64/younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst), its [signature](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/arch/x86_64/younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst.sig), and the [public key](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/arch/x86_64/pacman.asc). Keep the package and signature together. Import the verified key as shown below, then run `sudo pacman -U ./younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst`.

**Terminal (automatic download and install, no repository configuration):**
```bash
(
  set -e
  repo='https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/arch/x86_64'
  pkg=younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  cd "$tmp"
  curl -fsSLO "$repo/pacman.asc"
  fpr=$(gpg --batch --show-keys --with-colons pacman.asc | awk -F: '$1=="fpr" {print $10; exit}')
  test "$fpr" = A005A750E87B568B0E2C04C248841845CE281138
  sudo pacman-key --add pacman.asc
  sudo pacman-key --lsign-key "$fpr"
  curl -fsSLO "$repo/$pkg"
  curl -fsSLO "$repo/$pkg.sig"
  sudo pacman-key --verify "$pkg.sig" "$pkg"
  sudo pacman -U "$pkg"
)
```

**Repository (optional):** after importing the verified key, add the following section to `/etc/pacman.conf` if `[younglion]` is not already defined:
```ini
[younglion]
SigLevel = Required DatabaseRequired
Server = https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/arch/$arch
```
```bash
sudo pacman -Syu younglion-music-player
```

The package was built on Arch Linux; Arch derivatives must provide compatible Qt and system libraries. AUR publication is not confirmed.

### Linux — Debian / Ubuntu / Mint (APT)

The native DEB targets Debian 13. Ubuntu/Mint users should prefer Snap or Flatpak if their installed Qt/system libraries are incompatible.

**File:** [amd64 DEB](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.deb) or [arm64 DEB](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.deb). Install with `sudo apt install ./<downloaded-file>.deb` (substitute the filename).

**Terminal (automatically download and install, no YoungLion repository):**
```bash
(
  set -e
  case "$(dpkg --print-architecture)" in amd64) arch=x64;; arm64) arch=arm64;; *) echo 'Unsupported architecture'; exit 1;; esac
  base='https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0'
  pkg="younglion-music-player-v0.2.0-linux-$arch.deb"
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  cd "$tmp"
  curl -fsSLO "$base/$pkg"
  curl -fsSLO "$base/younglion-music-player-v0.2.0-SHA256SUMS.txt"
  grep -F "  $pkg" younglion-music-player-v0.2.0-SHA256SUMS.txt | sha256sum -c -
  chmod 755 "$tmp"
  sudo apt install "./$pkg"
)
```

**Signed YoungLion APT repository (optional):**
```bash
(
  set -e
  repo=$(curl -fsSL 'https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/distribution.json' | jq -er .apt)
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  curl -fsSL "$repo/signing-key.asc" -o "$tmp/key.asc"
  fpr=$(gpg --batch --show-keys --with-colons "$tmp/key.asc" | awk -F: '$1=="fpr" {print $10; exit}')
  test "$fpr" = B7069B53B4EE2F34A4CBBD656BAF75861AD05483
  sudo install -d -m 755 /etc/apt/keyrings
  gpg --batch --dearmor < "$tmp/key.asc" | sudo tee /etc/apt/keyrings/younglion-music-player.gpg >/dev/null
  sudo chmod 644 /etc/apt/keyrings/younglion-music-player.gpg
  printf 'deb [signed-by=/etc/apt/keyrings/younglion-music-player.gpg] %s stable main\n' "$repo" | sudo tee /etc/apt/sources.list.d/younglion-music-player.list
  sudo apt update
  sudo apt install younglion-music-player
)
```

**Ubuntu 26.04 Launchpad PPA — pending binary publication:** The signed source upload to [younglion/stable](https://launchpad.net/~younglion/+archive/ubuntu/stable) succeeded, but binary build/availability has not yet been independently verified. Once the package appears for your Ubuntu series, the intended installation is:
```bash
sudo add-apt-repository ppa:younglion/stable
sudo apt update
sudo apt install younglion-music-player
```

### Linux — Fedora / compatible RPM distributions

**File:** [x86_64 RPM](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.rpm) or [aarch64 RPM](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.rpm). Install with `sudo dnf install ./<downloaded-file>.rpm` (substitute the filename).

**Terminal (automatic download and checksum verification):**
```bash
(
  set -e
  case "$(uname -m)" in x86_64) arch=x64;; aarch64) arch=arm64;; *) echo 'Unsupported architecture'; exit 1;; esac
  base='https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0'
  pkg="younglion-music-player-v0.2.0-linux-$arch.rpm"
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  cd "$tmp"
  curl -fsSLO "$base/$pkg"
  curl -fsSLO "$base/younglion-music-player-v0.2.0-SHA256SUMS.txt"
  grep -F "  $pkg" younglion-music-player-v0.2.0-SHA256SUMS.txt | sha256sum -c -
  chmod 755 "$tmp"
  sudo dnf install "./$pkg"
)
```

**Signed YoungLion RPM repository (optional):**
```bash
(
  set -e
  case "$(uname -m)" in x86_64|aarch64) arch=$(uname -m);; *) echo 'Unsupported architecture'; exit 1;; esac
  repo=$(curl -fsSL 'https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/distribution.json' | jq -er .rpm)
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  curl -fsSL "$repo/signing-key.asc" -o "$tmp/key.asc"
  fpr=$(gpg --batch --show-keys --with-colons "$tmp/key.asc" | awk -F: '$1=="fpr" {print $10; exit}')
  test "$fpr" = 5F05EB6B428FE767F420FBD7D288F06305DA19D0
  sudo install -D -m 644 "$tmp/key.asc" /etc/pki/rpm-gpg/RPM-GPG-KEY-younglion-music-player
  printf '[younglion-music-player]\nname=YoungLion Music Player\nbaseurl=%s/%s/\nenabled=1\ngpgcheck=1\nrepo_gpgcheck=1\ngpgkey=file:///etc/pki/rpm-gpg/RPM-GPG-KEY-younglion-music-player\n' "${repo%/}" "$arch" | sudo tee /etc/yum.repos.d/younglion-music-player.repo
  sudo dnf install younglion-music-player
)
```

Fedora 43 is the native build target; compatibility with other RPM distributions is not guaranteed. COPR is the preferred Fedora-hosted option.

### Linux — Alpine / NuraOS (native APK)

**File:** [aarch64 APK](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/alpine/aarch64/younglion-music-player-0.2.0-r0.apk) or [x86_64 APK](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/alpine/x86_64/younglion-music-player-0.2.0-r0.apk). Download the matching [aarch64 public key](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/alpine/aarch64/younglion.rsa.pub) or [x86_64 public key](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/alpine/x86_64/younglion.rsa.pub), verify it against your trusted YoungLion key, install it into `/etc/apk/keys/`, then use `sudo apk add ./younglion-music-player-0.2.0-r0.apk`.

**Terminal (download signed key and native package without adding a repository):**
```bash
(
  set -e
  arch=$(uname -m)
  case "$arch" in aarch64|x86_64) ;; *) echo 'Unsupported architecture'; exit 1;; esac
  repo='https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/alpine/'"$arch"
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  cd "$tmp"
  curl -fsSLO "$repo/younglion.rsa.pub"
  # Inspect the public key fingerprint; compare with your trusted YoungLion record.
  openssl pkey -pubin -in younglion.rsa.pub -outform DER | sha256sum
  read -r -p 'Trusted key verified? Type yes: ' answer
  test "$answer" = yes
  sudo install -m 644 younglion.rsa.pub /etc/apk/keys/younglion.rsa.pub
  curl -fsSLO "$repo/younglion-music-player-0.2.0-r0.apk"
  sudo apk add ./younglion-music-player-0.2.0-r0.apk
)
```

**Repository (optional):** after importing the trusted RSA key above:
```bash
repo='https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/alpine'
grep -Fxq "$repo" /etc/apk/repositories || printf '%s\n' "$repo" | sudo tee -a /etc/apk/repositories
sudo apk update
sudo apk add younglion-music-player
```

Use `doas` instead of `sudo` if necessary. This is a Linux APK, not an Android APK. It targets Alpine 3.23 and Qt 6.8 or newer; verify the NuraOS base version and libraries. On a Wayland device, start with `QT_QPA_PLATFORM=wayland MusicPlayerApp`.

### Linux — Flatpak (private signed repository, x86_64)

Install Flatpak on your distribution first. The application is not yet confirmed on Flathub; its KDE runtime is provided by Flathub. Use the following commands to add the signed YoungLion remote and install without downloading a file manually:
```bash
(
  set -e
  repo='https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/extended/47043892917-1/flatpak'
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  curl -fsSL "$repo/younglion.gpg" -o "$tmp/key.gpg"
  fpr=$(gpg --batch --show-keys --with-colons "$tmp/key.gpg" | awk -F: '$1=="fpr" {print $10; exit}')
  test "$fpr" = D1747A3E4949B763D7012C3C480B2C5A038020D8
  flatpak remote-add --user --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
  flatpak remote-add --user --if-not-exists --gpg-import="$tmp/key.gpg" younglion-music-player-v020 "$repo"
  flatpak install --user younglion-music-player-v020 xyz.younglion.musicplayer
)
```
```bash
flatpak run xyz.younglion.musicplayer
```

**File alternative:** after the remote has been added, a local bundle can be created using Flatpak tooling; a standalone public `.flatpak` release asset is not currently provided. For a downloadable file use the ZIP/DEB/RPM/native APK or Pacman package appropriate to your system.

### Linux — portable ZIP

**File:** [x64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.zip) or [ARM64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.zip). Extract it and run `bin/MusicPlayerApp`.

**Terminal:** with `curl`, `unzip` and compatible system Qt libraries installed:
```bash
(
  set -e
  case "$(uname -m)" in x86_64) arch=x64;; aarch64) arch=arm64;; *) echo 'Unsupported architecture'; exit 1;; esac
  dest="$HOME/.local/opt/younglion-music-player/0.2.0"
  tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
  mkdir -p "$dest"
  curl -fL "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-$arch.zip" -o "$tmp/player.zip"
  unzip -o "$tmp/player.zip" -d "$dest"
  chmod +x "$dest/bin/MusicPlayerApp"
  "$dest/bin/MusicPlayerApp"
)
```

The ZIP requires system Qt 6.8+ (Quick, Quick Controls, Multimedia, SQL, SVG and D-Bus), compatible system libraries, and a matching CPU architecture. It is not an AppImage.

### Update and remove

Use the same package manager used for installation (`pacman`, `apt`, `dnf`, `apk`, `snap`, or `flatpak`) to remove the application. Snap and COPR can deliver newer published versions through their normal updates. YoungLion's current signed repositories are **version-specific snapshots**, not yet rolling repositories; follow the instructions for the next release when upgrading. ZIP users can remove the extracted application directory.

OBS, AUR, AppImage and public Flathub releases are not currently confirmed. See [release and distribution documentation](docs/releases.md) for publishing details, verification and current channel limitations.

## Play music and try extensions

- Open **Add music** to select files, scan a folder, or enter a stream URL. Select an item in the queue to play it.
- Save the active queue from **Add music → Playlists**, then append it in a later session.
- Under **Settings → Appearance**, choose a custom logo color or use the active theme color.
- Open **Settings**, load `examples/compact/manifest.json` from a release archive or `plugins/compact/manifest.json` from a source checkout, and choose **Compact** while music plays. Use **Return to YoungLion** or **Ctrl+Shift+R** to switch back.
- Open the visualizer selector beside **Now playing** to choose **Spectrum**, **Waveform**, **Orbit**, or **Waterfall**. Orbit arranges the frequency bands around a circle. Waterfall shows recent frequency activity over time.
- Load the native example from `examples/spectrum` and choose **Radial Spectrum** in the visualizer menu. Load executable plugins from sources you trust.
- Choose **Mini player** to open a compact playback window. On Linux, MPRIS connects the same queue to desktop media controls. KDE Plasma users can install the [panel and desktop widget](integrations/linux/plasma).
- On Android, start playback to use the system media controls, including when the app is in the background. You can also open supported audio files from Android's app chooser.

## Build and test

Install a Qt 6 kit with Qt Quick Controls, Qt Multimedia with its FFmpeg backend, Qt SQL with SQLite, Qt SVG, and Qt D-Bus on Linux. Desktop catalog support requires OpenSSL and libarchive.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

For a Linux install into an isolated directory, use `cmake --install build --prefix ./stage`, then run `./stage/bin/MusicPlayerApp`. Install the desktop entry into the intended system or user prefix to integrate with desktop controls.

```sh
kpackagetool6 --type Plasma/Applet --install integrations/linux/plasma
```

## Contribute and release

- [Roadmap](ROADMAP.md) tracks platform and extension acceptance criteria.
- [Plugin SDK](docs/plugin-sdk.md) describes shell, visualizer, and panel contributions.
- [Catalog guide](docs/catalog.md) covers self-hosting, moderation and package signing.
- [Release guide](docs/releases.md) covers CI, release artifacts, signing and publication.

Source code is available under the terms in [LICENSE](LICENSE).
