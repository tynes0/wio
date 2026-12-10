#!/usr/bin/env python3
"""Evidence-based workspace cleanup: audit -> dry-run plan -> explicit apply.

Tracked files, Git metadata, benchmark history, primary dependencies and active
build products are protected. Untracked is not a deletion criterion. No tree
is recursively removed, and directory reparse points are never followed.
"""

from __future__ import annotations

import argparse
import collections
import ctypes
import datetime as dt
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time
import xml.etree.ElementTree as ET
import zipfile


REPARSE = 0x400
CORE_TARGETS = {
    "wio_app", "wio_compiler", "wio_vm", "wio_vm_runner", "wio_bytecode_core",
    "wio_runtime_host", "wio_runtime_backend", "wio_selfhost_cli", "wio_bench",
    "wio_playground", "dtlog", "argonaut", "coco", "frenum",
}
COMPILED = {".exe", ".dll", ".lib", ".a", ".so", ".dylib", ".pdb", ".ilk", ".obj", ".o", ".exp", ".idb", ".pch", ".gch", ".ipdb", ".iobj"}
INTERMEDIATE = {".obj", ".o", ".pdb", ".ilk", ".idb", ".pch", ".gch", ".ipdb", ".iobj"}


def sha256(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def key(path: Path) -> str:
    return os.path.normcase(os.path.abspath(path))


def inside(path: Path, parent: Path) -> bool:
    try:
        return os.path.commonpath([key(path), key(parent)]) == key(parent)
    except ValueError:
        return False


def checked_path(root: Path, relative: str) -> Path:
    path = root / relative
    if Path(relative).is_absolute() or not inside(path, root) or key(path) == key(root):
        raise ValueError(f"Unsafe target: {relative}")
    if ".git" in {p.lower() for p in path.relative_to(root).parts}:
        raise ValueError(f"Git metadata is never a cleanup target: {relative}")
    if not inside(path.resolve(), root):
        raise ValueError(f"Resolved target escapes workspace: {relative}")
    current = path
    while current != root:
        info = current.lstat()
        if current.is_symlink() or getattr(info, "st_file_attributes", 0) & REPARSE:
            raise ValueError(f"Reparse point in target path: {relative}")
        current = current.parent
    return path


def generated_scope(relative: str) -> bool:
    return relative.split("/", 1)[0] in {"build", "artifacts", ".wio-build", ".wio-qualification"}


def prefix_match(relative: str, prefixes: dict | set) -> str | None:
    current = relative.lower()
    while current:
        if current in prefixes:
            return current
        current = current.rpartition("/")[0]
    return None


def benchmark_path(relative: str) -> bool:
    return any(re.search(r"bench|mandelbrot|measurement|^n0[1-9](?:-|$)|native-cost|attribution|^std-builders|^managed-string|^string-fast-paths", part, re.I)
               for part in relative.split("/"))


def benchmark_bundles(root: Path, inventory: list[dict]) -> set[str]:
    prefixes = set()
    for record in inventory:
        relative = record["path"]
        if not generated_scope(relative) or Path(relative).name not in {"manifest.json", "results.json", "summary.json"}:
            continue
        parent = relative.rpartition("/")[0]
        if "/" not in parent:
            continue
        with (root / relative).open("rb") as stream:
            header = stream.read(65536)
        if re.search(rb'"(?:repetitions|warmups|samples|median|elapsedNanoseconds|nanoseconds)"', header):
            prefixes.add(parent.lower())
    return prefixes


def fixed_keep(relative: str) -> bool:
    parts = relative.lower().split("/")
    return (
        ".git" in parts or "node_modules" in parts or "_deps" in parts
        or parts[0] in {"libs", "docs", "examples", "playground", ".idea", ".vscode"}
        or relative.startswith("cli/vendor/") or "artifacts/workspace-cleanup" in relative
        or any(re.fullmatch(r"packages(?:-[^/]+)?-final", p) for p in parts)
        or benchmark_path(relative)
    )


def tracked_paths(root: Path, repos: list[dict]) -> set[str]:
    result = set()
    for repo in repos:
        repo_root = Path(repo["root"])
        for name in git(repo_root, "ls-files", "-z").decode("utf-8", "surrogateescape").split("\0"):
            if name:
                result.add(key(repo_root / name))
    return result


def retired_builds(root: Path, names) -> set[str]:
    result = set()
    for name in names:
        path = checked_path(root, name)
        if not generated_scope(name) or not (path / "CMakeCache.txt").is_file():
            raise ValueError(f"Retired build requires a generated CMake build directory: {name}")
        source = Path(cache_info(path / "CMakeCache.txt").get("CMAKE_HOME_DIRECTORY", ""))
        if not inside(source, root) or not (source / "CMakeLists.txt").is_file():
            raise ValueError(f"Retired build source is not a surviving workspace project: {name}")
        result.add(key(path))
    return result


def cmake_products(root: Path, inventory: list[dict], summary: dict, retired=None) -> tuple[dict, list, set, list]:
    """Use generated build declarations, not binary extensions, as provenance."""
    caches = []
    for cache in summary["cmake_caches"]:
        home = Path(cache.get("CMAKE_HOME_DIRECTORY", ""))
        if (home / "CMakeLists.txt").is_file() and inside(home, root):
            build = (root / cache["path"]).parent
            if build != root:
                caches.append(build)
    products, intermediates, core, core_dirs = {}, [], set(), []
    for record in inventory:
        path = root / record["path"]
        if path.suffix != ".vcxproj" or not any(inside(path, b) for b in caches):
            continue
        if fixed_keep(record["path"]):
            continue
        try:
            tree = ET.parse(path)
        except (ET.ParseError, OSError):
            continue
        props = collections.defaultdict(dict)
        for node in tree.iter():
            tag = node.tag.rpartition("}")[2]
            if tag in {"OutDir", "TargetName", "TargetExt", "IntDir"} and node.text:
                props[node.attrib.get("Condition", "")][tag] = node.text
        for values in props.values():
            if not {"OutDir", "TargetName", "TargetExt"} <= values.keys():
                continue
            if any("$(" in v for v in values.values()):
                continue
            output = Path(values["OutDir"]) / (values["TargetName"] + values["TargetExt"])
            if not inside(output, root):
                continue
            owner = max((build for build in caches if inside(path, build)), key=lambda build: len(build.parts))
            is_core = path.stem in CORE_TARGETS and key(owner) not in (retired or set())
            for ext in {values["TargetExt"], ".pdb", ".ilk", ".exp", ".lib", ".idb"}:
                artifact = output.with_suffix(ext)
                products[key(artifact)] = {"kind": "cmake-product", "producer": record["path"]}
                if is_core:
                    core.add(key(artifact))
            if "IntDir" in values:
                intermediate = path.parent / values["IntDir"]
                intermediates.append((intermediate, record["path"]))
                if is_core:
                    core_dirs.append(intermediate)
    # Makefile generators enumerate owned outputs in generated clean manifests.
    # Parse only the literal remove list; never execute CMake or interpret code.
    for record in inventory:
        path = root / record["path"]
        if path.name != "cmake_clean.cmake" or fixed_keep(record["path"]):
            continue
        owners = [build for build in caches if inside(path, build)]
        if not owners or not path.parent.name.endswith(".dir"):
            continue
        owner = max(owners, key=lambda build: len(build.parts))
        directory = path.parent.parent.parent
        manifest = path.read_text(encoding="utf-8", errors="strict")
        remove = re.search(r'file\(REMOVE_RECURSE\s+(.*?)\n\)', manifest, re.DOTALL)
        if not remove:
            continue
        for value in re.findall(r'^\s*"([^"\r\n]+)"\s*$', remove[1], re.MULTILINE):
            if "$" in value or ";" in value:
                continue
            output = Path(os.path.abspath(directory / value))
            if not inside(output, owner) or output.suffix.lower() not in COMPILED:
                continue
            products[key(output)] = {"kind": "cmake-product", "producer": record["path"]}
            if key(owner) not in (retired or set()) and owner == root / "build/current":
                core.add(key(output))
    # Ninja build statements explicitly enumerate their own generated outputs.
    for record in inventory:
        path = root / record["path"]
        if path.name != "build.ninja" or not any(inside(path, b) for b in caches) or fixed_keep(record["path"]):
            continue
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            if not line.startswith("build "):
                continue
            match = re.match(r"build (.+?)(?<!\$): (\S+)", line)
            if not match or not re.match(r"(?:CXX|C)_.*(?:COMPILER|LINKER)|STATIC_LIBRARY_LINKER", match[2]):
                continue
            tokens = re.findall(r"(?:\$[ $:]|[^\s])+", match[1])
            for token in tokens:
                if token == "|":
                    continue
                value = token.replace("$ ", " ").replace("$:", ":").replace("$$", "$")
                output = path.parent / value
                if inside(output, root):
                    products[key(output)] = {"kind": "cmake-product", "producer": record["path"]}
    return products, intermediates, core, core_dirs


def digest_plan(plan: dict) -> str:
    return hashlib.sha256(json.dumps({k: v for k, v in plan.items() if k != "digest"},
                                    sort_keys=True, ensure_ascii=True).encode()).hexdigest()


def make_plan(root: Path, before: Path, destination: Path, archive_copies: bool, age_hours: float,
              retired_names=()) -> dict:
    summary = json.loads((before / "summary.json").read_text(encoding="utf-8"))
    inventory = json.loads((before / "inventory.json").read_text(encoding="utf-8"))
    if key(Path(summary["root"])) != key(root) or summary["errors"]:
        raise ValueError("Inventory root mismatch or unreadable paths; refuse an incomplete cleanup plan")
    tracked = tracked_paths(root, summary["repositories"])
    retired = retired_builds(root, retired_names)
    products, intermediate_dirs, core, core_dirs = cmake_products(root, inventory, summary, retired)
    evidence_prefixes = benchmark_bundles(root, inventory)
    core_prefixes = {os.path.relpath(p, root).replace("\\", "/").lower() for p in core_dirs}
    intermediate_prefixes = {os.path.relpath(d, root).replace("\\", "/").lower(): p for d, p in intermediate_dirs}
    by_path = {r["path"]: r for r in inventory}
    # Keep installed primary build libraries and portable product executables.
    for record in inventory:
        name = Path(record["path"]).name.lower()
        if name in {"wio.exe", "wio-vm.exe", "wio-selfhost.exe", "wio-bench.exe", "libwio_runtime.a"}:
            if re.match(r"^build/(?:[^/]+/build/)?(?:app/(?:Debug|Release)/|runtime/backend/|tools/wio-bench/)", record["path"]):
                core.add(key(root / record["path"]))
    package_roots = set()
    installed_roots = set()
    for record in inventory:
        relative = record["path"]
        if not generated_scope(relative):
            continue
        if relative.endswith("/bin/wio.exe"):
            package = (root / relative).parent.parent
            if (package / "std").is_dir() and (package / "runtime").is_dir():
                package_roots.add(package)
        if relative.endswith("/lib/cmake/WioVmRuntime/WioVmRuntimeConfig.cmake"):
            installed_roots.add((root / relative).parents[3])
    package_prefixes = {p.relative_to(root).as_posix().lower(): p for p in package_roots}
    installed_prefixes = {p.relative_to(root).as_posix().lower() for p in installed_roots}
    retained = {r["path"]: r for r in inventory if key(root / r["path"]) in core}
    reference_bins = collections.defaultdict(list)
    for relative, record in retained.items():
        reference_bins[(Path(relative).name.lower(), record["bytes"])].append(relative)
    archives = {}
    zip_index = collections.defaultdict(list)
    for record in inventory:
        if not record["path"].lower().endswith(".zip") or fixed_keep(record["path"]) and "packages-019-final" not in record["path"]:
            continue
        if benchmark_path(record["path"]):
            continue
        try:
            archive = zipfile.ZipFile(root / record["path"])
            archives[record["path"]] = archive
            for entry in archive.infolist():
                parts = entry.filename.replace("\\", "/").split("/")
                if len(parts) > 1 and parts[0].startswith("wio-") and not entry.is_dir() and not entry.flag_bits & 1:
                    zip_index[("/".join(parts[1:]), entry.file_size)].append((record["path"], entry.filename))
        except (OSError, zipfile.BadZipFile):
            continue
    hash_cache, zip_hashes, archive_hashes = {}, {}, {}
    def file_hash(relative: str) -> str:
        if relative not in hash_cache:
            hash_cache[relative] = sha256(root / relative)
        return hash_cache[relative]
    entries, kept, uncertain = [], collections.Counter(), []
    cutoff = time.time_ns() - int(age_hours * 3600 * 1e9)
    # Explicit CTest input declarations prove the default adjacent Wio outputs.
    registered_sources = set()
    for record in inventory:
        if Path(record["path"]).name == "CTestTestfile.cmake":
            for match in re.finditer(r"-DWIO_SOURCE=([^\"\n;]+\.wio)", (root / record["path"]).read_text(errors="replace")):
                source = Path(match[1])
                if inside(source, root) and key(source) in tracked:
                    registered_sources.add(key(source))
    protected_fingerprints = {}
    for absolute in tracked:
        path = Path(absolute)
        if path.is_file():
            protected_fingerprints[path.relative_to(root).as_posix()] = sha256(path)
    try:
        for number, record in enumerate(inventory, 1):
            if number % 5000 == 0:
                print(f"Reviewed {number}/{len(inventory)} paths; {len(entries)} proven outputs", file=sys.stderr, flush=True)
            relative = record["path"]
            path = root / relative
            if key(path) in tracked:
                kept["git-tracked"] += record["bytes"]
                continue
            if fixed_keep(relative) or key(path) in core or prefix_match(relative, core_prefixes) or prefix_match(relative, evidence_prefixes):
                kept["source-dependency-benchmark-or-active-build"] += record["bytes"]
                continue
            if record["links"] != 1 or record["mtime_ns"] > cutoff:
                kept["hardlink-or-recent"] += record["bytes"]
                continue
            proof = None
            package_key = prefix_match(relative, package_prefixes)
            package = package_prefixes.get(package_key)
            if archive_copies and package:
                inner = path.relative_to(package).as_posix()
                for archive_name, member in zip_index.get((inner, record["bytes"]), []):
                    cache_key = (archive_name, member)
                    if cache_key not in zip_hashes:
                        with archives[archive_name].open(member) as stream:
                            zip_hashes[cache_key] = hashlib.file_digest(stream, "sha256").hexdigest()
                    if file_hash(relative) == zip_hashes[cache_key]:
                        archive_hashes.setdefault(archive_name, file_hash(archive_name))
                        proof = {"kind": "archive-copy", "archive": archive_name, "member": member,
                                 "archive_sha256": archive_hashes[archive_name], "package_root": str(package.relative_to(root))}
                        break
            if proof is None and path.suffix.lower() in COMPILED:
                if key(path) in products:
                    proof = products[key(path)]
                elif generated_scope(relative):
                    intermediate_key = prefix_match(relative, intermediate_prefixes)
                    producer = intermediate_prefixes.get(intermediate_key) if path.suffix.lower() in INTERMEDIATE else None
                    if producer:
                        proof = {"kind": "cmake-intermediate", "producer": producer}
                    elif prefix_match(relative, installed_prefixes):
                        for reference in reference_bins.get((path.name.lower(), record["bytes"]), []):
                            if file_hash(relative) == file_hash(reference):
                                proof = {"kind": "installed-binary-copy", "reference": reference}
                                break
                elif relative.startswith("tests/") and path.suffix.lower() == ".exe" and key(path.with_suffix(".wio")) in registered_sources:
                    proof = {"kind": "wio-test-output", "source": path.with_suffix(".wio").relative_to(root).as_posix()}
            if proof is None and path.suffix == ".pyc" and "__pycache__" in path.parts:
                source = path.parent.parent / (path.name.split(".")[0] + ".py")
                if source.is_file():
                    proof = {"kind": "python-cache", "source": source.relative_to(root).as_posix()}
            if proof:
                if "producer" in proof:
                    proof["producer_sha256"] = file_hash(proof["producer"])
                entries.append({**record, "sha256": file_hash(relative), "proof": proof})
            elif path.suffix.lower() in COMPILED or relative.endswith(".wio.cpp"):
                uncertain.append({"path": relative, "bytes": record["bytes"]})
        plan = {
            "schema": 1, "root": str(root), "created_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
            "policy": {"archive_copies_approved": archive_copies, "minimum_age_hours": age_hours,
                       "retired_builds": list(retired_names)},
            "retained_core": sorted(core),
            "retained_core_dirs": sorted(core_prefixes),
            "retained_evidence_dirs": sorted(evidence_prefixes),
            "before": summary["totals"], "repositories": [{"root": r["root"], "head": r["head"]} for r in summary["repositories"]],
            "protected_sha256": protected_fingerprints, "entries": entries,
            "totals": {"files": len(entries), "bytes": sum(e["bytes"] for e in entries), "allocated": sum(e["allocated"] for e in entries)},
            "by_reason": dict(collections.Counter({kind: sum(e["bytes"] for e in entries if e["proof"]["kind"] == kind)
                                                    for kind in {e["proof"]["kind"] for e in entries}})),
            "preserved_bytes": dict(kept), "uncertain": sorted(uncertain, key=lambda r: r["bytes"], reverse=True),
        }
        plan["digest"] = digest_plan(plan)
        write_json(destination, plan)
        print(json.dumps({k: plan[k] for k in ("digest", "totals", "by_reason", "preserved_bytes")}, indent=2))
        return plan
    finally:
        for archive in archives.values():
            archive.close()


def apply_plan(root: Path, plan_file: Path, confirm: str | None, yes: bool) -> dict:
    plan = json.loads(plan_file.read_text(encoding="utf-8"))
    if key(root) != key(Path(plan["root"])) or digest_plan(plan) != plan["digest"]:
        raise ValueError("Plan root/digest mismatch")
    if not yes:
        print(json.dumps({"dry_run": True, "digest": plan["digest"], "totals": plan["totals"]}, indent=2))
        return {"dry_run": True}
    if confirm != plan["digest"]:
        raise ValueError("Apply requires the exact reviewed --confirm digest and --yes")
    tracked = tracked_paths(root, plan["repositories"])
    for repo in plan["repositories"]:
        if git(Path(repo["root"]), "rev-parse", "HEAD").decode().strip() != repo["head"]:
            raise ValueError("Repository HEAD changed after review")
    verified_proofs = set()
    candidate_paths = {e["path"] for e in plan["entries"]}
    # Validate the complete allowlist before deleting the first file.
    for entry in plan["entries"]:
        path = checked_path(root, entry["path"])
        if (key(path) in tracked or fixed_keep(entry["path"]) or key(path) in plan.get("retained_core", [])
                or prefix_match(entry["path"], set(plan.get("retained_core_dirs", [])))
                or prefix_match(entry["path"], set(plan.get("retained_evidence_dirs", [])))):
            raise ValueError(f"Protected target in plan: {entry['path']}")
        proof = entry["proof"]
        if proof["kind"] not in {"archive-copy", "python-cache"} and path.suffix.lower() not in COMPILED:
            raise ValueError(f"Not a compiled artifact: {entry['path']}")
        if proof["kind"] == "archive-copy":
            reference, expected = proof["archive"], proof["archive_sha256"]
            if not plan["policy"]["archive_copies_approved"] or not generated_scope(entry["path"]):
                raise ValueError("Archive-copy deletion was not approved")
            package = checked_path(root, proof["package_root"])
            if not inside(path, package) or not (package / "bin/wio.exe").is_file() or not (package / "std").is_dir():
                raise ValueError("Archive-copy target is not inside a recognized staged distribution")
        elif proof["kind"] == "python-cache":
            if path.suffix != ".pyc" or path.parent.name != "__pycache__":
                raise ValueError("Not a Python cache")
            reference, expected = proof["source"], None
        elif "producer" in proof:
            if not generated_scope(entry["path"]):
                raise ValueError("Compiled output is outside generated build areas")
            reference, expected = proof["producer"], proof["producer_sha256"]
        elif "reference" in proof:
            reference, expected = proof["reference"], entry["sha256"]
            if reference in candidate_paths:
                raise ValueError("A retained reference is also scheduled for deletion")
        elif "source" in proof:
            if proof["kind"] != "wio-test-output" or not entry["path"].startswith("tests/") or path.with_suffix(".wio") != root / proof["source"]:
                raise ValueError("Not an adjacent registered Wio test output")
            reference, expected = proof["source"], None
        else:
            raise ValueError("Unknown deletion proof")
        if reference not in verified_proofs:
            retained = checked_path(root, reference)
            if not retained.is_file() or expected and sha256(retained) != expected:
                raise ValueError(f"Retained regeneration evidence changed: {reference}")
            verified_proofs.add(reference)
    for relative, expected in plan["protected_sha256"].items():
        if sha256(root / relative) != expected:
            raise ValueError(f"Protected source changed after review: {relative}")
    result = {"deleted_files": 0, "deleted_bytes": 0, "deleted_allocated": 0, "skipped": []}
    journal = plan_file.with_suffix(".deleted.jsonl")
    with journal.open("a", encoding="utf-8") as log:
        for entry in plan["entries"]:
            try:
                path = checked_path(root, entry["path"])
                info = path.stat()
                if (info.st_size, info.st_mtime_ns, info.st_ino, info.st_nlink) != (entry["bytes"], entry["mtime_ns"], entry["inode"], 1):
                    result["skipped"].append({"path": entry["path"], "reason": "metadata changed"})
                    continue
                if sha256(path) != entry["sha256"]:
                    result["skipped"].append({"path": entry["path"], "reason": "content changed"})
                    continue
                path.unlink()  # Exact reviewed files only. Never recursive deletion.
                log.write(json.dumps({"path": entry["path"], "sha256": entry["sha256"], "proof": entry["proof"]}, ensure_ascii=True) + "\n")
                result["deleted_files"] += 1
                result["deleted_bytes"] += entry["bytes"]
                result["deleted_allocated"] += entry["allocated"]
            except (OSError, ValueError) as error:
                result["skipped"].append({"path": entry["path"], "reason": str(error)})
    for relative, expected in plan["protected_sha256"].items():
        if sha256(root / relative) != expected:
            raise ValueError(f"Protected source changed during cleanup: {relative}")
    result["protected_sources_verified"] = len(plan["protected_sha256"])
    write_json(plan_file.with_suffix(".result.json"), result)
    print(json.dumps(result, indent=2, ensure_ascii=True))
    return result


def review_plan(root: Path, plan_path: Path, inventory_dir: Path, only_prefixes=()) -> None:
    """Only tighten a previously computed plan; never add deletion candidates."""
    plan = json.loads(plan_path.read_text(encoding="utf-8"))
    if key(root) != key(Path(plan["root"])) or digest_plan(plan) != plan["digest"]:
        raise ValueError("Untrusted plan")
    prefixes = []
    for value in only_prefixes:
        relative = Path(value).as_posix().rstrip("/")
        if not generated_scope(relative) or "." in Path(relative).parts or ".." in Path(relative).parts:
            raise ValueError("Review prefixes must be explicit generated workspace directories")
        checked_path(root, relative)
        prefixes.append(relative + "/")
    inventory = json.loads((inventory_dir / "inventory.json").read_text(encoding="utf-8"))
    summary = json.loads((inventory_dir / "summary.json").read_text(encoding="utf-8"))
    retired = retired_builds(root, plan["policy"].get("retired_builds", []))
    _, _, core, core_dirs = cmake_products(root, inventory, summary, retired)
    evidence = benchmark_bundles(root, inventory)
    plan["retained_core"] = sorted(core)
    plan["retained_core_dirs"] = sorted(os.path.relpath(p, root).replace("\\", "/").lower() for p in core_dirs)
    plan["retained_evidence_dirs"] = sorted(evidence)
    old = plan["entries"]
    plan["entries"] = [e for e in old if (not prefixes or any(e["path"].startswith(p) for p in prefixes))
                       and not fixed_keep(e["path"]) and key(root / e["path"]) not in core
                       and not prefix_match(e["path"], set(plan["retained_core_dirs"]))
                       and not prefix_match(e["path"], evidence)]
    plan["additional_protected_files"] = len(old) - len(plan["entries"])
    plan["review_only_prefixes"] = prefixes
    plan["totals"] = {"files": len(plan["entries"]), "bytes": sum(e["bytes"] for e in plan["entries"]),
                      "allocated": sum(e["allocated"] for e in plan["entries"])}
    plan["by_reason"] = {reason: sum(e["bytes"] for e in plan["entries"] if e["proof"]["kind"] == reason)
                         for reason in {e["proof"]["kind"] for e in plan["entries"]}}
    plan["digest"] = digest_plan(plan)
    output = plan_path.with_name(plan_path.stem + ".reviewed.json")
    write_json(output, plan)
    print(json.dumps({"reviewed_plan": str(output), "digest": plan["digest"], "totals": plan["totals"],
                      "additional_protected_files": plan["additional_protected_files"], "by_reason": plan["by_reason"]}, indent=2))


def prune_empty(root: Path, plan_path: Path, confirmation: str | None, yes: bool) -> None:
    plan = json.loads(plan_path.read_text(encoding="utf-8"))
    if key(root) != key(Path(plan["root"])) or digest_plan(plan) != plan["digest"]:
        raise ValueError("Plan root/digest mismatch")
    allowed = {e["path"] for e in plan["entries"]}
    parents = set()
    with plan_path.with_suffix(".deleted.jsonl").open(encoding="utf-8") as journal:
        for line in journal:
            relative = json.loads(line)["path"]
            if relative not in allowed:
                raise ValueError("Journal path is not in the reviewed deletion plan")
            current = Path(relative).parent
            while len(current.parts) > 1:
                name = current.as_posix()
                if generated_scope(name) or current.name == "__pycache__":
                    parents.add(name)
                current = current.parent
    if not yes:
        print(json.dumps({"dry_run": True, "possible_empty_parents": len(parents)}))
        return
    if confirmation != plan["digest"]:
        raise ValueError("Exact reviewed --confirm digest is required")
    removed = []
    for relative in sorted(parents, key=lambda p: p.count("/"), reverse=True):
        if fixed_keep(relative) or prefix_match(relative, set(plan.get("retained_core_dirs", []))):
            continue
        try:
            path = checked_path(root, relative)
            path.rmdir()  # Fails if anything remains. Never recursive removal.
            removed.append(relative)
        except (OSError, ValueError):
            pass
    write_json(plan_path.with_suffix(".empty-dirs.json"), removed)
    print(json.dumps({"removed_empty_generated_directories": len(removed)}))


def render_report(root: Path, before_dir: Path, after_dir: Path, plan_path: Path) -> None:
    before = json.loads((before_dir / "summary.json").read_text(encoding="utf-8"))
    after = json.loads((after_dir / "summary.json").read_text(encoding="utf-8"))
    plan = json.loads(plan_path.read_text(encoding="utf-8"))
    result = json.loads(plan_path.with_suffix(".result.json").read_text(encoding="utf-8"))
    def gib(value):
        return f"{value / 1024 ** 3:.3f}"
    def table(headers, rows):
        return ["| " + " | ".join(headers) + " |", "| " + " | ".join("---" for _ in headers) + " |"] + [
            "| " + " | ".join(str(v).replace("|", "\\|") for v in row) + " |" for row in rows]
    lines = ["# Wio workspace disk audit and cleanup", "", f"Workspace: `{root}`", "",
             "Sizes use GiB (1,073,741,824 bytes). Allocation is measured from file allocation metadata, "
             "deduplicated by file identity. Reparse points are not followed. The audit's own ignored evidence "
             "directory is excluded consistently from both scans; filesystem/MFT metadata is not included.", "",
             "## Before and after", ""]
    lines += table(["Metric", "Before", "After", "Reduction"], [
        ["Logical file data (GiB)", gib(before["totals"]["bytes"]), gib(after["totals"]["bytes"]), gib(before["totals"]["bytes"] - after["totals"]["bytes"])],
        ["Allocated file data (GiB)", gib(before["totals"]["unique_allocated"]), gib(after["totals"]["unique_allocated"]), gib(before["totals"]["unique_allocated"] - after["totals"]["unique_allocated"])],
        ["Files", before["totals"]["files"], after["totals"]["files"], before["totals"]["files"] - after["totals"]["files"]],
    ])
    lines += ["", "## Applied artifact cleanup", "", f"Deleted {result['deleted_files']:,} exact reviewed paths; "
              f"{gib(result['deleted_allocated'])} GiB allocated. Skipped {len(result['skipped'])} changed/locked paths. "
              f"Verified {result['protected_sources_verified']:,} tracked working files unchanged by SHA-256 before/after this pass.", ""]
    lines += table(["Reviewed category", "Logical GiB"], [[k, gib(v)] for k, v in plan["by_reason"].items()])
    lines += ["", "Archive-backed copies were removed only after SHA-256 comparison to a retained ZIP member. "
              "ZIPs/installers and protected final packages are retained. Other outputs have CMake/CTest declarations "
              "or a surviving Python source. No recursive deletion or Git cleanup/rewrite was performed.", "",
              "## Top 30 directories before cleanup", "", "Hierarchical directory totals overlap; do not add these rows together.", ""]
    lines += table(["Directory", "Logical GiB", "Files"], [[r["path"], gib(r["bytes"]), r["files"]] for r in before["top_directories"]])
    lines += ["", "## Top 30 file types before cleanup", ""]
    after_types = {r["type"]: r for r in after["types"]}
    lines += table(["Type", "Before GiB", "After GiB", "Before count"], [
        [r["type"], gib(r["bytes"]), gib(after_types.get(r["type"], {}).get("bytes", 0)), r["files"]]
        for r in before["types"][:30]])
    lines += ["", "## Top 30 individual files before cleanup", ""]
    lines += table(["File", "Logical GiB", "Still present"], [
        [r["path"], gib(r["bytes"]), (root / r["path"]).exists()] for r in before["largest_files"]])
    lines += ["", "## Largest directories after cleanup", ""]
    lines += table(["Directory", "Logical GiB", "Files"], [[r["path"], gib(r["bytes"]), r["files"]] for r in after["top_directories"]])
    lines += ["", "## Protected / uncertain data", "",
              "- All canonical source/dependency files, original dirty edits, nested worktrees and Git metadata.",
              "- CMake caches, solution/project/configuration files and primary compiler/runtime/VM build products.",
              "- Frozen benchmark directories, manifests, samples, logs, sources and historical binaries.",
              "- Unmatched binaries, scratch source files, generated C++ without sufficient regeneration evidence.",
              f"- {len(before['links_not_followed'])} reparse points/junctions, including external editor dependency links.",
              "", "Largest unresolved artifacts retained (not automatically approved for deletion):", ""]
    remaining = [r for r in plan["uncertain"] if (root / r["path"]).exists()]
    lines += table(["Retained path", "Logical GiB"], [[r["path"], gib(r["bytes"])] for r in remaining[:20]])
    lines += ["", "## Historical evidence JSON", "",
              "The separately owner-approved docs/evidence JSON cleanup uses a verified ignored ZIP backup. "
              "It changes only historical data and citation links, not build/runtime inputs. The exact archive, "
              "SHA-256s, original Git revision and document edits are in `evidence-final/evidence-plan.json` "
              "(or the compressed cleanup audit archive). Existing raw-data ZIPs and benchmark source/verifier files remain.",
              "", "## Lifecycle findings and prevention", "",
              "1. Several CMake test fixtures create new random scratch roots per execution and keep installed SDKs, "
              "linked images and debug/link caches; retained successful runs multiply disk usage.",
              "2. Packaging keeps expanded staging trees as well as ZIPs/installers. Repeated qualification adds "
              "further installed/package copies, often including the complete portable GNU toolchain.",
              "3. Benchmark preparation deliberately keeps frozen inputs and executable identities for reuse; "
              "these are history, not ordinary disposable cache, and were protected.",
              "4. Real Git worktrees live under build/. A recursive build-directory cleanup would destroy working "
              "sources and editor dependency junctions; it is not a valid lifecycle policy here.",
              "5. Gitignore prevents indexing, not accumulation. Use the new audit/plan/review/apply tool after "
              "build/test processes finish; default retention is 24 hours. Weekly maintenance can use 168 hours.",
              "6. Keep one final distribution expanded, preserve release archives, and prune older expanded copies "
              "only with retained-archive verification. Keep raw snapshots in ignored artifacts/evidence, with "
              "compact Markdown summaries/versioned archives for publication.",
              "", "The artifact cleanup itself does not edit compiler/runtime/SDK/VM source, branches or Git history. "
              "Separate release/workspace migration work must be reported separately. Active configurations, source "
              "and unknown/manual files remain protected. Explicitly retired build products are not active products.", ""]
    target = after_dir.parent / "REPORT.md"
    target.write_text("\n".join(lines), encoding="utf-8")
    print(str(target))


def compact_report(root: Path, report: Path) -> None:
    """Keep large generated audit manifests recoverable without a new cache pile."""
    names = ["before/inventory.json", "before/directories.json", "after/inventory.json", "after/directories.json",
             "cleanup-plan.json", "cleanup-plan.reviewed.json", "cleanup-plan.reviewed.deleted.jsonl"]
    selected = []
    for name in names:
        path = report / name
        if path.is_file() and path.stat().st_size >= 1024 * 1024:
            checked_path(root, path.relative_to(root).as_posix())
            selected.append((name, path, sha256(path)))
    destination = report / "cleanup-proof-bundle.zip"
    if destination.exists():
        raise ValueError("Refusing to overwrite an existing proof archive")
    with zipfile.ZipFile(destination, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name, path, _ in selected:
            archive.write(path, name)
    with zipfile.ZipFile(destination) as archive:
        for name, path, expected in selected:
            with archive.open(name) as stream:
                if hashlib.file_digest(stream, "sha256").hexdigest() != expected or sha256(path) != expected:
                    raise ValueError("Audit archive verification failed; original manifests preserved")
    original_bytes = sum(p.stat().st_size for _, p, _ in selected)
    for _, path, _ in selected:
        path.unlink()
    info = {"archive": destination.name, "sha256": sha256(destination),
            "original_bytes": original_bytes, "archive_bytes": destination.stat().st_size,
            "members": [{"path": n, "sha256": h} for n, _, h in selected]}
    write_json(report / "cleanup-proof-bundle-index.json", info)
    print(json.dumps(info, indent=2))


def git(root: Path, *args: str) -> bytes:
    return subprocess.check_output(
        ["git", "--no-optional-locks", "-C", str(root), *args],
        stderr=subprocess.PIPE,
    )


def allocated_size(path: Path, info: os.stat_result) -> int:
    if os.name != "nt":
        return getattr(info, "st_blocks", (info.st_size + 511) // 512) * 512
    handle = _create_file(str(path), 0x80, 7, None, 3, 0x00200000, None)
    if handle == ctypes.c_void_p(-1).value:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        standard = _FileStandardInfo()
        if not _file_info(handle, 1, ctypes.byref(standard), ctypes.sizeof(standard)):
            raise ctypes.WinError(ctypes.get_last_error())
        return standard.allocation
    finally:
        _close_handle(handle)


if os.name == "nt":
    class _FileStandardInfo(ctypes.Structure):
        _fields_ = [("allocation", ctypes.c_longlong), ("end", ctypes.c_longlong),
                    ("links", ctypes.c_ulong), ("pending", ctypes.c_ubyte), ("directory", ctypes.c_ubyte)]

    _kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    _create_file = _kernel.CreateFileW
    _create_file.argtypes = [ctypes.c_wchar_p, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_void_p,
                            ctypes.c_ulong, ctypes.c_ulong, ctypes.c_void_p]
    _create_file.restype = ctypes.c_void_p
    _file_info = _kernel.GetFileInformationByHandleEx
    _file_info.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_ulong]
    _file_info.restype = ctypes.c_int
    _close_handle = _kernel.CloseHandle
    _close_handle.argtypes = [ctypes.c_void_p]


def kind(name: str) -> str:
    lower = name.lower()
    if lower.endswith(".wio.cpp"):
        return ".wio.cpp (generated C++)"
    if re.search(r"\.so(?:\.\d+)+$", lower):
        return ".so.*"
    return Path(lower).suffix or "[no extension]"


def write_json(path: Path, value: object) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=True, indent=2) + "\n", encoding="utf-8")


def cache_info(path: Path) -> dict:
    wanted = {"CMAKE_HOME_DIRECTORY", "CMAKE_PROJECT_NAME", "CMAKE_BUILD_TYPE", "CMAKE_GENERATOR"}
    result = {}
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        match = re.match(r"([^:#=]+):[^=]+=(.*)", line)
        if match and match[1] in wanted:
            result[match[1]] = match[2]
    return result


def audit(root: Path, report: Path) -> dict:
    started = time.time()
    directories = {"": {"bytes": 0, "allocated": 0, "files": 0}}
    files, links, errors, caches = [], [], [], []
    repos = {str(root)}
    types = collections.defaultdict(lambda: {"bytes": 0, "allocated": 0, "files": 0})
    identities = set()
    unique_allocated = 0
    stack = [root]
    while stack:
        directory = stack.pop()
        try:
            entries = list(os.scandir(directory))
        except OSError as error:
            errors.append({"path": str(directory), "error": str(error)})
            continue
        for entry in entries:
            path = Path(entry.path)
            rel = path.relative_to(root).as_posix()
            if rel == "artifacts/workspace-cleanup":
                continue  # Do not count the audit's own growing evidence twice.
            try:
                info = entry.stat(follow_symlinks=False)
                if entry.is_symlink() or getattr(info, "st_file_attributes", 0) & REPARSE:
                    links.append({"path": rel, "target": os.readlink(path)})
                    continue
                if entry.name == ".git":
                    repos.add(str(path.parent))
                if entry.is_dir(follow_symlinks=False):
                    directories[rel] = {"bytes": 0, "allocated": 0, "files": 0}
                    stack.append(path)
                    continue
                # Windows DirEntry.stat() deliberately reports zero inode/link
                # fields. A full stat is necessary for hard-link accounting.
                info = os.stat(path, follow_symlinks=False)
                allocation = allocated_size(path, info)
                identity = (info.st_dev, info.st_ino) if info.st_ino else str(path)
                if identity not in identities:
                    identities.add(identity)
                    unique_allocated += allocation
                record = {
                    "path": rel, "bytes": info.st_size, "allocated": allocation,
                    "mtime_ns": info.st_mtime_ns, "device": info.st_dev,
                    "inode": info.st_ino, "links": info.st_nlink,
                }
                files.append(record)
                parent = path.parent.relative_to(root).as_posix()
                parent = "" if parent == "." else parent
                for stats in (directories[parent], types[kind(entry.name)]):
                    stats["bytes"] += info.st_size
                    stats["allocated"] += allocation
                    stats["files"] += 1
                if entry.name == "CMakeCache.txt":
                    caches.append({"path": rel, **cache_info(path)})
            except OSError as error:
                errors.append({"path": rel, "error": str(error)})
    for name in sorted((n for n in directories if n), key=lambda n: n.count("/"), reverse=True):
        parent = name.rpartition("/")[0]
        for key in ("bytes", "allocated", "files"):
            directories[parent][key] += directories[name][key]
    repo_info = []
    for repo in sorted(repos):
        try:
            repo_path = Path(repo)
            tracked = git(repo_path, "ls-files", "-z").decode("utf-8", "surrogateescape").split("\0")
            repo_info.append({
                "root": repo, "head": git(repo_path, "rev-parse", "HEAD").decode().strip(),
                "status": git(repo_path, "status", "--porcelain=v1", "-z").decode("utf-8", "replace"),
                "tracked": [p for p in tracked if p],
            })
        except subprocess.CalledProcessError as error:
            errors.append({"path": repo, "error": "Git inventory failed: " + error.stderr.decode(errors="replace")})
    result = {
        "schema": 1, "root": str(root), "created_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
        "duration_seconds": round(time.time() - started, 2),
        "totals": {**directories[""], "unique_allocated": unique_allocated},
        "top_directories": [{"path": p, **s} for p, s in sorted(directories.items(), key=lambda x: x[1]["bytes"], reverse=True) if p][:30],
        "top_level": [{"path": p, **s} for p, s in directories.items() if p and "/" not in p],
        "types": [{"type": p, **s} for p, s in sorted(types.items(), key=lambda x: x[1]["bytes"], reverse=True)],
        "largest_files": sorted(files, key=lambda x: x["bytes"], reverse=True)[:30],
        "links_not_followed": links, "errors": errors, "cmake_caches": caches,
        "repositories": repo_info,
    }
    report.mkdir(parents=True, exist_ok=True)
    write_json(report / "summary.json", result)
    write_json(report / "inventory.json", files)
    write_json(report / "directories.json", directories)
    print(json.dumps({k: result[k] for k in (
        "root", "duration_seconds", "totals", "top_directories", "types", "largest_files",
        "links_not_followed", "errors",
    )}, indent=2, ensure_ascii=True))
    return result


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["audit", "plan", "review", "apply", "prune-empty", "report", "compact"])
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--report-dir", type=Path)
    parser.add_argument("--inventory-dir", type=Path)
    parser.add_argument("--plan", type=Path)
    parser.add_argument("--archive-copies-approved", action="store_true")
    parser.add_argument("--min-age-hours", type=float, default=24)
    parser.add_argument("--retire-build", action="append", default=[],
                        help="Explicitly retire one old CMake build's compiled products, retaining its configuration")
    parser.add_argument("--only-prefix", action="append", default=[],
                        help="Review only: narrow deletion candidates to this generated directory")
    parser.add_argument("--yes", action="store_true")
    parser.add_argument("--confirm")
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    if not (root / ".git").exists() or root == Path(root.anchor):
        parser.error("An explicit repository workspace is required")
    for output in (args.report_dir, args.plan):
        if output and not inside(output.resolve(), root / "artifacts/workspace-cleanup"):
            parser.error("Reports/plans must stay under artifacts/workspace-cleanup (never overwrite source files)")
    if args.command == "audit":
        if not args.report_dir:
            parser.error("audit requires --report-dir")
        audit(root, args.report_dir.resolve())
    elif args.command == "plan":
        if not args.inventory_dir or not args.plan or args.min_age_hours < 0:
            parser.error("plan requires --inventory-dir, --plan, and a nonnegative minimum age")
        make_plan(root, args.inventory_dir.resolve(), args.plan.resolve(), args.archive_copies_approved,
                  args.min_age_hours, args.retire_build)
    elif args.command == "review":
        if not args.plan or not args.inventory_dir:
            parser.error("review requires --plan and --inventory-dir")
        review_plan(root, args.plan.resolve(), args.inventory_dir.resolve(), args.only_prefix)
    elif args.command == "report":
        if not args.report_dir or not args.inventory_dir or not args.plan:
            parser.error("report requires --inventory-dir (before), --report-dir (after), --plan")
        render_report(root, args.inventory_dir.resolve(), args.report_dir.resolve(), args.plan.resolve())
    elif args.command == "prune-empty":
        if not args.plan:
            parser.error("prune-empty requires --plan")
        prune_empty(root, args.plan.resolve(), args.confirm, args.yes)
    elif args.command == "compact":
        if not args.report_dir:
            parser.error("compact requires --report-dir for the completed session")
        compact_report(root, args.report_dir.resolve())
    else:
        if not args.plan:
            parser.error("apply requires --plan")
        apply_plan(root, args.plan.resolve(), args.confirm, args.yes)


if __name__ == "__main__":
    main()
