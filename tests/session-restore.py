"""Save and reopen each session in separate processes with a private profile."""
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

player, ffmpeg = sys.argv[1:]
for suffix, encoder in (("wav", "pcm_s16le"), ("flac", "flac"), ("mp3", "libmp3lame"), ("m4a", "aac")):
    with TemporaryDirectory() as work:
        path = Path(work, f"tone.{suffix}")
        subprocess.run([
            ffmpeg, "-loglevel", "error", "-f", "lavfi", "-i", "sine=frequency=440:duration=5",
            "-ac", "2", "-c:a", encoder, path,
        ], check=True)
        for phase in ("write", "read"):
            subprocess.run([player, "--cold-restart", phase, path], check=True, env={**os.environ, "HOME": work})
