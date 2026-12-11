"""Qualify the source-package reference data install without compiling Wio."""

import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--build", required=True, type=Path)
parser.add_argument("--root", required=True, type=Path)
parser.add_argument("--scratch", required=True, type=Path)
parser.add_argument("--cmake", default="cmake")
args = parser.parse_args()
args.scratch.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix="package-data-", dir=args.scratch) as directory:
    prefix = Path(directory).resolve()
    subprocess.run([args.cmake, "--install", str(args.build.resolve()), "--config", "Release",
                    "--component", "WioPackageExamples", "--prefix", str(prefix)], check=True)
    relative = Path("docs/reference/projects/source-packages")
    expected = ["app/wio.makewio", "app/wio/main.wio", "geometry/wio.makewio",
                "geometry/wio/Geometry.wio", "geometry/wio/Core.wio"]
    installed = {file.relative_to(prefix / relative).as_posix() for file in (prefix / relative).rglob("*")
                 if file.is_file()}
    assert installed == set(expected), (installed, expected)
    for name in expected:
        source = args.root / relative / name
        destination = prefix / relative / name
        assert hashlib.sha256(source.read_bytes()).digest() == hashlib.sha256(destination.read_bytes()).digest(), name
    print("Source-package example install: 5 source/manifest files, exact bytes; no compiler build")
