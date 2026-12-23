"""MP-01 desktop helper. Run from the extracted MP01 directory."""
import datetime as dt
import hashlib
from pathlib import Path
import re
import subprocess as sp
import sys

P = "xyz.younglion.musicplayer"
REV = "bcfa5665203273d5f26b4b762ad9574fc4162dc5"
OUT = Path("evidence")
TONES = sorted(Path("tones").glob("MP01-*.mp3"))

def adb(*args, data=None):
    return sp.check_output(["adb", *args], input=data).decode("utf8", "replace").strip()

def shell(*args):
    return adb("shell", *args)

def private(name, data):
    adb("shell", "-T", "run-as", P, "dd", "of=files/"+name, data=data)
    if shell("run-as", P, "sha256sum", "files/"+name).split()[0] != hashlib.sha256(data).hexdigest():
        raise SystemExit("Private fixture did not verify: " + name)

def stamp():
    return dt.datetime.now(dt.timezone.utc).isoformat(timespec="milliseconds")

def launch():
    print(shell("am","start","-W","-n",P+"/.MusicPlayerActivity"))

def capture(name, apk):
    if not re.fullmatch("[A-Za-z0-9_-]{1,48}",name):
        raise SystemExit("Use a short case ID, no personal data.")
    apkhash = hashlib.sha256(Path(apk).read_bytes()).hexdigest()
    paths = shell("pm","path",P).splitlines()
    if not paths or not paths[0].startswith("package:"):
        raise SystemExit("Cannot identify installed APK.")
    base = paths[0][8:]
    if not re.fullmatch(r"[/A-Za-z0-9+=._~-]+",base):
        raise SystemExit("Unexpected package path.")
    try:
        installed = shell("sha256sum",base).split()[0]
    except (sp.CalledProcessError, IndexError):
        installed = "unverified"
    if installed not in ("unverified",apkhash):
        raise SystemExit("Installed APK differs from the supplied file. Check the build.")
    path = OUT/name
    path.mkdir(parents=True, exist_ok=False)
    with (path/"device.txt").open("w",encoding="utf8") as f:
        print("Start UTC",stamp(),"Expected source",REV,"Supplied APK SHA256",apkhash,
              "Installed base SHA256",installed,sep="\n",file=f)
        for prop in ["ro.product.model","ro.build.version.release","ro.build.version.sdk","ro.product.cpu.abi"]:
            print(prop, shell("getprop",prop),file=f)
        for line in shell("dumpsys","package",P).splitlines():
            if line.strip().startswith(("versionName=","versionCode=")): print(line.strip(),file=f)
    proc = sp.Popen(["adb","logcat","-v","threadtime","-T","1"],stdout=sp.PIPE,
                    text=True,encoding="utf8",errors="replace")
    count = 0
    print("Capturing",name,"until Ctrl+C. Perform the test now.",flush=True)
    try:
        with (path/"trace.txt").open("w",encoding="utf8") as f:
            for line in proc.stdout:
                # Save only fixed structured events, never the full Android log.
                m = re.search(r"MP01TRACE\s*:?\s*((?:play|pause|stop|next|previous|seek|error|state|status|handoff|first-pcm|first-position|prepare-auto|prepare-manual|fallbackTransition) ms \d+ .*? frames \d+|(?:focus-request|focus-result|focus-change|focus-release|resources) token=[0-9]+[ a-zA-Z0-9=-]*|late-append|promotion-failed)",line)
                if m:
                    item=stamp()+" "+line[:18].strip()+" "+m.group(1)
                    print(item,flush=True)
                    print(item,file=f,flush=True)
                    count+=1
    except KeyboardInterrupt:
        pass
    finally:
        if proc.poll() is None: proc.terminate()
        proc.wait()
        print("Events saved:",count)
        if not count: print("No diagnostic events. Do not count this as a traced pass.")

def main():
    args=sys.argv[1:]
    if not args or args[0] not in ("tones","capture","cold","seed","repair","mark","hash"):
        raise SystemExit("See README.md for commands.")
    cmd=args[0]
    if cmd=="hash":
        print(hashlib.sha256(Path(args[1]).read_bytes()).hexdigest())
        return
    if adb("get-state")!="device": raise SystemExit("Authorize a single device first.")
    if cmd=="capture": capture(args[1],args[2])
    elif cmd=="cold":
        shell("am","force-stop",P)
        launch()
    elif cmd=="tones":
        dest="/sdcard/Music/MP01"
        if len(TONES)!=3: raise SystemExit("Missing control tones.")
        shell("mkdir","-p",dest)
        for t in TONES:
            target=dest+"/"+t.name
            if shell("if [ -e "+target+" ]; then echo exists; fi")=="exists":
                if shell("sha256sum",target).split()[0]!=hashlib.sha256(t.read_bytes()).hexdigest():
                    raise SystemExit("Different file at "+target+"; refusing overwrite.")
            else: adb("push",str(t),target)
            shell("am","broadcast","-a","android.intent.action.MEDIA_SCANNER_SCAN_FILE","-d","file://"+target)
        print("Check Music/MP01 in Files. Allow Android time to index.")
    elif cmd=="seed":
        mode=args[1]
        if mode not in ("normal","missing","append") or len(TONES)!=3: raise SystemExit("Check mode and tones.")
        shell("run-as",P,"mkdir","-p","files")
        if mode=="missing" and shell("run-as",P,"ls","files").splitlines().count("MP01-unavailable.mp3"):
            raise SystemExit("Repair file exists. Run missing before repair. No files removed.")
        for t in TONES: private(t.name,t.read_bytes())
        private("mp01-seed",mode.encode())
        print("Seed prepared. Run cold with a saved empty test queue.")
    elif cmd=="repair":
        private("MP01-unavailable.mp3",Path("tones/MP01-B-660.mp3").read_bytes())
    elif cmd=="mark":
        if not re.fullmatch("[A-Za-z0-9_-]{1,48}",args[1]): raise SystemExit("Invalid case ID")
        with (OUT/args[1]/"markers.txt").open("a",encoding="utf8") as f:
            print(stamp()," ".join(args[2:]),file=f)

if __name__=="__main__":
    main()
