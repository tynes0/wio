"""Run the compiler regressions discovered while qualifying WioWindow.

VM is the development default; native is an explicit final acceptance mode.
"""

import argparse
import os
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wio", type=Path, required=True)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--backend", choices=("vm", "native"), default="vm")
    args = parser.parse_args()
    args.work.mkdir(parents=True, exist_ok=True)
    environment = {**os.environ, "WIO_ROOT": str(args.root)}

    def run(command):
        completed = subprocess.run([str(value) for value in command], cwd=args.root,
                                   env=environment, capture_output=True, timeout=180)
        if completed.returncode:
            raise RuntimeError(f"Command failed ({completed.returncode}): {command}\n"
                               f"{completed.stdout!r}\n{completed.stderr!r}")
        return completed

    suffix = ".exe" if os.name == "nt" else ""
    extension = ".dll" if os.name == "nt" else (
        ".dylib" if os.uname().sysname == "Darwin" else ".so")
    for name in ("result_call_prefix_precedence", "result_factory_cleanup"):
        source = args.root / "tests" / (name + ".wio")
        if args.backend == "vm":
            output = args.work / (name + ".wiob")
            run([args.wio, source, "--emit-bytecode", "--bytecode-output", output])
            result = run([args.wio.parent / ("wio-vm" + suffix), output,
                          "--native-library", args.wio.parent / ("wio-std-native" + extension),
                          "--instruction-limit", "1000000"])
        else:
            output = args.work / (name + suffix)
            run([args.wio, source, "--output", output])
            result = run([output])
        if result.stdout or result.stderr:
            raise AssertionError(f"{name}: unexpected output: {result.stdout!r}, {result.stderr!r}")
        print(f"{name}: {args.backend} passed")


if __name__ == "__main__":
    main()
