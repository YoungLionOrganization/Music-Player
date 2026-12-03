# Linux — Alpine and NuraOS

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

Native Linux APK packages for Alpine 3.23, x86_64 and aarch64. NuraOS support depends on the actual installed OS and its libraries; Android APKs are different and cannot be installed using Alpine apk.

## Before installing

```sh
cat /etc/os-release
uname -m
apk --version
```

The package requires Qt 6.8+ and a compatible system. Use an account permitted to install packages, and install Bash, curl and openssl if needed. On Alpine, `doas` may be configured instead of sudo; run the commands as root or substitute the configured privilege tool. Do not add a repository built for an incompatible Alpine release. On NuraOS, check that native package installation and the target Qt/Wayland stack are supported by your particular image.

## File, automatic download and repository methods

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

## Launch and remove

```sh
apk info -e younglion-music-player
MusicPlayerApp
```

For Wayland, use `QT_QPA_PLATFORM=wayland MusicPlayerApp` from an active graphical session. Do not start the GUI as root. Update using the next compatible signed snapshot or package; the v0.2.0 repository is not rolling. Remove using `sudo apk del younglion-music-player` (or doas). Remove only the exact YoungLion repository entry if no longer needed. Never remove all trusted APK keys.

A key downloaded from the package server alone is not an independent trust check. Obtain a trusted copy or fingerprint from the YoungLion publisher before approving the RSA key. Do not use `--allow-untrusted` to bypass verification.


See [verification](verification.md) and [troubleshooting](troubleshooting.md) for integrity and common installation errors.
