# Linux — Debian, Ubuntu and Mint

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

Choose a method compatible with your distro. Debian 13 is the native DEB target; Ubuntu 26.04 (resolute) is the Launchpad target.

## Ubuntu 26.04: Launchpad PPA

Launchpad has **accepted the source** version `0.2.0-1~resolute1`. Acceptance is not confirmation that binaries are already built and published. Check the [PPA package list](https://launchpad.net/~younglion/+archive/ubuntu/stable/+packages) for your series/architecture first. Once published:

```bash
sudo apt update
sudo apt install -y software-properties-common
sudo add-apt-repository ppa:younglion/stable
sudo apt update
apt-cache policy younglion-music-player
sudo apt install younglion-music-player
```

This is not a Debian repository; do not add an Ubuntu PPA to Debian. Older Ubuntu and Mint releases should use Snap/Flatpak if the native dependencies cannot be satisfied. Do not change your distribution codename to force a PPA to work.

## Native DEB and signed APT repository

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

## Requirements, updates and removal

For the automatic-download command install `curl` and `coreutils` first if missing. For the signed repository command also install `gnupg`. Check `dpkg --print-architecture` and `cat /etc/os-release`. Do not force-install packages with unresolved dependencies.

```bash
apt-cache policy younglion-music-player
sudo apt update
sudo apt install --only-upgrade younglion-music-player
sudo apt remove younglion-music-player
```

The shared YoungLion APT URL currently serves the signed v0.2.0 snapshot. Future multi-app index publication is not yet automated. Remove the exact YoungLion list/keyring files if no longer used. To remove the Ubuntu PPA, use `sudo add-apt-repository --remove ppa:younglion/stable`; this does not remove the installed package automatically.


See [verification](verification.md) and [troubleshooting](troubleshooting.md) for signing, integrity and common installation errors.
