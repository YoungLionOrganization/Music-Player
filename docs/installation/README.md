# Installation guide

[Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

The current stable release documented here is **v0.2.0**. Start with the simplest method your platform supports, then use a detailed guide for direct downloads, signing and optional repositories.

## Choose your platform

| Platform / channel | Guide | Recommended starting point |
| --- | --- | --- |
| Linux x86_64 with Snap | [Snap](snap.md) | `sudo snap install younglion-music-player` |
| Fedora 43 | [Fedora / RPM](fedora.md) | COPR |
| Ubuntu 26.04 | [Debian / Ubuntu / Mint](debian-ubuntu.md) | Snap or PPA when binaries are published |
| Debian 13 | [Debian / Ubuntu / Mint](debian-ubuntu.md) | DEB / signed APT |
| Arch / CachyOS / EndeavourOS | [Arch / Pacman](arch.md) | Signed native package |
| Alpine / compatible NuraOS | [Alpine / NuraOS](alpine-nuraos.md) | Signed native APK |
| Other compatible Linux (x86_64) | [Flatpak](flatpak.md) | Private Flatpak remote |
| Linux x64 / ARM64 | [Portable ZIP](linux-portable.md) | Download and extract |
| Windows x64 / ARM64 | [Windows](windows.md) | ZIP / PowerShell |
| macOS Intel / Apple Silicon | [macOS](macos.md) | DMG / Terminal |
| Android | [Android](android.md) | Signed APK / ADB |

## Publication status

Snap stable AMD64 revision 1 and COPR build [#11426041](https://copr.fedorainfracloud.org/coprs/build/11426041) are verified through the publishing workflows. The publisher received Launchpad source acceptance for `0.2.0-1~resolute1`; check the [PPA package list](https://launchpad.net/~younglion/+archive/ubuntu/stable/+packages) before installing, because binary builds and publication are separate. GitHub release files and signed YoungLion native/Flatpak snapshots are also available. OBS, AUR, AppImage, public Flathub and mobile/desktop app store publications are not confirmed.

## Further help

- [Verification and repository signing keys](verification.md)
- [Troubleshooting and support](troubleshooting.md)
- [Release and distribution documentation](../releases.md) (for maintainers)

The commands are intended for the matching architecture and distribution. Physical-device installation tests are not implied by package build or publication success. Native snapshots are version-specific rather than rolling repositories.
