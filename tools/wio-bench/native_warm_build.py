"""Repeatable compiler warm-path diagnostic, not a language runtime benchmark.

Header mode edits only an owned fixture. Pacman mode reads existing sources and
runs --check without opening a window. Every emitted private cohort is executed
before its TemporaryDirectory is cleaned. Raw reports belong in ignored build
output, not the repository's source history.
"""

import argparse
import ctypes
import json
import os
from pathlib import Path
import statistics
import subprocess
import tempfile
import threading
import time


def peak_sampler(process, done, result):
    if os.name == "nt":
        from ctypes import wintypes

        class Counters(ctypes.Structure):
            _fields_ = [("cb", wintypes.DWORD), ("faults", wintypes.DWORD)] + [
                (name, ctypes.c_size_t)
                for name in (
                    "peak",
                    "working",
                    "pagedPeak",
                    "paged",
                    "nonpagedPeak",
                    "nonpaged",
                    "pagefile",
                    "pagefilePeak",
                )
            ]

        query = ctypes.WinDLL("psapi", use_last_error=True).GetProcessMemoryInfo
        query.argtypes = [wintypes.HANDLE, ctypes.POINTER(Counters), wintypes.DWORD]
        query.restype = wintypes.BOOL
        while not done.is_set():
            counters = Counters()
            counters.cb = ctypes.sizeof(counters)
            if query(wintypes.HANDLE(int(process._handle)), ctypes.byref(counters), counters.cb):
                result[0] = max(result[0] or 0, counters.peak)
            done.wait(0.01)
    elif Path("/proc").is_dir():
        while not done.is_set():
            try:
                for line in Path(f"/proc/{process.pid}/status").read_text().splitlines():
                    if line.startswith("VmHWM:"):
                        result[0] = max(result[0] or 0, int(line.split()[1]) * 1024)
            except (FileNotFoundError, ProcessLookupError):
                pass
            done.wait(0.01)


def measure(command, cwd, environment):
    done = threading.Event()
    peak = [None]
    start = time.perf_counter()
    with subprocess.Popen(
        command,
        cwd=cwd,
        env=environment,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        encoding="utf-8",
        errors="replace",
    ) as process:
        watcher = threading.Thread(target=peak_sampler, args=(process, done, peak), daemon=True)
        watcher.start()
        try:
            stdout, stderr = process.communicate(timeout=180)
        except subprocess.TimeoutExpired:
            process.kill()
            process.communicate()
            raise
        finally:
            done.set()
            watcher.join()
        elapsed = time.perf_counter() - start
        if process.returncode:
            raise RuntimeError(stdout + stderr)
    return elapsed, peak[0]


def scenario(options, name):
    environment = os.environ.copy()
    environment["WIO_ROOT"] = str(options.root)
    with tempfile.TemporaryDirectory(prefix=f"warm-{name}-", dir=options.scratch) as temporary:
        directory = Path(temporary).resolve()
        assert directory.is_relative_to(options.scratch)
        if name == "header":
            project = directory / "project"
            project.mkdir()
            (project / "fixture.h").write_text(
                "#pragma once\ninline int NativeAnswer(int n) { return n + 1; }\n", encoding="utf-8"
            )
            entry = project / "main.wio"
            native_arguments = ["--include-dir", str(project)]
            stem = "header"
        else:
            if os.name != "nt":
                raise RuntimeError("The maintained Pacman fixture currently supplies Windows raylib link arguments")
            project = options.project
            entry = project / "wio/main.wio"
            native_arguments = [
                "--module-dir",
                "wio",
                "--include-dir",
                "native/include",
                "--include-dir",
                "../atlas_desk/native/include",
                "--link-dir",
                "../atlas_desk/native/lib",
                "--link-lib",
                "raylib",
                "--link-lib",
                "opengl32",
                "--link-lib",
                "gdi32",
                "--link-lib",
                "winmm",
            ]
            stem = "pacman_starter"
        extension = ".dll" if os.name == "nt" else ".dylib" if os.uname().sysname == "Darwin" else ".so"
        output = directory / (stem + ".vm-native" + extension)
        report_path = Path(str(output) + ".dependencies.json")
        command = [
            str(options.wio),
            str(entry),
            "--target",
            "shared",
            "--output",
            str(output),
            *native_arguments,
            "--backend-arg=-O2",
            "--native-bridge-only",
            "--bytecode-sidecar",
            str(directory / "module.wiob"),
            "--native-requirements-output",
            str(output) + ".requirements.json",
            "--native-dependencies-output",
            str(report_path),
            "--native-adapter-cache",
            str(output) + ".cache",
        ]
        samples = []
        for index in range(options.samples + 1):
            expected = index % 2 if name == "header" else 0
            if name == "header":
                entry.write_text(
                    f"""using cpp::header("fixture.h");
[Native, CppName(NativeAnswer)] fn NativeAnswer(n: i32) -> i32;
fn Entry() -> i32 {{ return NativeAnswer(41) == 42 ? {expected} : 9; }}
""",
                    encoding="utf-8",
                )
            cohort = directory / f"cohort-{index}"
            trace = directory / f"trace-{index}.json"
            wall, peak = measure(
                command + ["--native-cohort-output", str(cohort), "--profile-compiler", str(trace)],
                project,
                environment,
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
            timings = {}
            for event in json.loads(trace.read_text(encoding="utf-8"))["traceEvents"]:
                if event["name"].startswith("Native.") or event["name"] in ("Compiler.Total", "Backend.NativeCompiler"):
                    timings[event["name"]] = timings.get(event["name"], 0) + event["dur"] / 1000
            receipt = (cohort / "receipt-v1").read_text(encoding="utf-8").splitlines()
            producer, bytecode = map(json.loads, receipt[1:])
            arguments = [str(options.runner), bytecode, "--native-library", producer]
            if name == "pacman":
                arguments.extend(["--", "--check"])
            result = subprocess.run(
                arguments,
                cwd=project,
                env=environment,
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=30,
            )
            if result.returncode != expected or (name == "pacman" and "pacman-scene-ok" not in result.stdout):
                raise RuntimeError(result.stdout + result.stderr)
            sample = dict(
                index=index,
                priming=index == 0,
                wallSeconds=wall,
                compilerPeakRssBytes=peak,
                cacheStatus=report["cacheStatus"],
                work=report["buildWork"],
                milliseconds=timings,
                incompleteReasons=report["incompleteReasons"],
                librarySearch=report.get("librarySearch"),
            )
            samples.append(sample)
            print(json.dumps(dict(label=options.label, case=name, **sample)), flush=True)
        warm = samples[1:]
        if any(value["cacheStatus"] != "hit" for value in warm):
            raise RuntimeError("Warm performance samples require a classified cache hit; inspect the recorded reasons")
        times = [sample["wallSeconds"] for sample in warm]
        peaks = [sample["compilerPeakRssBytes"] for sample in warm if sample["compilerPeakRssBytes"] is not None]
        return dict(
            case=name,
            samples=samples,
            medianSeconds=statistics.median(times),
            minSeconds=min(times),
            maxSeconds=max(times),
            stdevSeconds=statistics.stdev(times) if len(times) > 1 else 0,
            medianCompilerPeakRssBytes=statistics.median(peaks) if peaks else None,
        )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wio", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, required=True)
    parser.add_argument("--project", type=Path, default=Path(__file__).resolve().parents[2] / "examples/pacman_starter")
    parser.add_argument("--case", choices=("header", "pacman", "all"), default="all")
    parser.add_argument("--samples", type=int, default=7)
    parser.add_argument("--label", required=True)
    parser.add_argument("--output", type=Path, required=True)
    options = parser.parse_args()
    if options.samples < 2:
        parser.error("--samples must be at least 2")
    for name in ("wio", "runner", "root", "scratch", "project", "output"):
        setattr(options, name, getattr(options, name).resolve())
    options.scratch.mkdir(parents=True, exist_ok=True)
    result = dict(
        label=options.label,
        compiler=str(options.wio),
        root=str(options.root),
        note="Compiler-process peak RSS excludes child tools. Trace scopes overlap. Priming is excluded.",
        cases=[scenario(options, name) for name in (["header", "pacman"] if options.case == "all" else [options.case])],
    )
    options.output.parent.mkdir(parents=True, exist_ok=True)
    options.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(
        json.dumps(result | {"cases": [{k: v for k, v in case.items() if k != "samples"} for case in result["cases"]]}),
        flush=True,
    )


if __name__ == "__main__":
    main()
