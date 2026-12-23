"""Run the Linux synthetic folder benchmark with isolated settings and data."""
import pathlib
import subprocess
import os
import sys
import tempfile
import time

for count in (1000, 10000, 50000):
    with tempfile.TemporaryDirectory() as home:
        command = [sys.argv[1], "--measure-library", str(count)]
        env = dict(os.environ, HOME=home, QT_QPA_PLATFORM="offscreen")
        with subprocess.Popen(command, env=env) as run:
            peak = 0
            status = pathlib.Path(f"/proc/{run.pid}/smaps_rollup")
            while run.poll() is None:
                try:
                    for line in status.read_text().splitlines():
                        if line.startswith("Rss:"):
                            peak = max(peak, int(line.split()[1]))
                except (FileNotFoundError, ProcessLookupError):
                    break
                time.sleep(0.025)
            if run.wait():
                raise SystemExit(run.returncode)
            print("sampled peak RSS KiB", peak, flush=True)
