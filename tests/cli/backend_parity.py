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
        "bound_methods",
        "bound_method_repro",
        "task_members",
        "task_member_repro",
        "recoverable_cancellation",
        "recoverable_cancellation_repro",
        "array_patterns",
        "array_pattern_repro",
        "array_pattern_cleanup",
        "attribute_pipeline_repro",
        "attribute_around_pipeline",
        "attribute_around_result",
        "attribute_around_skip",
        "attribute_behavioral_pipeline",
        "attribute_behavioral_ordering",
        "attribute_behavioral_async_result",
        "attribute_typed_receiver_pre",
        "behavior_lifecycle",
        "behavior_async_suspend",
        "behavior_failure",
        "behavior_async_failure",
        "behavior_skip_cleanup",
        "behavior_async_cancel",
        "behavior_post_failure",
        "behavior_pre_failure",
    ),
    required=True,
)
options = parser.parse_args()
root = options.root.resolve()
environment = os.environ.copy()
environment["WIO_ROOT"] = str(root)
options.scratch.mkdir(parents=True, exist_ok=True)


def run(arguments, expected_failure=False):
    result = subprocess.run(list(map(str, arguments)), env=environment, cwd=root, capture_output=True, timeout=180)
    if expected_failure:
        if result.returncode != 1 or b"pipeline-intentional-failure" not in result.stdout + result.stderr:
            raise AssertionError(f"Expected intentional pipeline failure: {result.returncode}: "
                                 f"{result.stdout!r} {result.stderr!r}")
        expected = [b"body-entered", b"body-owner-drop", b"finally-failure", b"processor-drop"]
        if options.fixture == "behavior_pre_failure":
            expected = [b"pre-entered", b"finally-failure", b"processor-drop", b"body-owner-drop"]
        trace = [line for line in result.stdout.splitlines()
                 if line and b"pipeline-intentional-failure" not in line]
        if trace != expected:
            raise AssertionError(f"Exceptional cleanup order differs: {result.stdout!r}")
        return b"\n".join(trace)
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
        "attribute_pipeline_repro": "attribute-pipeline.wio",
        "bound_method_repro": "bound-method-value.wio",
        "task_member_repro": "task-member-status.wio",
    }.get(options.fixture)
    source = (root / "docs/reference/known-issues" / reproducer if reproducer
              else root / "tests" / (options.fixture + "_run.wio") if options.fixture.startswith("attribute_")
              else root / "tests/parity" / (options.fixture + ".wio"))
    executable = work / ("probe.exe" if os.name == "nt" else "probe")
    library = work / ("bridge.dll" if os.name == "nt" else "bridge.dylib" if sys.platform == "darwin" else "bridge.so")
    bytecode = work / "probe.wiob"
    common = [options.wio.resolve(), source, "--include-dir", root / "tests/native", "--backend-arg", "-O2"]
    run([*common, "--target", "exe", "--output", executable])
    expected_failure = options.fixture in (
        "behavior_failure", "behavior_async_failure", "behavior_post_failure", "behavior_pre_failure")
    native = run([executable], expected_failure)
    run([*common, "--target", "shared", "--output", library, "--native-bridge-only", "--bytecode-sidecar", bytecode])
    vm = run([options.runner.resolve(), bytecode, "--native-library", library, "--instruction-limit", "20000000"],
             expected_failure)
    if native != vm:
        raise AssertionError(f"Native/VM output mismatch: {native!r} != {vm!r}")
    print(native.decode("utf-8").strip())
