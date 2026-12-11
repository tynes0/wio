"""Byte-preserving console qualification; VM is the development default."""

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
        result = subprocess.run([str(value) for value in command], cwd=args.root,
                                env=environment, capture_output=True, timeout=240)
        if result.returncode:
            raise RuntimeError(f"{command}: exit {result.returncode}\n{result.stdout!r}\n{result.stderr!r}")
        return result

    suffix = ".exe" if os.name == "nt" else ""
    extension = ".dll" if os.name == "nt" else (
        ".dylib" if os.uname().sysname == "Darwin" else ".so")
    newline = b"\r\n" if os.name == "nt" else b"\n"
    for name, expected_error in (("console_line_endings", b""),
                                 ("console_redirected_bytes", b"error" + newline + b"raw\n")):
        source = args.root / "tests/parity" / (name + ".wio")
        if args.backend == "vm":
            output = args.work / (name + ".wiob")
            run([args.wio, source, "--emit-bytecode", "--bytecode-output", output])
            result = run([args.wio.parent / ("wio-vm" + suffix), output, "--native-library",
                          args.wio.parent / ("wio-std-native" + extension)])
        else:
            output = args.work / (name + suffix)
            run([args.wio, source, "--output", output])
            result = run([output])
        expected_output = b"line" + newline + b"raw\n"
        if (result.stdout, result.stderr) != (expected_output, expected_error):
            raise AssertionError(f"{name}: stdout={result.stdout!r}, stderr={result.stderr!r}; "
                                 f"expected {(expected_output, expected_error)!r}")
        print(f"{name}: {args.backend} exact stdout/stderr passed")


if __name__ == "__main__":
    main()
