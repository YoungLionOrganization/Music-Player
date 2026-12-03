# Build and publish releases

For end-user installation, see the [platform installation guides](installation/README.md), including package-manager commands, direct downloads, signing-key verification and troubleshooting. This document is intended for release maintainers.

**CI** checks release metadata and runs the desktop matrix on pushes and pull requests. **Build Release Artifacts** stages desktop archives, native Linux packages, macOS disk images, and signed Android APKs, archives the source, and generates SHA-256 checksums. **Publish Release** pins the candidate to the current main commit, verifies CI and the artifact allowlist, then checks uploaded assets before publishing the draft.

1. Update `releases/release.json` with the next `MAJOR.MINOR.PATCH` release and add its notes. Update the asset allowlist when the build matrix changes.
2. Push the candidate to main. Wait for CI and dispatch **Build Release Artifacts** on main.
3. Pass the successful build run ID to **Publish Release** in `validate` mode. Dispatch in `publish` mode after validation passes.

The publication workflow uses the `release` environment and the publishers declared in release metadata. Keep the private Android keystore offline. GitHub Actions signs with the repository's `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS`, and `ANDROID_KEY_PASSWORD` secrets. Keep the same key for future APK updates and increment the Android version code for each distributed release.

Linux archives use system Qt libraries and plugins. Android APKs are intended for direct installation. macOS archives use the normal Qt deployment tool and ad-hoc signing.

## Distribution after publication

**Publish Release** calls **Distribute Published Release** after publishing the GitHub draft. Releases published through GitHub also trigger the distribution workflow. For a retry, dispatch **Distribute Published Release** with the release's Git tag selected as the ref and entered as the tag input.

The job downloads the published assets and compares their GitHub SHA-256 digests and the release tag's commit. It builds and signs the APT indexes and the RPM packages and indexes with the organization's APT and RPM GPG credentials. It then uploads the original downloads and signed repository snapshots to the organization's Cloudflare R2 bucket.

Find the download and repository URLs in `PACKAGE_REPOSITORY_URL/younglion-music-player/releases/<tag>/distribution.json`. The workflow writes this index after all uploads complete. The APT URL uses suite `stable` and component `main`. The RPM URL has an architecture subdirectory such as `x86_64` or `aarch64`. Each repository exposes its public key as `signing-key.asc`. Verify its fingerprint through your trusted YoungLion distribution channel before adding it.

The job uses the organization variables `R2_ENDPOINT`, `R2_BUCKET_NAME`, `PACKAGE_REPOSITORY_URL`, and `RPM_GPG_FINGERPRINT`. It uses the organization secrets `R2_ACCESS_KEY_ID`, `R2_SECRET_ACCESS_KEY`, `APT_GPG_PRIVATE_KEY`, `APT_GPG_PASSPHRASE`, `RPM_GPG_PRIVATE_KEY`, and `RPM_GPG_PASSPHRASE`. The R2 credential needs read and write access to the configured bucket.

## Extended Linux distribution

The separate **Distribute Linux Channels** workflow is called by **Publish Release**
after successful GitHub publication. It also supports manual dispatch from main:
select a published stable tag (for example `v0.2.0`), a channel, and whether to
publish. A version bump is not required to distribute an existing release.
Leave **publish** unchecked to build without sending credentials or uploading to
external stores. Pull requests validate packaging without publishing.

Each job checks the published tag and builds its exact commit. The packaging
recipes come from the workflow revision. Native builds use matching distributions:
Arch x86_64 and Alpine 3.23 x86_64/aarch64. Packages are installed inside the
build containers and checked for unresolved ELF dependencies. Do not assume that
Alpine 3.23 packages will work on every NuraOS branch: confirm its base release,
architecture, and Qt version (minimum 6.8).

| Channel | Required organization configuration | Publication evidence |
| --- | --- | --- |
| Arch | Secrets `PACMAN_GPG_PRIVATE_KEY`, `PACMAN_GPG_PASSPHRASE`; variables `PACMAN_GPG_FINGERPRINT`, `PACMAN_REPO_NAME` | GPG verification and byte-for-byte public R2 download |
| Alpine | Secret `APK_SIGNING_PRIVATE_KEY`; variables `APK_SIGNING_PUBLIC_KEY`, `APK_SIGNING_KEY_NAME` | Derived key matches configured public key; signed package installed; R2 download verified |
| COPR | Secret `COPR_CONFIG`; variable `COPR_PROJECT` (owner/project, or project with `COPR_OWNER`) | Source RPM submitted and remote build command monitored; check published binaries |
| Launchpad | Secrets `LAUNCHPAD_GPG_PRIVATE_KEY`, `LAUNCHPAD_GPG_PASSPHRASE`; variables `LAUNCHPAD_GPG_FINGERPRINT`, `LAUNCHPAD_PPA` (or `LAUNCHPAD_TEAM` + `LAUNCHPAD_PPA_STABLE`), optional `LAUNCHPAD_SERIES` (default resolute) | Signed source upload; Launchpad must accept/build/publish it separately |
| Snap Store | Secret `SNAPCRAFT_STORE_CREDENTIALS`; optional `SNAP_NAME` (defaults to younglion-music-player; never the shared younglion name) | Public stable amd64 version checked after upload |
| OBS | Secret `OBS_TRIGGER_TOKEN`; variables `OBS_PROJECT`, optional `OBS_PACKAGE` (defaults to younglion-music-player) | Existing package source service triggered; verify correct tag and published builds in OBS |
| Private Flatpak | Secrets `FLATPAK_GPG_PRIVATE_KEY`, `FLATPAK_GPG_PASSPHRASE`; variable `FLATPAK_GPG_FINGERPRINT` | Signed remote queried through Flatpak client |

Arch, Alpine and Flatpak also use the existing R2 secrets and variables listed
above. Missing required configuration fails the selected publishing job rather
than pretending that it published. Do not expose credentials in issue reports.
The native snapshots use per-release, per-run URLs to avoid overwriting shared
organization indexes; the verified URL is written in the job summary. This is
not yet the organization-wide rolling Arch, Alpine, or Flatpak repository.

### Install and verify a published native snapshot

After the publishing job succeeds, copy the exact repository URL from its
summary. Verify the public signing-key fingerprint against the organization's
trusted record before importing it.

For Arch, download `pacman.asc`, import with `sudo pacman-key --add pacman.asc`,
locally sign the verified fingerprint, and add a repository section named after
`PACMAN_REPO_NAME` to `/etc/pacman.conf` with
`SigLevel = Required DatabaseRequired` and `Server = <verified snapshot URL>`.
Run `sudo pacman -Syu younglion-music-player`.

For Alpine, download the configured RSA public key from the architecture-specific
snapshot URL, verify it and install it under `/etc/apk/keys/`. Add the repository
URL **without its final architecture segment** to `/etc/apk/repositories`; apk
appends the device architecture. Run `sudo apk update` and
`sudo apk add younglion-music-player`. Use doas instead of sudo if appropriate.

For private Flatpak, download `younglion.gpg` from the verified URL and use
`flatpak remote-add --user --gpg-import=younglion.gpg younglion <verified URL>`,
then `flatpak install --user younglion xyz.younglion.musicplayer`.

### External store acceptance

Existing YoungLion store targets are the fallback when repository or organization variables are not visible to the workflow:

- COPR: `younglion/stable` (override with `COPR_OWNER` and `COPR_PROJECT`).
- Launchpad: `ppa:younglion/stable` (override with `LAUNCHPAD_PPA` or `LAUNCHPAD_TEAM` and `LAUNCHPAD_PPA_STABLE`). The configured upload-key fingerprint takes precedence; the fallback is the long key ID `17CE75CB23C3B230` observed for the Launchpad upload key, not the APT repository signing key.
- OBS: `home:younglion/younglion-music-player` (override with `OBS_PROJECT` and `OBS_PACKAGE`).

The Snap publishing step attempts noninteractive registration using `snapcraft register --yes` and checks access before upload. If registration or access still fails, register the application-specific name in the existing publisher account and ensure the exported credentials have permission for it. Do not reuse the shared `younglion` snap name for Music Player.

To retry an external channel after changing workflow code, dispatch a **new** Distribute Linux Channels run from main with the existing tag, that channel, and publish enabled. Re-running an old failed job uses the original commit. Successful R2 native snapshots need not be rebuilt for these external-store retries.

A successful workflow submission is not always a public release. PPA and OBS
builds may take longer or be rejected. Check the actual public package version
and install it before announcing availability. The COPR job creates the configured project if it is missing, using Fedora 43 x86_64/aarch64 chroots and the existing COPR API credentials. If the account lacks permission, publication fails rather than silently selecting another account. Snap registration
requires a free app-specific name and permission to register and release it.

### Initial OBS setup and subsequent releases

The OBS job now prepares an `obs-source` artifact containing the exact release
source tarball and an openSUSE-specific spec. A service trigger token can invoke
a source service but cannot create a package or upload sources. For the initial
publication, configure the intended OBS project with compatible openSUSE
repositories, then use a source-write-capable authenticated `osc` client.

Download and extract the `obs-source` artifact from the selected workflow.
From a checkout of this repository, run (replace the final path with the
extracted artifact directory):

```sh
bash packaging/obs/upload-source.sh home:younglion younglion-music-player 0.2.0 ./obs-source
```

The helper creates the missing package, checks out the source package, and
commits the pinned tarball and spec. It refuses to replace an existing
source-service or source-link package. For fully automated source publication,
provide an authenticated noninteractive osc configuration as the repository or
organization secret `OBS_SOURCE_CONFIG`, restricted to this repository and
the intended OBS account. Never commit the configuration or paste it into logs.
The workflow forwards that optional configuration to the OBS source uploader.
Without it, the workflow uses the existing `OBS_TRIGGER_TOKEN` and requires
an existing package with a correctly configured source service. A missing
package remains an explicit publication failure; the source artifact is still
available for initial setup. Successful submission is not proof that OBS has
built or published binaries.

Flathub is a distinct service from the private Flatpak repository: its initial
submission must be made and reviewed according to Flathub's human-submission
policy. The private manifest is for the YoungLion repository, not a Flathub
submission. AUR, AppImage and rolling organization-wide indexes are not yet
implemented by this workflow. Do not list a channel as available until it is
publicly verified.
