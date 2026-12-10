"""Headless lifecycle and forward-signature regressions on both backends."""

import argparse
import os
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wio", type=Path, required=True)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    args = parser.parse_args()
    args.work.mkdir(parents=True, exist_ok=True)
    environment = {**os.environ, "WIO_ROOT": str(args.root)}

    def run(command):
        result = subprocess.run([str(value) for value in command], cwd=args.root,
                                env=environment, capture_output=True, text=True, timeout=180)
        if result.returncode:
            raise RuntimeError(f"Command failed ({result.returncode}): {command}\n"
                               f"{result.stdout}\n{result.stderr}")
        return result.stdout, result.stderr

    suffix = ".exe" if os.name == "nt" else ""
    provider_name = "wio-std-native.dll" if os.name == "nt" else (
        "wio-std-native.dylib" if os.uname().sysname == "Darwin" else "wio-std-native.so")
    provider = args.wio.parent / provider_name
    cases = {
        "declaration_forward_signatures": "",
        "application_imported_systems": "app-start pulse-start pulse-start system-updated pulse-close pulse-close app-close",
        "application_forward_system": "forward-system-ok",
    }
    for name, expected in cases.items():
        source = args.root / "tests" / (name + ".wio")
        native = args.work / (name + suffix)
        bytecode = args.work / (name + ".wiob")
        run([args.wio, source, "--output", native])
        native_output = run([native])
        run([args.wio, source, "--emit-bytecode", "--bytecode-output", bytecode])
        vm_output = run([args.wio.parent / ("wio-vm" + suffix), bytecode,
                         "--native-library", provider, "--instruction-limit", "1000000"])
        if native_output != vm_output or native_output[0] != expected or native_output[1]:
            raise AssertionError(f"{name}: expected={expected!r}; native={native_output!r}; VM={vm_output!r}")
        print(f"{name}: native/VM output and exit-code parity passed")


if __name__ == "__main__":
    main()
