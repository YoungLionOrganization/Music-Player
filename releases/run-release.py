#!/usr/bin/env python3
"""Dispatch and monitor the existing guarded release workflows as a maintainer."""
import argparse
import json
from pathlib import Path
import subprocess
import time

REPO = "YoungLionOrganization/Music-Player"
ROOT = Path(__file__).resolve().parent


def gh(*args):
    return subprocess.check_output(["gh", *args], text=True).strip()


def runs(workflow, branch, sha, event, actor=None):
    args = ["run", "list", "--repo", REPO, "--workflow", workflow,
            "--branch", branch, "--commit", sha, "--event", event,
            "--limit", "100", "--json", "databaseId,status,conclusion"]
    if actor:
        args += ["--user", actor]
    return json.loads(gh(*args))


def head(branch):
    return gh("api", f"repos/{REPO}/git/ref/heads/{branch}", "--jq", ".object.sha")


def require_head(branch, sha):
    if head(branch) != sha:
        raise RuntimeError("Release branch advanced; update your checkout and start again.")


def watch(run_id):
    print(f"Monitoring https://github.com/{REPO}/actions/runs/{run_id}", flush=True)
    subprocess.run(["gh", "run", "watch", str(run_id), "--repo", REPO,
                    "--exit-status", "--interval", "15"], check=True)


def dispatch(workflow, branch, sha, actor, fields=()):
    require_head(branch, sha)
    existing = {r["databaseId"] for r in runs(workflow, branch, sha, "workflow_dispatch", actor)}
    args = ["workflow", "run", workflow, "--repo", REPO, "--ref", branch]
    for field in fields:
        args += ["-f", field]
    subprocess.run(["gh", *args], check=True)
    for _ in range(60):
        new = [r for r in runs(workflow, branch, sha, "workflow_dispatch", actor)
               if r["databaseId"] not in existing]
        if len(new) > 1:
            raise RuntimeError("Multiple matching runs appeared; inspect Actions before continuing.")
        if new:
            return new[0]["databaseId"]
        time.sleep(5)
    raise RuntimeError("Dispatched workflow not found; inspect Actions before retrying.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--publish", action="store_true",
                        help="Publish after successful build and validation; otherwise only validate.")
    parser.add_argument("--build-run-id", type=int,
                        help="Reuse an existing build run; server-side preflight verifies its provenance.")
    args = parser.parse_args()
    meta = json.loads((ROOT / "release.json").read_text())
    branch, tag = meta["branch"], meta["tag"]
    sha = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "HEAD"],
                                  text=True).strip()
    actor = gh("api", "user", "--jq", ".login")
    if actor.casefold() not in {name.casefold() for name in meta["publishers"]}:
        raise RuntimeError(f"Publisher is not authorized: {actor}")
    require_head(branch, sha)
    ci = runs("ci.yml", branch, sha, "push")
    if not ci:
        raise RuntimeError("No push CI run exists for the exact candidate commit.")
    watch(ci[0]["databaseId"])
    require_head(branch, sha)
    build = args.build_run_id or dispatch("build-artifacts.yml", branch, sha, actor)
    watch(build)
    validate = dispatch("publish-release.yml", branch, sha, actor,
                        (f"build_run_id={build}", "mode=validate"))
    watch(validate)
    if not args.publish:
        print(f"Validated {tag} with build run {build}; no release was published.")
        return
    publish = dispatch("publish-release.yml", branch, sha, actor,
                       (f"build_run_id={build}", "mode=publish"))
    try:
        watch(publish)
    except subprocess.CalledProcessError:
        print("Publication or distribution failed. Check the run and release before retrying.")
        raise
    release = json.loads(gh("release", "view", tag, "--repo", REPO,
                            "--json", "isDraft,isPrerelease,tagName,url"))
    if release["isDraft"] or release["tagName"] != tag or release["isPrerelease"] != meta["prerelease"]:
        raise RuntimeError("GitHub release state does not match the expected published release.")
    print(release["url"])
    print("Workflow succeeded; verify individual external store acceptance separately.")


if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, subprocess.CalledProcessError, OSError, ValueError) as error:
        raise SystemExit(f"Release stopped: {error}")
