# Android installation

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

The release contains four signed APK variants for Android. No Google Play publication has been confirmed.

**File:** Download the signed APK matching your device: [ARM64 (most modern phones and tablets)](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-arm64-v8a.apk), [ARM32](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-armeabi-v7a.apk), [x86](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86.apk), or [x86_64](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-x86_64.apk). Open it using Android's package installer and authorize installation from that source if prompted.

**ADB (automatic download from a computer):** Install Android platform-tools, enable USB debugging on your own device, connect it and authorize the computer. Paste the complete block into Fish, Bash or Zsh on Linux/macOS (or WSL with working ADB device access):
```bash
bash -euo pipefail -c '
  abi=$(adb shell getprop ro.product.cpu.abi | tr -d "\r")
  case "$abi" in arm64-v8a|armeabi-v7a|x86|x86_64) ;; *) echo "Unsupported ABI: $abi"; exit 1;; esac
  curl -fL "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-android-$abi.apk" -o /tmp/younglion-music-player.apk && adb install -r /tmp/younglion-music-player.apk
'
```

Google Play, Microsoft Store and the Apple App Store are not currently confirmed distribution channels. iOS/iPadOS is not supported by this release.

## Choose the correct APK

| Device ABI | When to choose |
| --- | --- |
| arm64-v8a | Most current Android phones and tablets |
| armeabi-v7a | Older 32-bit ARM devices |
| x86_64 | 64-bit x86 emulators or devices |
| x86 | 32-bit x86 emulators or devices |

## Install without a computer

1. Open the matching APK link on your Android device.
2. Open the downloaded file in the system package installer.
3. If prompted, temporarily allow your browser or file manager to install apps from that source; turn the permission off again afterwards.
4. Launch Music Player from the app launcher and grant only necessary media access.

## ADB troubleshooting and updates

Run `adb devices` to check that your device is authorized. If multiple devices are connected, select the intended one with `adb -s SERIAL` for each command. A signature mismatch means the old app was signed with another key; do not uninstall it without backing up its data. Install newer official APKs over the existing app with `adb install -r path/to/app.apk`.

Uninstall from Android Settings → Apps → YoungLion Music Player. Uninstalling may remove app data.


For download integrity and troubleshooting, see [verification](verification.md) and [troubleshooting](troubleshooting.md).
