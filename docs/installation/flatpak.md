# Linux — Flatpak

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

Private signed YoungLion Flatpak repository for x86_64. This is not a Flathub application listing; Flathub supplies the KDE runtime.

## Requirements

Install Flatpak with the package manager for your OS. On Debian/Ubuntu or Fedora, install `flatpak` with apt/dnf respectively; on Arch, use `sudo pacman -Syu flatpak`. Install curl and GnuPG for key verification. A user-level remote does not require root. The runtime may require additional downloads from Flathub.

## Installation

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

## Check, update and remove

```bash
flatpak info --user xyz.younglion.musicplayer
flatpak run xyz.younglion.musicplayer
flatpak update --user xyz.younglion.musicplayer
flatpak uninstall --user xyz.younglion.musicplayer
```

The remote is pinned to v0.2.0; for a later release follow its new remote instructions. After uninstalling, remove the exact app remote with `flatpak remote-delete --user younglion-music-player-v020` if it is unused. Leave shared runtimes and Flathub alone unless you intentionally want to remove them. Do not pass `--delete-data` unless you intend to erase application data.


See [verification](verification.md) and [troubleshooting](troubleshooting.md) for integrity and common installation errors.
