#!/usr/bin/env python3
"""Capture real Android measurements without modifying app data.

Run with an authorized USB-debugging device and the desired APK installed.
Each phase is driven by the operator so SAF permission dialogs work normally.
"""
import argparse
import datetime
import json
import pathlib
import re
import subprocess
import time

PACKAGE = "xyz.younglion.musicplayer"
PHASES = ("idle", "scan_400", "rescan_400", "scan_5000", "search_scroll",
          "background_playback", "low_power_playback")

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--serial", help="ADB device serial")
    ap.add_argument("--output", type=pathlib.Path, default=pathlib.Path("android-perf"))
    ap.add_argument("--interval", type=float, default=2.0)
    ap.add_argument("--seconds", type=float, default=30.0, help="Sampling duration per phase")
    ap.add_argument("--phase", choices=PHASES, action="append")
    args = ap.parse_args()
    if args.interval <= 0 or args.seconds <= 0:
        ap.error("interval and seconds must be positive")
    adb = ["adb"] + (["-s", args.serial] if args.serial else [])
    def run(*cmd):
        proc = subprocess.run(adb + list(cmd), capture_output=True, text=True, timeout=30)
        if proc.returncode:
            raise RuntimeError(proc.stderr.strip() or "ADB command failed")
        return proc.stdout
    if run("get-state").strip() != "device":
        raise SystemExit("Connect and authorize an Android device.")
    output = args.output / datetime.datetime.now().strftime("%Y%m%d-%H%M%S-%f")
    output.mkdir(parents=True)
    info = {key: run("shell", "getprop", prop).strip() for key, prop in (
        ("model", "ro.product.model"), ("android", "ro.build.version.release"),
        ("sdk", "ro.build.version.sdk"), ("abi", "ro.product.cpu.abi"))}
    package = run("shell", "dumpsys", "package", PACKAGE)
    info["version"] = next((line.strip() for line in package.splitlines() if "versionName=" in line), "unknown")
    if info["version"] == "unknown":
        raise SystemExit("Install YoungLion Music Player before profiling.")
    (output / "device.json").write_text(json.dumps(info, indent=2), encoding="utf-8")
    for phase in args.phase or PHASES:
        folder = output / phase
        folder.mkdir(exist_ok=True)
        print("Prepare:", phase, flush=True)
        input("Press Enter, then start the action on the phone immediately. ")
        run("shell", "dumpsys", "gfxinfo", PACKAGE, "reset")
        start = time.monotonic()
        samples = []
        while time.monotonic() - start < args.seconds:
            at = time.monotonic() - start
            mem = run("shell", "dumpsys", "meminfo", PACKAGE)
            cpu = run("shell", "dumpsys", "cpuinfo")
            sample = {"elapsed_s": round(at, 3)}
            pss = re.search(r"TOTAL PSS:\s*(\d+)", mem)
            if pss:
                sample["pss_kib"] = int(pss.group(1))
            sample["cpu_lines"] = [line.strip() for line in cpu.splitlines() if PACKAGE in line]
            samples.append(sample)
            (folder / f"mem-{len(samples):04}.txt").write_text(mem, encoding="utf-8")
            time.sleep(max(0, args.interval - (time.monotonic() - start - at)))
        (folder / "samples.json").write_text(json.dumps(samples, indent=2), encoding="utf-8")
        (folder / "gfxinfo.txt").write_text(run("shell", "dumpsys", "gfxinfo", PACKAGE, "framestats"), encoding="utf-8")
        # Filter to explicit aggregate counters; do not save unrelated logcat entries.
        log = run("logcat", "-d", "-t", "3000")
        (folder / "import-metrics.txt").write_text("\n".join(line for line in log.splitlines() if "YLPerf library_import" in line), encoding="utf-8")
        values = [s["pss_kib"] for s in samples if "pss_kib" in s]
        print(phase, "peak sampled PSS KiB:", max(values) if values else "unavailable", flush=True)
    print("Measurements:", output)

if __name__ == "__main__":
    main()
