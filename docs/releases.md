# Build and publish releases

**CI** checks release metadata and runs the desktop matrix on pushes and pull requests. **Build Release Artifacts** stages desktop archives and signed Android APKs, archives the source, and generates SHA-256 checksums. **Publish Release** pins the candidate to the current main commit, verifies CI and the artifact allowlist, then checks uploaded assets before publishing the draft.

1. Update `releases/release.json` with the next `MAJOR.MINOR.PATCH` release and add its notes. Update the asset allowlist when the build matrix changes.
2. Push the candidate to main. Wait for CI and dispatch **Build Release Artifacts** on main.
3. Pass the successful build run ID to **Publish Release** in `validate` mode. Dispatch in `publish` mode after validation passes.

The publication workflow uses the `release` environment and the publishers declared in release metadata. Keep the private Android keystore offline. GitHub Actions signs with the repository's `ANDROID_KEYSTORE_BASE64`, `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS`, and `ANDROID_KEY_PASSWORD` secrets. Keep the same key for future APK updates and increment the Android version code for each distributed release.

Linux archives use system Qt libraries and plugins. Android APKs are intended for direct installation. macOS archives use the normal Qt deployment tool and ad-hoc signing.
