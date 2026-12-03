# Linux — Snap Store

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

The simplest installation on supported x86_64 Linux systems. No custom YoungLion repository is required.

On systems with Snap installed and enabled, install the published AMD64 stable revision directly:
```bash
sudo snap install younglion-music-player
```

[Snap Store page](https://snapcraft.io/younglion-music-player) · [verified stable publication](https://github.com/YoungLionOrganization/Music-Player/actions/runs/47046379928). ARM64 Snap builds are not currently available.

## Prerequisites

Snapd must be installed, enabled and supported by your distribution. Ubuntu normally includes it. On other distributions follow the [official snapd setup guide](https://snapcraft.io/docs/installing-snapd). Check `snap version` before installing. Some distributions do not support Snap by default; choose Flatpak or a native package instead.

## Launch, inspect, update and remove

```bash
snap list younglion-music-player
snap run younglion-music-player
sudo snap refresh younglion-music-player
sudo snap remove younglion-music-player
```

If you want to keep an official Snap file for offline transfer, run `snap download younglion-music-player` on a compatible amd64 machine. Keep the downloaded `.snap` and assertion file together. On the destination, use `sudo snap ack ./FILE.assert` followed by `sudo snap install ./FILE.snap` with the actual filenames. Do not use `--dangerous` to bypass signature validation. Dependencies and content snaps may still require network access.


See [verification](verification.md) and [troubleshooting](troubleshooting.md) for signing, integrity and common installation errors.
