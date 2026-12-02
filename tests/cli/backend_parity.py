"""Run the same Wio fixture natively and through the real bytecode/native bridge."""

import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("--wio", type=Path, required=True)
parser.add_argument("--runner", type=Path, required=True)
parser.add_argument("--root", type=Path, required=True)
parser.add_argument("--scratch", type=Path, required=True)
parser.add_argument(
    "--fixture",
    choices=(
        "component_values",
        "application_delta",
        "movement",
        "hash",
        "numeric_fit",
        "owned_resources",
        "owned_globals",
        "array_get",
        "tuple_make",
        "tuple_cleanup",
    ),
    required=True,
)
options = parser.parse_args()
root = options.root.resolve()
environment = os.environ.copy()
environment["WIO_ROOT"] = str(root)
options.scratch.mkdir(parents=True, exist_ok=True)


def run(arguments):
    result = subprocess.run(list(map(str, arguments)), env=environment, cwd=root, capture_output=True, timeout=180)
    if result.returncode:
        raise RuntimeError(
            f"{arguments}\n{result.stdout.decode(errors='replace')}\n" f"{result.stderr.decode(errors='replace')}"
        )
    return result.stdout


with tempfile.TemporaryDirectory(prefix="parity-", dir=options.scratch.resolve()) as directory:
    work = Path(directory)
    source = root / "tests/parity" / (options.fixture + ".wio")
    executable = work / ("probe.exe" if os.name == "nt" else "probe")
    library = work / ("bridge.dll" if os.name == "nt" else "bridge.dylib" if sys.platform == "darwin" else "bridge.so")
    bytecode = work / "probe.wiob"
    common = [options.wio.resolve(), source, "--include-dir", root / "tests/native", "--backend-arg", "-O2"]
    run([*common, "--target", "exe", "--output", executable])
    native = run([executable])
    run([*common, "--target", "shared", "--output", library, "--native-bridge-only", "--bytecode-sidecar", bytecode])
    vm = run([options.runner.resolve(), bytecode, "--native-library", library, "--instruction-limit", "20000000"])
    if native != vm:
        raise AssertionError(f"Native/VM output mismatch: {native!r} != {vm!r}")
    print(native.decode("utf-8").strip())
