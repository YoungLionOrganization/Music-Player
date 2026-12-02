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

## Download

Choose a package from [GitHub Releases](https://github.com/YoungLionOrganization/Music-Player/releases/latest). Each release includes checksums for the published assets.

| Platform | Package | How to start |
| --- | --- | --- |
| Linux | x64 or ARM64 ZIP, DEB, RPM | Extract the ZIP for a system Qt install. Choose DEB for Debian 13 or RPM for Fedora 43. |
| Windows | x64 or ARM64 ZIP | Extract the archive and run `bin/MusicPlayerApp.exe`. |
| macOS | Intel or Apple Silicon ZIP or DMG | Open `MusicPlayerApp.app` from the archive or copy it from the disk image to Applications. Builds use ad-hoc signing. |
| Android | Signed APK for the device ABI | Choose `arm64-v8a` for most modern phones, tablets, and TVs. Other APKs target `armeabi-v7a`, `x86_64`, or `x86`. |

The Linux workflow checks the executable architecture before uploading each ZIP. For signed APT and RPM repositories and the package mirror, see the [distribution guide](docs/releases.md#distribution-after-publication).

Additional Linux channels are built by [Distribute Linux Channels](.github/workflows/distribute-linux.yml). Arch, Alpine, private Flatpak, COPR, Launchpad, Snap Store and OBS are managed independently of GitHub release creation. See the [configuration and installation guide](docs/releases.md#extended-linux-distribution). These channels are not advertised as available until their actual published packages have been verified; existing release tags can be distributed without a new application version.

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
