# Linux — Fedora and RPM

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

Fedora 43 is the tested native build target. COPR is the preferred Fedora-hosted method. The direct RPM and signed repository are alternatives.

## Recommended: COPR

Fedora 43 users can install using the Fedora-hosted COPR repository. The [COPR build #11426041](https://copr.fedorainfracloud.org/coprs/build/11426041) succeeded. No YoungLion-hosted repository is necessary:
```bash
sudo dnf copr enable younglion/stable
sudo dnf install younglion-music-player
```

If the `copr` subcommand is missing, install the DNF COPR plugin for your Fedora version. Check the [COPR project](https://copr.fedorainfracloud.org/coprs/younglion/stable/) for available Fedora releases and architectures.

For Fedora 43 with DNF5, if necessary install `sudo dnf install dnf5-plugins`. Inspect the enabled repository with `dnf repolist` and available package with `dnf info younglion-music-player`. Only enable the intended YoungLion COPR repository.

## Alternatives: native RPM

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

## Update and uninstall

```bash
sudo dnf upgrade younglion-music-player
sudo dnf remove younglion-music-player
```

If you no longer want COPR, use `sudo dnf copr disable younglion/stable`. If you configured the private RPM snapshot, remove only `/etc/yum.repos.d/younglion-music-player.repo` after uninstalling. The private snapshot is pinned to v0.2.0; it does not automatically follow new releases. Other RPM-based systems require matching libraries; the Fedora RPM is not guaranteed to work on openSUSE/RHEL.


See [verification](verification.md) and [troubleshooting](troubleshooting.md) for signing, integrity and common installation errors.
