"""Real OS/SDK loading, post-load initialization and rollback (KI-011)."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import uuid

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def verify(args):
    folder = args.output.resolve() / uuid.uuid4().hex
    folder.mkdir(parents=True)
    rows = []

    def run(command):
        row = {"command": [str(item) for item in command]}
        rows.append(row)
        try:
            result = subprocess.run(row["command"], cwd=folder,
                                    env=dict(os.environ, WIO_ROOT=str(ROOT)), capture_output=True,
                                    text=True, encoding="utf-8", errors="replace", timeout=180)
            row.update(exitCode=result.returncode, stdout=result.stdout, stderr=result.stderr)
            if result.returncode:
                raise RuntimeError(str(row))
        except subprocess.TimeoutExpired:
            row["timeout"] = True
            raise
        finally:
            (folder / "results.json").write_text(json.dumps({"processes": rows}, indent=2) + "\n")

    host = folder / ("host.exe" if os.name == "nt" else "host")
    links = ["-lws2_32", "-lshell32", "-Wa,-mbig-obj"] if os.name == "nt" else ["-pthread"]
    if sys.platform.startswith("linux"):
        links += ["-ldl"]
    run([args.cxx, "-std=c++20", "-O2", HERE / "host.cpp", f"-I{ROOT / 'sdk/include'}", *links, "-o", host])
    shutil.copyfile(HERE / "probe.h", folder / "probe.h")
    source_text = (HERE / "lifecycle.wio").read_text(encoding="utf-8")
    suffix = ".dll" if os.name == "nt" else ".dylib" if sys.platform == "darwin" else ".so"
    for mode in ("success", "failure"):
        source = folder / f"{mode}.wio"
        source.write_text(source_text + ("\n[Native, CppName(module_globals_probe::Fail)]\n"
                                        "fn Fail() -> i32;\nlet failed: i32 = Fail();\n"
                                        if mode == "failure" else ""), encoding="utf-8")
        library = folder / (mode + suffix)
        run([args.wio.resolve(), source, "--target", "shared", "--output", library,
             "--include-dir", folder])
        run([host, library, mode])
    print("KI-011 OS metadata-only load, classic/canonical SDK leases, threaded init/drop and rollback passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wio", type=Path, required=True)
    parser.add_argument("--cxx", required=True)
    parser.add_argument("--output", type=Path, required=True)
    verify(parser.parse_args())
