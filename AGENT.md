# YoungLion Music Player

YoungLion is a Qt music player for Linux and Windows desktops and for Android phones, tablets, and TVs. Read [the roadmap](ROADMAP.md) for current delivery gates and [the SDK notes](docs/plugin-sdk.md) before changing extension behavior.

- Keep playback, persistence, and plugin registration in C++. Pass the same narrow player and plugin interfaces to the default shell and to extension shells.
- Use Qt Quick Controls Material and the YoungLion theme tokens. Check compact and wide layouts, keyboard focus, touch targets, and reduced motion before accepting interface changes.
- Treat external QML and native libraries as trusted executable code. Validate package metadata and local entry paths before registration. Keep a way to return to the bundled shell.
- Build out of tree. The root CMake project builds the runtime. Qt Design Studio can retain its own generated project files.
- Use `MAJOR.MINOR.PATCH` for application and plugin releases. Keep concrete product release identifiers in release automation and distribution metadata. Organize the roadmap by acceptance gates.
- Report platform support only after running the relevant workflow on the target. Record remaining gaps in the roadmap.
- Commit completed changes frequently in small, focused commits. Keep unrelated local changes out of each commit.
