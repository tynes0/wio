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
        "tuple_short_pack",
        "tuple_short_repro",
        "nullable_flow",
        "nullable_fields",
        "nullable_compound_repro",
        "nullable_field_repro",
        "object_return_chain",
        "field_receiver_lifetime",
        "borrowed_capture",
        "callable_cleanup",
        "recoverable_cancellation",
        "recoverable_cancellation_repro",
        "array_patterns",
        "array_pattern_repro",
        "array_pattern_cleanup",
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
            f"exit={result.returncode}: {arguments}\n{result.stdout.decode(errors='replace')}\n"
            f"{result.stderr.decode(errors='replace')}"
        )
    return result.stdout


with tempfile.TemporaryDirectory(prefix="parity-", dir=options.scratch.resolve()) as directory:
    work = Path(directory)
    reproducer = {
        "nullable_compound_repro": "nullable-compound-callable.wio",
        "nullable_field_repro": "nullable-field.wio",
        "object_return_chain": "object-return-chain-cleanup.wio",
        "tuple_short_repro": "tuple-short-pack.wio",
        "recoverable_cancellation_repro": "recoverable-cancellation.wio",
        "array_pattern_repro": "array-pattern.wio",
    }.get(options.fixture)
    source = (root / "docs/reference/known-issues" / reproducer if reproducer
              else root / "tests/parity" / (options.fixture + ".wio"))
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
