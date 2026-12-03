# Installation troubleshooting

[Installation index](README.md) · [Project README](../../README.md)

## Linux

- **Command not found:** install the relevant package manager or command prerequisites. Paste the entire `bash -euo pipefail -c '…'` block including the closing quote. Do not paste just its inner commands into Fish. The explicit Bash wrapper also works in Bash and Zsh. If you see `fish: command substitutions not allowed in command position`, you are using an old unwrapped command; fetch the latest guide. Alpine may use `doas` instead of sudo.
- **Wrong architecture:** run `uname -m`. x86_64 maps to x64/amd64; aarch64 maps to arm64. Android ABI names are different.
- **Unmet dependencies:** compare the distribution and version with the corresponding guide. Native Debian 13, Fedora 43, Arch and Alpine 3.23 builds are not universal binaries. Prefer a compatible Snap/Flatpak instead of forcing incompatible packages.
- **Signature or checksum failure:** stop, verify the source, key fingerprint and exact release version; download again from official links. Do not disable signature checks.
- **PPA package missing:** check the [Launchpad package list](https://launchpad.net/~younglion/+archive/ubuntu/stable/+packages). Source acceptance, building and binary publication are different stages. Use the matching Ubuntu series; never add an Ubuntu PPA to Debian.
- **COPR package missing:** check [the COPR project](https://copr.fedorainfracloud.org/coprs/younglion/stable/) for your Fedora version and architecture, then refresh DNF metadata.
- **Flatpak runtime missing:** ensure the user-level Flathub remote is configured for the KDE runtime. The app itself is distributed by YoungLion's private remote, not Flathub.
- **GUI does not launch:** start `MusicPlayerApp` (native), `snap run younglion-music-player`, or `flatpak run xyz.younglion.musicplayer` from your own graphical session to capture errors. For native binaries, check missing libraries using `ldd "$(command -v MusicPlayerApp)"`. Do not run the graphical app as root.

## Desktop and mobile

Windows: keep the ZIP contents together, check architecture, and verify any missing runtime dependencies. macOS: keep the complete application bundle and review Gatekeeper warnings; the build is not notarized. Android: choose the correct signed APK, check authorization with `adb devices` when using ADB, and preserve data before resolving incompatible application signatures.

## Report an issue

Open an [issue](https://github.com/YoungLionOrganization/Music-Player/issues) with the app version, installation method, operating system version, architecture, exact error output and reproduction steps. Never include private signing keys, account credentials, tokens or personal music files.
