"""Exercise MPRIS Previous on a stream that cannot serve range requests."""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from threading import Event, Thread
import time


def bus(action, *args):
    return subprocess.check_output([
        "busctl", "--user", action, "org.mpris.MediaPlayer2.younglion",
        "/org/mpris/MediaPlayer2", "org.mpris.MediaPlayer2.Player", *args
    ], text=True, stderr=subprocess.DEVNULL).strip()


def get(prop):
    return bus("get-property", prop)


def wait_for(condition):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        try:
            if condition():
                return
        except subprocess.CalledProcessError:
            pass  # The service may still be registering.
        time.sleep(0.1)
    raise TimeoutError("MPRIS did not reach the expected state")


class Live(BaseHTTPRequestHandler):
    def do_GET(self):
        self.server.requested.set()
        if not self.server.ready.wait(5):
            return
        self.send_response(200)
        self.send_header("Content-Type", "audio/mpeg")
        self.send_header("Accept-Ranges", "none")
        self.end_headers()
        try:
            if self.path == "/interrupt":
                self.server.ranges.append(self.headers.get("Range"))
                self.wfile.write(self.server.live)
                if len(self.server.ranges) == 1:
                    return  # Drop a live connection with no declared length.
                self.server.reopened.set()
            while True:
                self.wfile.write(self.server.live if self.path == "/interrupt" else self.server.tone)
                time.sleep(3)
        except OSError:
            pass  # The player closed the stream.


with TemporaryDirectory() as work, ThreadingHTTPServer(("127.0.0.1", 0), Live) as server:
    tone = Path(work, "reference.mp3")
    subprocess.run([sys.argv[2], "-loglevel", "error", "-f", "lavfi", "-i",
                    "sine=frequency=440:duration=5", "-ac", "2", "-b:a", "192k", tone], check=True)
    server.tone = tone.read_bytes()
    live = Path(work, "live.mp3")
    subprocess.run([sys.argv[2], "-loglevel", "error", "-i", tone, "-c", "copy",
                    "-write_xing", "0", live], check=True)
    server.live = live.read_bytes()
    server.ranges = []
    server.reopened = Event()
    server.requested = Event()
    server.ready = Event()
    Thread(target=server.serve_forever, daemon=True).start()
    player = subprocess.Popen([sys.argv[1]], env={
        **os.environ, "XDG_CONFIG_HOME": work, "XDG_DATA_HOME": work
    })
    try:
        wait_for(lambda: get("CanSeek"))
        bus("call", "OpenUri", "s", tone.as_uri())
        wait_for(lambda: int(get("Position").split()[-1]) > 0)
        assert get("MinimumRate") == "d 0.5" and get("MaximumRate") == "d 2"
        bus("set-property", "Rate", "d", "1.5")
        assert get("Rate") == "d 1.5"
        bus("set-property", "Rate", "d", "3")
        assert get("Rate") == "d 1.5"
        bus("set-property", "Rate", "d", "0")
        assert get("PlaybackStatus") == 's "Paused"' and get("Rate") == "d 1.5"
        bus("call", "Play")
        bus("call", "OpenUri", "s", f"http://127.0.0.1:{server.server_port}/live")
        # MPRIS has no Loading status. Clients must hold the clock until progress.
        assert server.requested.wait(5)
        assert get("PlaybackStatus") == 's "Paused"'
        assert get("MinimumRate") == get("MaximumRate") == get("Rate") == "d 1"
        bus("set-property", "Rate", "d", "2")
        assert get("Rate") == "d 1"
        server.ready.set()
        wait_for(lambda: "/live" in get("Metadata") and int(get("Position").split()[-1]) > 3100000)
        assert get("PlaybackStatus") == 's "Playing"'
        assert get("CanSeek") == "b false"
        assert get("CanGoPrevious") == "b true"
        bus("call", "Previous")
        wait_for(lambda: "reference.mp3" in get("Metadata") and get("PlaybackStatus") == 's "Playing"')
        assert get("Rate") == "d 1.5"
        bus("call", "OpenUri", "s", f"http://127.0.0.1:{server.server_port}/interrupt")
        wait_for(lambda: "/interrupt" in get("Metadata") and int(get("Position").split()[-1]) > 500000)
        assert get("CanSeek") == "b false"
        assert server.reopened.wait(10)
        wait_for(lambda: get("PlaybackStatus") == 's "Playing"' and int(get("Position").split()[-1]) > 200000)
        assert get("CanSeek") == "b false"
        assert len(server.ranges) == 2 and all(r in (None, "bytes=0-") for r in server.ranges)
        bus("call", "Stop")
        assert get("PlaybackStatus") == 's "Stopped"'
    finally:
        server.ready.set()
        player.terminate()
        player.wait(timeout=5)
