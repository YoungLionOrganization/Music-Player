# Verify downloads and signing keys

[Installation index](README.md) · [Project README](../../README.md)

## Release files

Download the matching [v0.2.0 checksums](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-SHA256SUMS.txt) from the official GitHub release. Keep the expected filename unchanged. For Linux:

```bash
sha256sum younglion-music-player-v0.2.0-linux-x64.deb
```

Compare the result with the entry for that exact file in SHA256SUMS. On macOS use `shasum -a 256 filename`; on Windows use `Get-FileHash -Algorithm SHA256 -Path .\filename`. A checksum verifies the bytes against the official release manifest, not an independent developer signature. Do not install a file whose checksum differs.

## Signed Linux repositories

| Channel | Expected public GPG fingerprint |
| --- | --- |
| APT | `B7069B53B4EE2F34A4CBBD656BAF75861AD05483` |
| RPM | `5F05EB6B428FE767F420FBD7D288F06305DA19D0` |
| Pacman | `A005A750E87B568B0E2C04C248841845CE281138` |
| Private Flatpak | `D1747A3E4949B763D7012C3C480B2C5A038020D8` |

Check downloaded keys with `gpg --show-keys --fingerprint filename` before trusting them. Compare the entire primary fingerprint against an independent trusted publisher record. For Alpine RSA keys, compute the SHA-256 hash of the DER-encoded public key with `openssl pkey -pubin -in younglion.rsa.pub -outform DER | sha256sum` and compare against your trusted publisher key record; no independent Alpine fingerprint is published here. Do not use an unverified key.

Keep package-manager signature checks enabled. Snap Store, COPR and Launchpad use their own package distribution trust mechanisms. The Launchpad upload key is distinct from the YoungLion APT repository signing key. Never import a private key to install this application.

## Release-specific repositories

The [distribution index](https://packages.younglion.xyz/younglion-music-player/releases/v0.2.0/distribution.json) points to immutable APT/RPM snapshots. Arch, Alpine and Flatpak use [verified extended distribution run 47043892917](https://github.com/YoungLionOrganization/Music-Player/actions/runs/47043892917). They are pinned to a release, not rolling repositories. Consult the installation instructions for a newer release before changing repository URLs.
