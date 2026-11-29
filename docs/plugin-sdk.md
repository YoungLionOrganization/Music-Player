# Extension SDK

The host owns one player session. A shell is a QML item that receives the player and registry as required properties. Changing the shell destroys its visual objects and leaves the session in place. The host reloads its bundled shell when an alternate component fails to load.

| Entry path | Contract |
|---|---|
| Bundled Qt plugin | Implements `MusicPlugin` and registers through Qt's static plugin instances |
| Local QML package | A JSON manifest names an entry file relative to the manifest directory |
| Native library | A Qt plugin exposing the interface declared in `sdk/MusicPlugin.h` |

A contribution has an `id`, a display `name`, a `kind` and an `entry`. Use a reverse-domain ID to avoid collisions. A `shell` receives `player` and `plugins`. A `visualizer` receives `player`, whose `waveform` and `spectrum` properties provide normalized samples and band amplitudes. Entry files should instantiate a Qt Quick item. The sample packages demonstrate both contracts.

Native extensions run in the same process as the player and must use a compatible Qt kit, compiler ABI and target architecture. QML packages also execute with the application user's permissions. Install executable packages only from sources you trust. Local QML package references are restored at startup. Use --safe-mode to start with bundled plugins. Loading a native library from the file picker registers it for the current session.

The SDK will follow `MAJOR.MINOR.PATCH`. Keep existing interfaces compatible across additive releases. Document and test any breaking contract before changing its compatibility identifier.

The `page`, `source`, and `settings` kinds receive the same two properties as a shell and open in the default shell's extension panel. A source panel can use `player.enqueue(url)` to deliver local tracks and direct streams to the queue.
