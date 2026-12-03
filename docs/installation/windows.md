# Windows installation

[Installation index](README.md) · [Project README](../../README.md) · [Latest release](https://github.com/YoungLionOrganization/Music-Player/releases/latest)

Windows x64 and ARM64 are distributed as portable ZIP archives. Choose the native architecture; a Microsoft Store or winget package is not currently confirmed.

**File:** Download [x64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-x64.zip) or [ARM64 ZIP](https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-arm64.zip), extract it, and open `bin/MusicPlayerApp.exe`.

**PowerShell (automatic download):**
```powershell
$arch = if ([System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture -eq 'Arm64') { 'arm64' } else { 'x64' }
$url = "https://github.com/YoungLionOrganization/Music-Player/releases/download/v0.2.0/younglion-music-player-v0.2.0-windows-$arch.zip"
$zip = Join-Path $env:TEMP 'younglion-music-player-v0.2.0.zip'
$dest = Join-Path $env:LOCALAPPDATA 'YoungLion/MusicPlayer/0.2.0'
Invoke-WebRequest -Uri $url -OutFile $zip
Expand-Archive -LiteralPath $zip -DestinationPath $dest -Force
& (Join-Path $dest 'bin/MusicPlayerApp.exe')
```

## Requirements and first launch

- Check Settings → System → About → System type. Choose x64 for Intel/AMD 64-bit, ARM64 for Windows on Arm.
- Keep the extracted directory intact: do not move just the executable out of `bin`.
- Use a normal user account; the PowerShell method installs under your profile and does not require administrator rights.
- If Windows reports a missing runtime or DLL, re-extract the entire archive first and install the supported Microsoft Visual C++ runtime for your architecture if needed.
- If SmartScreen warns about an unfamiliar download, verify the SHA-256 checksum and publisher/source before running it. Do not disable SmartScreen globally.

## Update or uninstall

Download/extract the next release into its own directory, close the running application, then start the new version. Remove the extracted installation directory to uninstall. Application data may be stored separately in your user profile; back it up before deleting anything.


For download integrity and troubleshooting, see [verification](verification.md) and [troubleshooting](troubleshooting.md).
