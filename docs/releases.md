# Build and publish releases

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
