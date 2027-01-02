"""Drive Qt route changes on a private PulseAudio server with two virtual sinks."""
import array
import math
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import time
import wave

from pcm_integrity import check_stereo, stereo_tone

player, pulse, pactl, parec, *options = sys.argv[1:]
if options and options != ["--stereo"]:
    raise ValueError("Expected --stereo or no options")
stereo = bool(options)
references = {"Primary": (44100, 440), "Other": (48000, 660)}


def control(*args):
    return subprocess.check_output([pactl, *args], text=True, timeout=5).strip()


def add_other():
    return control("load-module", "module-null-sink", "sink_name=Other", "rate=48000")


def write_reference(work, sink):
    rate, frequency = references[sink]
    samples = stereo_tone(rate, frequency)
    if sys.byteorder != "little":
        samples.byteswap()
    with wave.open(str(Path(work, sink + ".wav")), "wb") as output:
        output.setparams((2, 2, rate, 0, "NONE", "not compressed"))
        output.writeframes(samples.tobytes() * 20)


def measure_stereo(sink):
    rate, frequency = references[sink]
    verify_rate(sink)
    capture = subprocess.Popen([parec, "-d", sink + ".monitor", f"--rate={rate}",
                                "--channels=2", "--format=s16le", "--latency-msec=60"],
                               stdout=subprocess.PIPE)
    try:
        # Skip a fixed 250 ms of monitor startup. Check the very next window once.
        size = (rate // 4) * 4
        capture.stdout.read(size)
        samples = array.array("h", capture.stdout.read(size))
        if sys.byteorder != "little":
            samples.byteswap()
        for result in check_stereo(samples, rate, frequency):
            print(sink, rate, result, flush=True)
    finally:
        capture.terminate()
        capture.wait(timeout=5)


def verify_rate(sink):
    sinks = control("list", "short", "sinks").splitlines()
    rate = f"{references[sink][0]}Hz"
    if not any(row.split()[1] == sink and rate in row for row in sinks):
        raise RuntimeError("Unexpected sample rate on " + sink)
    return rate


def measure(sink):
    rate = verify_rate(sink)
    capture = subprocess.Popen([parec, "-d", sink + ".monitor", "--rate=44100",
                                "--channels=1", "--format=s16le", "--latency-msec=25"],
                               stdout=subprocess.PIPE)
    try:
        # Allow asynchronous backend startup, then require a 250 ms block of signal.
        for _ in range(8):
            samples = array.array("h", capture.stdout.read(22050))
            if len(samples) != 11025:
                raise RuntimeError("Short monitor read")
            rms = math.sqrt(sum(x * x for x in samples) / len(samples))
            if rms >= 100:
                print("Monitor", sink, rate, "RMS", round(rms, 2), flush=True)
                return
        raise RuntimeError("No tone on selected monitor")
    finally:
        capture.terminate()
        capture.wait(timeout=5)


with TemporaryDirectory() as work:
    os.environ.update(HOME=work, XDG_CONFIG_HOME=work, XDG_DATA_HOME=work,
                      PULSE_CONFIG_PATH=work + "/pulse", XDG_RUNTIME_DIR=work,
                      PULSE_SERVER="unix:" + work + "/pulse.sock",
                      PULSE_STATE_PATH=work, PULSE_RUNTIME_PATH=work)
    Path(work, "pulse").mkdir()
    Path(work, "pulse", "daemon.conf").write_text("alternate-sample-rate = 44100\n")
    args = [pulse, "-n", "--log-level=0", "--daemonize=no", "--exit-idle-time=-1", "--use-pid-file=no",
            "-L", "module-native-protocol-unix socket=" + work + "/pulse.sock",
            "-L", "module-null-sink sink_name=Primary rate=44100"]
    if os.getenv("PULSE_MODULE_PATH"):
        args.extend(["-p", os.environ["PULSE_MODULE_PATH"]])
    server = subprocess.Popen(args)
    try:
        for _ in range(100):
            if Path(work, "pulse.sock").exists() or server.poll() is not None:
                break
            time.sleep(0.05)
        control("set-default-sink", "Primary")
        spare = control("load-module", "module-null-sink", "sink_name=Spare", "rate=44100")
        other = add_other()
        if stereo:
            for sink in references:
                write_reference(work, sink)
        phases = ("stereo",) if stereo else ("select", "restore", "fallback", "missing")
        for phase in phases:
            if phase == "restore":
                control("unload-module", spare)
            if phase == "missing":
                control("unload-module", other)
            with subprocess.Popen([player, "--output-routing", work, phase], text=True,
                                  stdout=subprocess.PIPE) as child:
                for line in child.stdout:
                    command, argument = line.strip().split()
                    if command == "default":
                        control("set-default-sink", argument)
                    elif command == "reorder":
                        control("unload-module", spare)
                        spare = control("load-module", "module-null-sink", "sink_name=Spare", "rate=44100")
                    elif command == "remove":
                        control("unload-module", other)
                    elif command == "attach":
                        other = add_other()
                    elif command == "stereo":
                        measure_stereo(argument)
                    elif command == "measure":
                        measure(argument)
                    else:
                        raise RuntimeError("Unknown routing step")
                    Path(work, "done").touch()
                if child.wait():
                    raise RuntimeError("Routing failed at " + phase)
    finally:
        server.terminate()
        server.wait(timeout=5)
