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

Play local audio files and direct HTTP(S) streams in a Qt Quick Material player. Organize your music in a searchable folder library, save queues or entire folders as playlists, import M3U/M3U8/PLS files, and choose from four built-in visualizers driven by the playing audio.

## Local Link on the development branch

Open **Settings → Local Link** on each installation. The service starts off. Use a trusted private LAN. An Ethernet computer and a Wi-Fi phone can connect through the same router. No account or Internet connection is needed.

1. Enable Local Link, choose the local address on each device and enable **Receive offers and updates** on the destination. For the first connection select **Pair a new device** at both ends.
2. Choose **Listen here** on one device. Enable **Visible on this network** and use **Find nearby devices** on the other, or enter the listener's local address and port directly. Select **Connect**. Compare both complete fingerprints on both screens before confirming. Leave pairing off for subsequent connections.
3. Use **Select for Local Link…** on one or more tracks or **Share via Local Link…** on a playlist. For an independent snapshot choose **Send a copy**, check the destination and prepared size and confirm. The recipient can decline. A copy will not track future edits.
4. For automatic updates select a saved playlist, enable **Include audio as tag-free WAV** and choose **Link updates**. On the other device choose **Auto-download missing audio** once. The owner can now add tracks. Wait for the saved revision on the subscriber before going offline. The same steps work in reverse. Publishing the Studio smart list shares completed items in Player's existing projection.
5. To limit data, leave audio off or select on-demand reception and later **Download missing**. Cover and published lyrics have separate permissions. Use **Pause**, **Resume**, **Unlink and keep copy** or **Stop sharing** to control future changes. Forgetting a device does not recall received files.

Transfers require both apps to run. Reopen a suspended or force-stopped app to reconcile. With multicast blocked, try the manual address. Guest Wi-Fi isolation can block both methods. Never forward the port to the Internet. Version 1 handles one connected peer at a time and up to 256 entries within a 64 KiB control frame. WAV may require much more space than the source. See the [wire contract](docs/local-link.md) and [physical verification checklist](MANUAL_TESTS.md).

Desktop source builds need OpenSSL development files and a Qt TLS backend with TLS 1.3 support. Android source builds need Perl and GNU Make. CMake fetches the SHA-256-pinned OpenSSL 3.5.10 source archive (Apache-2.0) and builds the Android ABI locally. This download is a build dependency only.

## Installation

Latest stable release: **v0.2.0** · [All downloads](https://github.com/YoungLionOrganization/Music-Player/releases/latest) · [Detailed installation guides](docs/installation/README.md)

### Quick install — Linux

Choose the easiest available package manager for your system. No manual package download or YoungLion-hosted repository is required for Snap or COPR.

**Snap Store** — Linux x86_64 with Snap installed:

```bash
sudo snap install younglion-music-player
```

[Snap Store](https://snapcraft.io/younglion-music-player) · [Snap guide](docs/installation/snap.md)

**Fedora 43 — COPR:**

```bash
sudo dnf install -y dnf5-plugins
sudo dnf copr enable younglion/stable
sudo dnf install younglion-music-player
```

[COPR project](https://copr.fedorainfracloud.org/coprs/younglion/stable/) · [Fedora guide](docs/installation/fedora.md)

**Ubuntu 26.04 — Launchpad PPA:** source version `0.2.0-1~resolute1` accepted. Check the [PPA package list](https://launchpad.net/~younglion/+archive/ubuntu/stable/+packages) for published binaries for your architecture before using these commands:

```bash
sudo apt install -y software-properties-common
sudo add-apt-repository ppa:younglion/stable
sudo apt update
sudo apt install younglion-music-player
```

[Ubuntu / Debian guide](docs/installation/debian-ubuntu.md). Do not add this Ubuntu PPA to Debian.

### Quick install — downloadable files

Choose your architecture. Install a native package or extract the portable archive.

| Platform | Download | How to install |
| --- | --- | --- |
| Windows | [x64](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-x64.zip) · [ARM64](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-arm64.zip) | Extract and run `bin/MusicPlayerApp.exe` |
| macOS | [Apple Silicon DMG](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-arm64.dmg) · [Intel DMG](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-macos-x64.dmg) | Open DMG and move the app to Applications |
| Android | [ARM64](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-arm64-v8a.apk) · [ARM32](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-armeabi-v7a.apk) · [x86](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86.apk) · [x86_64](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86_64.apk) | Open the signed APK on your device |
| Debian 13 | [amd64 DEB](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.deb) · [arm64 DEB](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.deb) | `sudo apt install ./FILE.deb` |
| Fedora 43 | [x86_64 RPM](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.rpm) · [aarch64 RPM](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.rpm) | `sudo dnf install ./FILE.rpm` |
| Arch / CachyOS | [Signed x86_64 package](https://packages.younglion.xyz/pacman/stable/x86_64/younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst) | [Verify key/signature and install](docs/installation/arch.md) |
| Alpine 3.23 / compatible NuraOS | [x86_64 APK](https://packages.younglion.xyz/apk/stable/x86_64/younglion-music-player-0.2.0-r0.apk) · [aarch64 APK](https://packages.younglion.xyz/apk/stable/aarch64/younglion-music-player-0.2.0-r0.apk) | [Verify key and install](docs/installation/alpine-nuraos.md) |
| Compatible Linux | [x64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.zip) · [ARM64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.zip) | Extract and run `bin/MusicPlayerApp` |

Replace `FILE` with the downloaded filename. Verify release files using the [SHA-256 checksums](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-SHA256SUMS.txt). Native Linux packages require compatible libraries; the ZIP is not self-contained. macOS builds are ad-hoc signed, not notarized.

### Other installation methods — automatic downloads and signed repositories

Expand the relevant section for copy-and-paste commands. These commands download required files automatically. The shared repository URLs currently route to signed v0.2.0 snapshots; merging future applications into shared indexes is not yet automated. Multi-line installation commands explicitly launch Bash, so paste each complete block directly into Fish, Bash or Zsh. Bash must be installed. Install the needed tools (`bash`, `curl`, `gpg`, `openssl` and the relevant package manager) before use.

<details>
<summary>Arch / CachyOS / EndeavourOS — signed Pacman package and repository</summary>

**File:** Download the [native package](https://packages.younglion.xyz/pacman/stable/x86_64/younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst), its [signature](https://packages.younglion.xyz/pacman/stable/x86_64/younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst.sig), and the [public key](https://packages.younglion.xyz/pacman/stable/x86_64/pacman.asc). Keep the package and signature together. Import the verified key as shown below, then run `sudo pacman -U ./younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst`.

**Terminal (automatic download and install, no repository configuration):**
```bash
bash -euo pipefail -c '
  repo="https://packages.younglion.xyz/pacman/stable/x86_64"
  pkg=younglion-music-player-0.2.0-1-x86_64.pkg.tar.zst
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  cd "$tmp"
  curl -fsSLO "$repo/pacman.asc"
  fpr=$(gpg --batch --show-keys --with-colons pacman.asc | awk -F: "\$1==\"fpr\" {print \$10; exit}")
  test "$fpr" = A005A750E87B568B0E2C04C248841845CE281138
  sudo pacman-key --add pacman.asc
  sudo pacman-key --lsign-key "$fpr"
  curl -fsSLO "$repo/$pkg"
  curl -fsSLO "$repo/$pkg.sig"
  sudo pacman-key --verify "$pkg.sig"
  sudo pacman -U "$pkg"
'
```

**Repository (optional):** after importing the verified key, add the following section to `/etc/pacman.conf` if `[younglion]` is not already defined:
```ini
[younglion]
SigLevel = Required DatabaseRequired
Server = https://packages.younglion.xyz/pacman/stable/$arch
```
```bash
sudo pacman -Syu younglion-music-player
```

The package was built on Arch Linux; Arch derivatives must provide compatible Qt and system libraries. AUR publication is not confirmed.

[Full installation guide](docs/installation/arch.md)

</details>

<details>
<summary>Debian / Ubuntu / Mint — direct DEB download and signed APT repository</summary>

The native DEB targets Debian 13. Ubuntu/Mint users should prefer Snap or Flatpak if their installed Qt/system libraries are incompatible.

**File:** [amd64 DEB](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.deb) or [arm64 DEB](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.deb). Install with `sudo apt install ./<downloaded-file>.deb` (substitute the filename).

**Terminal (automatically download and install, no YoungLion repository):**
```bash
bash -euo pipefail -c '
  case "$(dpkg --print-architecture)" in amd64) arch=x64;; arm64) arch=arm64;; *) echo "Unsupported architecture"; exit 1;; esac
  base="https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0"
  pkg="younglion-music-player-v0.2.0-linux-$arch.deb"
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  cd "$tmp"
  curl -fsSLO "$base/$pkg"
  curl -fsSLO "$base/younglion-music-player-v0.2.0-SHA256SUMS.txt"
  grep -F "  $pkg" younglion-music-player-v0.2.0-SHA256SUMS.txt | sha256sum -c -
  chmod 755 "$tmp"
  chmod 644 "$pkg"
  sudo apt update
  sudo apt install "./$pkg"
'
```

**Signed YoungLion APT repository (optional):**
```bash
bash -euo pipefail -c '
  repo="https://packages.younglion.xyz/apt/stable"
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  curl -fsSL "$repo/signing-key.asc" -o "$tmp/key.asc"
  fpr=$(gpg --batch --show-keys --with-colons "$tmp/key.asc" | awk -F: "\$1==\"fpr\" {print \$10; exit}")
  test "$fpr" = B7069B53B4EE2F34A4CBBD656BAF75861AD05483
  sudo install -d -m 755 /etc/apt/keyrings
  gpg --batch --dearmor < "$tmp/key.asc" | sudo tee /etc/apt/keyrings/younglion.gpg >/dev/null
  sudo chmod 644 /etc/apt/keyrings/younglion.gpg
  printf "deb [signed-by=/etc/apt/keyrings/younglion.gpg] %s stable main\n" "$repo" | sudo tee /etc/apt/sources.list.d/younglion.list
  sudo apt update
  sudo apt install younglion-music-player
'
```

[Full installation guide](docs/installation/debian-ubuntu.md)

</details>

<details>
<summary>Fedora — direct RPM download and signed RPM repository</summary>

**File:** [x86_64 RPM](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-x64.rpm) or [aarch64 RPM](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-linux-arm64.rpm). Install with `sudo dnf install ./<downloaded-file>.rpm` (substitute the filename).

**Terminal (automatic download and checksum verification):**
```bash
bash -euo pipefail -c '
  case "$(uname -m)" in x86_64) arch=x64;; aarch64) arch=arm64;; *) echo "Unsupported architecture"; exit 1;; esac
  base="https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0"
  pkg="younglion-music-player-v0.2.0-linux-$arch.rpm"
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  cd "$tmp"
  curl -fsSLO "$base/$pkg"
  curl -fsSLO "$base/younglion-music-player-v0.2.0-SHA256SUMS.txt"
  grep -F "  $pkg" younglion-music-player-v0.2.0-SHA256SUMS.txt | sha256sum -c -
  chmod 755 "$tmp"
  sudo dnf install "./$pkg"
'
```

**Signed YoungLion RPM repository (optional):**
```bash
bash -euo pipefail -c '
  case "$(uname -m)" in x86_64|aarch64) arch=$(uname -m);; *) echo "Unsupported architecture"; exit 1;; esac
  repo="https://packages.younglion.xyz/rpm/stable"
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  curl -fsSL "$repo/signing-key.asc" -o "$tmp/key.asc"
  fpr=$(gpg --batch --show-keys --with-colons "$tmp/key.asc" | awk -F: "\$1==\"fpr\" {print \$10; exit}")
  test "$fpr" = 5F05EB6B428FE767F420FBD7D288F06305DA19D0
  sudo install -D -m 644 "$tmp/key.asc" /etc/pki/rpm-gpg/RPM-GPG-KEY-younglion
  printf "[younglion]\nname=YoungLion\nbaseurl=%s/%s/\nenabled=1\ngpgcheck=1\nrepo_gpgcheck=1\ngpgkey=file:///etc/pki/rpm-gpg/RPM-GPG-KEY-younglion\n" "${repo%/}" "$arch" | sudo tee /etc/yum.repos.d/younglion.repo
  sudo dnf install younglion-music-player
'
```

Fedora 43 is the native build target; compatibility with other RPM distributions is not guaranteed. COPR is the preferred Fedora-hosted option.

[Full installation guide](docs/installation/fedora.md)

</details>

<details>
<summary>Alpine / NuraOS — signed native APK and repository</summary>

**File:** [aarch64 APK](https://packages.younglion.xyz/apk/stable/aarch64/younglion-music-player-0.2.0-r0.apk) or [x86_64 APK](https://packages.younglion.xyz/apk/stable/x86_64/younglion-music-player-0.2.0-r0.apk). Download the matching [aarch64 public key](https://packages.younglion.xyz/apk/stable/aarch64/younglion.rsa.pub) or [x86_64 public key](https://packages.younglion.xyz/apk/stable/x86_64/younglion.rsa.pub), verify it against your trusted YoungLion key, install it into `/etc/apk/keys/`, then use `sudo apk add ./younglion-music-player-0.2.0-r0.apk`.

**Terminal (download signed key and native package without adding a repository):**
```bash
bash -euo pipefail -c '
  arch=$(uname -m)
  case "$arch" in aarch64|x86_64) ;; *) echo "Unsupported architecture"; exit 1;; esac
  repo="https://packages.younglion.xyz/apk/stable/""$arch"
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  cd "$tmp"
  curl -fsSLO "$repo/younglion.rsa.pub"
  # Inspect the public key fingerprint; compare with your trusted YoungLion record.
  openssl pkey -pubin -in younglion.rsa.pub -outform DER | sha256sum
  read -r -p "Trusted key verified? Type yes: " answer
  test "$answer" = yes
  sudo install -m 644 younglion.rsa.pub /etc/apk/keys/younglion.rsa.pub
  curl -fsSLO "$repo/younglion-music-player-0.2.0-r0.apk"
  sudo apk add ./younglion-music-player-0.2.0-r0.apk
'
```

**Repository (optional):** after importing the trusted RSA key above:
```bash
bash -euo pipefail -c '
  repo="https://packages.younglion.xyz/apk/stable"
  grep -Fxq "$repo" /etc/apk/repositories || printf "%s\n" "$repo" | sudo tee -a /etc/apk/repositories
  sudo apk update
  sudo apk add younglion-music-player
'
```

Use `doas` instead of `sudo` if necessary. This is a Linux APK, not an Android APK. It targets Alpine 3.23 and Qt 6.8 or newer; verify the NuraOS base version and libraries. On a Wayland device, start with `QT_QPA_PLATFORM=wayland MusicPlayerApp`.

[Full installation guide](docs/installation/alpine-nuraos.md)

</details>

<details>
<summary>Linux — private Flatpak installation (x86_64)</summary>

Install Flatpak on your distribution first. The application is not yet confirmed on Flathub; its KDE runtime is provided by Flathub. Use the following commands to add the signed YoungLion remote and install without downloading a file manually:
```bash
bash -euo pipefail -c '
  repo="https://packages.younglion.xyz/flatpak/stable"
  tmp=$(mktemp -d); trap "rm -rf \"\$tmp\"" EXIT
  curl -fsSL "$repo/younglion.gpg" -o "$tmp/key.gpg"
  fpr=$(gpg --batch --show-keys --with-colons "$tmp/key.gpg" | awk -F: "\$1==\"fpr\" {print \$10; exit}")
  test "$fpr" = D1747A3E4949B763D7012C3C480B2C5A038020D8
  flatpak remote-add --user --if-not-exists flathub https://flathub.org/repo/flathub.flatpakrepo
  flatpak remote-add --user --if-not-exists --gpg-import="$tmp/key.gpg" younglion "$repo"
  flatpak install --user younglion xyz.younglion.musicplayer
'
```
```bash
flatpak run xyz.younglion.musicplayer
```

**File alternative:** after the remote has been added, a local bundle can be created using Flatpak tooling; a standalone public `.flatpak` release asset is not currently provided. For a downloadable file use the ZIP/DEB/RPM/native APK or Pacman package appropriate to your system.

[Full installation guide](docs/installation/flatpak.md)

</details>

<details>
<summary>Linux — automatically download and launch the portable ZIP</summary>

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

[Full installation guide](docs/installation/linux-portable.md)

</details>

<details>
<summary>Windows — PowerShell installation</summary>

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

[Full installation guide](docs/installation/windows.md)

</details>

<details>
<summary>macOS — terminal installation</summary>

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

[Full installation guide](docs/installation/macos.md)

</details>

<details>
<summary>Android — automatic download and installation through ADB</summary>

**File:** Download the signed APK matching your device: [ARM64 (most modern phones and tablets)](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-arm64-v8a.apk), [ARM32](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-armeabi-v7a.apk), [x86](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86.apk), or [x86_64](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86_64.apk). Open it using Android's package installer and authorize installation from that source if prompted.

**ADB (automatic download from a computer):** Install Android platform-tools, enable USB debugging on your own device, connect it and authorize the computer. Paste the complete block into Fish, Bash or Zsh on Linux/macOS (or WSL with working ADB device access):
```bash
bash -euo pipefail -c '
  abi=$(adb shell getprop ro.product.cpu.abi | tr -d "\r")
  case "$abi" in arm64-v8a|armeabi-v7a|x86|x86_64) ;; *) echo "Unsupported ABI: $abi"; exit 1;; esac
  curl -fL "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-$abi.apk" -o /tmp/younglion-music-player.apk && adb install -r /tmp/younglion-music-player.apk
'
```

Google Play, Microsoft Store and the Apple App Store are not currently confirmed distribution channels. iOS/iPadOS is not supported by this release.

[Full installation guide](docs/installation/android.md)

</details>

### Detailed documentation

See the [installation guide index](docs/installation/README.md) for platform-specific instructions, requirements, update/uninstall commands and troubleshooting:

| Platform | Guide |
| --- | --- |
| Snap Store | [Snap](docs/installation/snap.md) |
| Fedora / RPM | [Fedora](docs/installation/fedora.md) |
| Debian / Ubuntu / Mint | [Debian and Ubuntu](docs/installation/debian-ubuntu.md) |
| Arch / CachyOS | [Arch](docs/installation/arch.md) |
| Alpine / NuraOS | [Alpine and NuraOS](docs/installation/alpine-nuraos.md) |
| Flatpak / Linux ZIP | [Flatpak](docs/installation/flatpak.md) · [Portable Linux](docs/installation/linux-portable.md) |
| Desktop and mobile | [Windows](docs/installation/windows.md) · [macOS](docs/installation/macos.md) · [Android](docs/installation/android.md) |
| Help | [Verification](docs/installation/verification.md) · [Troubleshooting](docs/installation/troubleshooting.md) |

OBS, AUR, AppImage, public Flathub and the mobile/desktop app stores are not currently confirmed. iOS/iPadOS is unsupported. See [release documentation](docs/releases.md) for distribution maintenance.

## Play music and try extensions

- Open **Add music** to select files, scan a folder, or enter a stream URL. Select an item in the queue to play it. When you select several files, you can keep listening or choose **Cancel** while the player prepares the queue. The supported files appear together in selection order, including duplicates.
- Choose **Playback options (⋯) → Mute** to silence playback without pausing. Moving the volume slider to zero does the same. **Unmute** restores the last nonzero level, even after restarting the player. You can also set a new level with the slider.
- On desktop, use **Settings → Playback → Audio output** to choose a device or follow **System default**. Linux builds with PulseAudio support remember the choice while the device remains available. If it disappears, playback falls back to the system default. Choose the device again after reconnecting it.
- In **Settings → Playback → Playback speed**, choose 0.5× to 2× in steps of 0.25×. The player remembers the setting. Choose 1× for normal playback. Changing speed can also change pitch. HTTP(S) streams play at 1× and the next supported recording restores your preference.
- The player restores the [last saved queue](docs/playlists.md#live-playlist-groups) without starting playback. Reopen any stream whose address contains login details, a query or a fragment after restarting.
- If an HTTP(S) stream drops, the player keeps your place in the queue. It can retry twice, after one second and then two seconds. The player shows the attempt number. Seekable recordings resume near the last position. Live streams reconnect at the current broadcast. **Pause**, **Stop** or selecting another track cancels the wait. If the stream stays unavailable, check access and press **Play** to try again.
- If a local file is missing, unreadable or corrupt, playback stops at that queue entry, even with Repeat enabled. Restore the file or its access, then select the **Retry** row or press **Play**. To skip it, select another track. Each copy in the queue has its own status. The player keeps the queue and saved playlists intact.
- Select **Playlists** in the main navigation to browse, search, create and edit saved playlists independently of the queue. Play directly from a saved list, add tracks, create from a folder, and import/export standard playlist formats. See [playlist guide](docs/playlists.md).
- Under **Settings → Appearance → Theme color**, choose a preset or custom global accent, or restore YoungLion Gold. The separate logo override is optional.
- Open **Settings**, load `examples/compact/manifest.json` from a release archive or `plugins/compact/manifest.json` from a source checkout, and choose **Compact** while music plays. Use **Return to YoungLion** or **Ctrl+Shift+R** to switch back.
- Open the visualizer selector beside **Now playing** to choose **Spectrum**, **Waveform**, **Orbit**, or **Waterfall**. Orbit arranges the frequency bands around a circle. Waterfall shows recent frequency activity over time.
- Load the native example from `examples/spectrum` and choose **Radial Spectrum** in the visualizer menu. Load executable plugins from sources you trust.
- Choose **Mini player** to open a compact playback window. On Linux, MPRIS connects the same queue to desktop media controls. KDE Plasma users can install the [panel and desktop widget](integrations/linux/plasma).
- On Android, start playback to use the system media controls, including when the app is in the background. You can also open supported audio files from Android's app chooser.

## Build and test

Install a Qt 6 kit with Qt Quick Controls, Qt Multimedia with its FFmpeg backend, Qt SQL with SQLite, Qt SVG, and Qt D-Bus on Linux. For Linux output preference and disconnect handling, install the PulseAudio development files (`libpulse-dev` on Debian or Ubuntu) before configuring. Without them, selection lasts for the session and device changes depend on Qt notifications. Desktop catalog support requires OpenSSL and libarchive.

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
