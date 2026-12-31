"""Verify the host's first decoded PCM on initial play and after a seek."""
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

# Use different source formats so a fixed output-device format cannot pass.
formats = {
    "wav": ("pcm_s16le", 16000, 1),
    "flac": ("flac", 48000, 2),
    "mp3": ("libmp3lame", 44100, 2),
    "ogg": ("libvorbis", 44100, 1),
    "m4a": ("aac", 48000, 2),
}

player, ffmpeg, kind = sys.argv[1:]
with TemporaryDirectory() as work:
    malformed = kind == "malformed"
    path = Path(work, "bad.wav" if malformed else f"tone.{kind}")
    command = [player, "--decode-local", path]
    if malformed:
        path.write_bytes(b"RIFF\x00\x00\x00\x00WAVE")
        command.append("--malformed")
    else:
        encoder, rate, channels = formats[kind]
        subprocess.run([
            ffmpeg, "-loglevel", "error", "-f", "lavfi", "-i",
            f"sine=frequency=440:sample_rate={rate}:duration=3",
            "-ac", str(channels), "-c:a", encoder, path,
        ], check=True)

    result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    print(result.stdout, end="")
    result.check_returncode()
    if malformed:
        if "younglion.playback: first-pcm " in result.stdout:
            sys.exit("Malformed input produced PCM")
    else:
        before, _, after = result.stdout.partition("younglion.playback: seek ")
        for phase, trace in (("before", before), ("after", after)):
            pattern = rf"younglion\.playback: first-pcm .* frames [1-9]\d* rate {rate} channels {channels}\b"
            if not re.search(pattern, trace):
                sys.exit(f"Expected {kind} PCM at {rate} Hz with {channels} channel(s) {phase} seek")
