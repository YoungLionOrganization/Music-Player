"""Publish verified GitHub download links and signed native repositories."""

import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from release import api, command, inspect_asset, load_metadata, require


def download(tag, directory, expected):
    repository = os.environ["GITHUB_REPOSITORY"]
    endpoint = f"repos/{repository}"
    local_sha = command("git", "rev-parse", "HEAD").strip()
    require(api(f"{endpoint}/commits/{tag}")["sha"] == local_sha,
            "Release tag differs from the checked-out commit")
    published = api(f"{endpoint}/releases/tags/{tag}")
    require(not published["draft"] and published["published_at"], "Release is not published")
    pages = api(f"{endpoint}/releases/{published['id']}/assets?per_page=100", "--paginate", "--slurp")
    assets = [asset for page in pages for asset in page]
    require(len(assets) == len(expected) and {asset["name"] for asset in assets} == expected,
            "Published asset set differs from the release allowlist")
    require(all(asset["state"] == "uploaded" and re.fullmatch(r"sha256:[0-9a-f]{64}", asset.get("digest") or "")
                for asset in assets), "Published asset checksums are unavailable")
    directory.mkdir(parents=True)
    command("gh", "release", "download", tag, "--repo", repository, "--pattern", "*", "--dir", str(directory))
    require({path.name for path in directory.iterdir()} == expected, "Downloaded asset set differs from the allowlist")
    for asset in assets:
        local = inspect_asset(directory / asset["name"])
        require(local["size"] == asset["size"] and "sha256:" + local["sha256"] == asset["digest"],
                f"Release asset failed verification: {asset['name']}")


class Bucket:
    def __init__(self):
        self.endpoint = os.environ["R2_ENDPOINT"]
        self.name = os.environ["R2_BUCKET_NAME"]
        require(re.fullmatch(r"https://[0-9a-f]{32}(?:\.[a-z]+)?\.r2\.cloudflarestorage\.com", self.endpoint),
                "R2_ENDPOINT must be a Cloudflare R2 account endpoint")
        require(self.name and os.environ.get("AWS_ACCESS_KEY_ID") and os.environ.get("AWS_SECRET_ACCESS_KEY"),
                "R2 bucket and credentials must be configured")

    def request(self, operation, key, *args, allow_error=None):
        result = subprocess.run(
            ["aws", "s3api", operation, "--endpoint-url", self.endpoint, "--bucket", self.name,
             "--key", key, "--output", "json", *args],
            text=True, capture_output=True, check=False,
        )
        if result.returncode:
            if allow_error and re.search(allow_error, result.stderr):
                return None
            raise ValueError(f"R2 {operation} failed for {key}: {result.stderr.strip()}")
        return json.loads(result.stdout or "{}")

    def put(self, path, key, metadata, *args):
        return self.request("put-object", key, "--body", str(path), "--if-none-match", "*",
                            "--metadata", json.dumps(metadata), *args,
                            allow_error=r"\((?:412|PreconditionFailed)\)")

    def upload(self, path, key):
        info = inspect_asset(path)
        properties = {"sha256": info["sha256"]}
        if self.put(path, key, properties) is not None:
            return
        current = self.request("head-object", key)
        require(current["ContentLength"] == info["size"] and current.get("Metadata", {}) == properties,
                f"Immutable R2 object differs: {key}")


def publish(tag, assets, native, metadata, expected):
    require({path.name for path in assets.iterdir()} == expected, "Assets differ from the release allowlist")
    require(native.is_dir() and {path.name for path in native.iterdir()} == {"apt", "rpm"},
            "Expected signed APT and RPM repositories")
    run = os.environ["GITHUB_RUN_ID"]
    attempt = os.environ["GITHUB_RUN_ATTEMPT"]
    require(run.isdecimal() and attempt.isdecimal(), "GitHub run and attempt must be numeric")
    public = os.environ["PACKAGE_REPOSITORY_URL"].rstrip("/")
    require(re.fullmatch(r"https://[a-zA-Z0-9.-]+(?:/[a-zA-Z0-9._/-]*)?", public),
            "PACKAGE_REPOSITORY_URL must be an HTTPS URL")
    bucket = Bucket()
    prefix = f"{metadata['name']}/releases/{tag}"
    marker = f"{prefix}/distribution.json"
    commit = command("git", "rev-parse", "HEAD").strip()
    existing = bucket.request("head-object", marker, allow_error=r"\((?:404|NotFound|NoSuchKey)\)")
    if existing is not None:
        require(existing.get("Metadata", {}).get("release-commit") == commit,
                "Existing distribution marker belongs to a different commit")
        print(f"Distribution index: {public}/{marker}")
        return

    # A new signing attempt produces fresh signatures. Link only a complete snapshot.
    snapshot = f"{prefix}/native/{run}-{attempt}"
    repository = os.environ["GITHUB_REPOSITORY"]
    require(repository == "YoungLionOrganization/Music-Player"
            and not api(f"repos/{repository}")["private"], "Expected public Music Player repository")
    release = api(f"repos/{repository}/releases/tags/{tag}")
    require(not release["draft"] and not release["prerelease"] and release["published_at"],
            "Expected published stable release")
    pages = api(f"repos/{repository}/releases/{release['id']}/assets?per_page=100", "--paginate", "--slurp")
    remote = {item["name"]: item for page in pages for item in page}
    require(set(remote) == expected, "Published asset set differs from allowlist")
    for filename in sorted(expected):
        info = inspect_asset(assets / filename)
        item = remote[filename]
        require(item["state"] == "uploaded" and item["size"] == info["size"]
                and item.get("digest") == "sha256:" + info["sha256"]
                and item["browser_download_url"] == f"https://github.com/{repository}/releases/download/{tag}/{filename}",
                f"GitHub asset not verified: {filename}")
    for path in sorted(native.rglob("*")):
        if path.is_dir() and not path.is_symlink():
            continue
        bucket.upload(path, f"{snapshot}/{path.relative_to(native).as_posix()}")

    index = {
        "tag": tag,
        "release_commit": commit,
        "downloads": f"https://github.com/{repository}/releases/download/{tag}/",
        "download_provider": "github",
        "apt": f"{public}/{snapshot}/apt/",
        "rpm": f"{public}/{snapshot}/rpm/",
    }
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "distribution.json"
        path.write_text(json.dumps(index, indent=2) + "\n", encoding="utf-8")
        info = inspect_asset(path)
        identity = {"sha256": info["sha256"], "release-commit": commit, "download-provider": "github"}
        if bucket.put(path, marker, identity, "--content-type", "application/json") is None:
            current = bucket.request("head-object", marker)
            require(current.get("Metadata", {}).get("release-commit") == commit,
                    "Existing distribution marker belongs to a different commit")
    print(f"Distribution index: {public}/{marker}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("operation", choices=("download", "publish"))
    parser.add_argument("tag")
    parser.add_argument("assets", type=Path)
    parser.add_argument("--native", type=Path)
    args = parser.parse_args()
    metadata, _, expected = load_metadata()
    require(args.tag == metadata["tag"], "Release tag differs from checked-out metadata")
    if args.operation == "download":
        download(args.tag, args.assets, expected)
    else:
        require(args.native, "Signed native package directory is required")
        publish(args.tag, args.assets, args.native, metadata, expected)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as error:
        sys.exit(f"Distribution blocked: {error}")
