# Linux — Arch, CachyOS and EndeavourOS

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

Native Pacman installation for x86_64. AUR publication is not confirmed. On compatible systems, Snap is an alternative without custom repository setup.

## Before installing

Check `uname -m` (must be x86_64). Install tools with `sudo pacman -Syu --needed curl gnupg`. Arch is a rolling distribution; avoid partial upgrades. In Fish, enter `bash` before the multi-line command blocks.

## Native package and automatic download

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

## Update and remove

Run `sudo pacman -Syu` to keep the system consistent. The private repository is a v0.2.0 snapshot; switch to the next release's repository or download the new signed package for upgrades. To remove the app, use `sudo pacman -R younglion-music-player`. If you added the repository, remove only the matching section from pacman.conf when no longer needed. Do not delete the global Pacman keyring.


See [verification](verification.md) and [troubleshooting](troubleshooting.md) for signing, integrity and common installation errors.
