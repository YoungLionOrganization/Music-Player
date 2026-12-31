"""Exercise #71 against a full PCM reference for each temporary fixture."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

player, ffmpeg = sys.argv[1:]
silence = "anullsrc=r=44100:cl=stereo:d="
noise = "anoisesrc=r=44100:c=pink:s=5:a=0.1:d="
with TemporaryDirectory() as work:
    for case in ("indexed", "cbr", "over", "under"):
        path = Path(work, case + ".mp3")
        first, second = ((noise + "2", silence + "4") if case == "under"
                         else (silence + "5", noise + "20"))
        rate = ["-b:a", "128k"] if case == "cbr" else ["-q:a", "2"]
        subprocess.run([
            ffmpeg, "-loglevel", "error", "-f", "lavfi", "-i", first,
            "-f", "lavfi", "-i", second, "-filter_complex", "[0:a][1:a]concat=n=2:v=0:a=1",
            "-ac", "2", "-c:a", "libmp3lame", *rate, "-write_xing", str(int(case == "indexed")), path,
        ], check=True)
        original = path.read_bytes()
        pcm = subprocess.check_output([
            ffmpeg, "-loglevel", "error", "-i", path, "-f", "s16le", "-ac", "2", "-ar", "44100", "-",
        ])
        expected = round(len(pcm) * 1000 / (44100 * 4))
        subprocess.run([player, "--mp3-timeline", path, str(expected), case], check=True)
        if path.read_bytes() != original:
            sys.exit(f"Playback modified the {case} fixture")
