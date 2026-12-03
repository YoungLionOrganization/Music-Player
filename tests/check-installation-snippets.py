"""Validate pasted installation commands without executing package operations."""
import pathlib
import re
import shlex
import subprocess
import tempfile
import os

ROOT = pathlib.Path(__file__).resolve().parents[1]
paths = [ROOT / "README.md", *sorted((ROOT / "docs/installation").glob("*.md"))]
count = 0
for path in paths:
    for match in re.finditer(r"^```(?:bash|sh)\n(.*?)^```", path.read_text(), re.M | re.S):
        block = match.group(1)
        label = f"{path.relative_to(ROOT)}:{path.read_text()[:match.start()].count(chr(10)) + 1}"
        print(label, flush=True)
        for shell in ("bash", "fish"):
            subprocess.run([shell, "-n", "-c", block], check=True)
        if block.startswith("bash -euo pipefail -c "):
            args = shlex.split(block)
            assert len(args) == 5 and args[:4] == ["bash", "-euo", "pipefail", "-c"], label
            subprocess.run(["bash", "-n", "-c", args[4]], check=True)
            # Verify that Fish passes the exact same script argument as Bash.
            # The fake bash only prints its arguments; no sudo/network/install runs.
            with tempfile.TemporaryDirectory() as tmp:
                stub = pathlib.Path(tmp) / "bash"
                stub.write_text('#!/bin/sh\nprintf "%s" "$4"\n')
                stub.chmod(0o755)
                env = dict(os.environ, PATH=f"{tmp}:{os.environ['PATH']}")
                actual = subprocess.check_output(["fish", "-c", block], env=env, text=True)
                assert actual == args[4], f"Fish changed the embedded Bash script: {label}"
        count += 1
assert count > 0
print(f"Validated {count} installation and documentation shell blocks.")
