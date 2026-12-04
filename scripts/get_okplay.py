#!/usr/bin/env python3
"""Download the pinned okplay.dll (Oldkid.net Online Play) and put it beside rr95.exe.

okplay is not part of rr95: rr95 loads okplay.dll at run time when Options > Online Play is Enhanced
(docs/ONLINE_PLAY.md). This fetches the release named below from okplay's GitHub releases, checks its SHA-256
and copies it next to build/<config>/bin/rr95.exe. A newer okplay.dll can always replace it by hand.
"""

import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parent.parent
OKPLAY_VERSION = "v0.8.9"   # okplay release (okplay.dll 0.3.17: game API v1)
OKPLAY_URL = f"https://github.com/Patrick-Working/okplay/releases/download/{OKPLAY_VERSION}/okplay.dll"
OKPLAY_SHA256 = "6b3fa253f27149321a745aa9e6816236754019c43c8c49d94506e016c821f837"


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def fetch(url=OKPLAY_URL, expected=OKPLAY_SHA256):
    """The verified okplay.dll in .tools/downloads (downloaded once)."""
    downloads = ROOT / ".tools" / "downloads"
    downloads.mkdir(parents=True, exist_ok=True)
    cached = downloads / f"okplay-{OKPLAY_VERSION}.dll"
    if cached.exists() and digest(cached) == expected:
        print(f"Verified cached okplay.dll {OKPLAY_VERSION}", flush=True)
        return cached
    part = cached.with_name(cached.name + ".part")
    print(f"Downloading okplay.dll {OKPLAY_VERSION}", flush=True)
    subprocess.run(["curl", "--fail", "--location", "--retry", "3", "--output", str(part), url], check=True)
    if digest(part) != expected:
        part.unlink()
        raise RuntimeError("SHA-256 mismatch for okplay.dll; not installed")
    part.replace(cached)
    return cached


def install(config="Release", url=OKPLAY_URL):
    dll = fetch(url)
    bin_dir = ROOT / "build" / config.lower() / "bin"
    if not (bin_dir / "rr95.exe").is_file():
        raise RuntimeError(f"no rr95.exe in {bin_dir}: build first (python scripts/build.py --config {config})")
    shutil.copyfile(dll, bin_dir / "okplay.dll")
    print(f"okplay.dll {OKPLAY_VERSION} -> {bin_dir / 'okplay.dll'}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--config", choices=["Debug", "Release"], default="Release")
    parser.add_argument("--url", default=OKPLAY_URL, help="another copy of the same okplay.dll (checked the same way)")
    args = parser.parse_args()
    install(args.config, args.url)


if __name__ == "__main__":
    main()
