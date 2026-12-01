"""Explain, execute and retain conservative impact-based CTest evidence.

Only the Python standard library is required. Planning never builds or runs tests.
Evidence files are unsigned local records, not attestations. Reuse is opt-in and
requires an ancestor revision and an identical execution-input fingerprint.
"""

from __future__ import annotations

import argparse
from collections import defaultdict
from datetime import datetime, timezone
import fnmatch
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
POLICY = Path(__file__).with_name("impact-policy.json")


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, separators=(",", ":")).encode()).hexdigest()


def command(arguments, cwd=None):
    result = subprocess.run(list(map(str, arguments)), cwd=cwd, capture_output=True)
    if result.returncode:
        raise ValueError(result.stderr.decode("utf-8", errors="replace") or str(arguments))
    return result.stdout


def git(root, *arguments):
    return command(["git", "-C", root, *arguments])


def safe_path(value):
    value = value.replace("\\", "/")
    path = PurePosixPath(value)
    if not value or path.is_absolute() or ".." in path.parts or ":" in value or "\0" in value:
        raise ValueError(f"Not a repository-relative path: {value!r}")
    return path.as_posix()


def validate_policy(policy):
    if policy.get("schemaVersion") != 1 or not isinstance(policy.get("areas"), dict):
        raise ValueError("Unsupported impact policy")
    areas = policy["areas"]
    if not isinstance(policy.get("broadPatchBudget"), int) or policy["broadPatchBudget"] < 1:
        raise ValueError("Patch budget must be a positive integer")
    for name, area in areas.items():
        if not area.get("paths") or not area.get("selectors"):
            raise ValueError(f"Empty area: {name}")
        for child in area.get("consumers", []):
            if child not in areas:
                raise ValueError(f"Unknown consumer {child} in {name}")
        for selector in area["selectors"]:
            if len(selector) != 1 or set(selector) - {"any", "all", "names", "allTests"}:
                raise ValueError(f"Invalid selector in {name}")
            for key, value in selector.items():
                if key == "allTests":
                    if value is not True:
                        raise ValueError("allTests must be true")
                elif not isinstance(value, list) or not value or not all(isinstance(x, str) and x for x in value):
                    raise ValueError("Selector values must be nonempty string lists")
    for name in areas:
        visit = set()

        def walk(current):
            if current in visit:
                raise ValueError(f"Area dependency cycle at {current}")
            visit.add(current)
            for child in areas[current].get("consumers", []):
                walk(child)
            visit.remove(current)

        walk(name)


def mapping_digest(policy):
    # Rule priority is semantic. JSON object key sorting must not erase it.
    return digest({**policy, "areas": list(policy["areas"].items())})


def closure(areas, names):
    result = set(names)
    pending = list(names)
    while pending:
        for child in areas[pending.pop()].get("consumers", []):
            if child not in result:
                result.add(child)
                pending.append(child)
    return sorted(result)


def classify(policy, path):
    """Ordered, most-specific path rules precede conservative directory rules."""
    if path == "release-manifest.json":
        return "sdk"
    for name, area in policy["areas"].items():
        if any(fnmatch.fnmatchcase(path, pattern) for pattern in area["paths"]):
            return name
    return None


def metadata_only(path, before, after):
    """Narrow content-aware exceptions; unrelated CMake/ABI edits stay broad."""
    if before is None or after is None:
        return False
    if path == "CMakeLists.txt":
        normalize = lambda x: re.sub(r"(?m)^(\s*VERSION )\d+\.\d+\.\d+(\s*)$", r"\g<1>VERSION\2", x)
    elif path == "sdk/include/wio_version.h":

        def normalize(value):
            value = re.sub(r"(?m)^(#define WIO_SDK_VERSION_(?:MAJOR|MINOR|PATCH)) \d+$", r"\1 VERSION", value)
            return re.sub(r'(?m)^(#define WIO_SDK_VERSION_STRING) "\d+\.\d+\.\d+"$', r"\1 VERSION", value)

    elif path == "tests/sdk_version_contract_test.cpp":
        normalize = lambda x: re.sub(r"(WIO_SDK_VERSION_(?:MAJOR|MINOR|PATCH) == )\d+", r"\g<1>VERSION", x)
    elif path == "release-manifest.json":

        def normalize(value):
            data = json.loads(value)
            versions = [data["version"], *data["components"].values()]
            if not all(isinstance(x, str) and re.fullmatch(r"\d+\.\d+\.\d+", x) for x in versions):
                return value
            data["version"] = "VERSION"
            data["components"] = {key: "VERSION" for key in data["components"]}
            return data

    else:
        return False
    return before != after and normalize(before) == normalize(after)


def selection_registration_only(path, before, after):
    if path != "tests/cmake/CliTests.cmake" or before is None or after is None:
        return False
    include = 'include("${CMAKE_SOURCE_DIR}/tests/cmake/ImpactTests.cmake")'
    strip = lambda value: "\n".join(line for line in value.splitlines() if line.strip() and line.strip() != include)
    return strip(before) == strip(after)


def changes(root, base, head):
    fields = git(root, "diff", "--name-status", "-z", "--find-renames", base, head, "--").decode().split("\0")
    result = []
    index = 0
    while index < len(fields) and fields[index]:
        status, path = fields[index : index + 2]
        index += 2
        result.append({"status": status[0], "path": safe_path(path)})
        if status.startswith(("R", "C")):
            result.append({"status": status[0], "path": safe_path(fields[index])})
            index += 1
    return result


def revision_text(root, revision, path):
    result = subprocess.run(["git", "-C", str(root), "show", f"{revision}:{path}"], capture_output=True)
    return result.stdout.decode("utf-8", errors="replace") if result.returncode == 0 else None


def load_inventory(build, config):
    return json.loads(command(["ctest", "--test-dir", build, "-C", config, "--show-only=json-v1"]))


def check_build_source(build, root):
    cache = (build / "CMakeCache.txt").read_text(encoding="utf-8")
    home = re.search(r"(?m)^CMAKE_HOME_DIRECTORY:INTERNAL=(.+)$", cache)
    if not home or Path(home[1].strip()).resolve() != root:
        raise ValueError("Configured build belongs to a different source checkout")


def relative_file(value, root):
    try:
        return Path(value).resolve().relative_to(root).as_posix()
    except (ValueError, OSError):
        return None


def catalog(inventory, root, policy):
    graph = inventory.get("backtraceGraph", {})
    result = []
    names = set()
    for index, test in enumerate(inventory["tests"], 1):
        if test["name"] in names or "\n" in test["name"]:
            raise ValueError("Invalid or duplicate CTest name")
        names.add(test["name"])
        properties = {item["name"]: item["value"] for item in test.get("properties", [])}
        for environment_property in ("ENVIRONMENT", "ENVIRONMENT_MODIFICATION"):
            if environment_property in properties:
                value = properties[environment_property]
                properties[environment_property] = {
                    "sha256": digest(value),
                    "keys": [entry.split("=", 1)[0] for entry in value],
                }
        labels = set(properties.get("LABELS", []))
        registrations = set()
        node = test.get("backtrace")
        while node is not None:
            entry = graph["nodes"][node]
            file = relative_file(graph["files"][entry["file"]], root)
            if file:
                registrations.add(file)
                labels.update(policy.get("registrationLabels", {}).get(file, []))
            node = entry.get("parent")
        result.append(
            {
                "index": index,
                "name": test["name"],
                "labels": sorted(labels),
                "ctestLabels": sorted(properties.get("LABELS", [])),
                "registrationFiles": sorted(registrations),
                "command": test.get("command", []),
                "properties": {key: value for key, value in properties.items() if key != "LABELS"},
            }
        )
    return result


def matches(test, selector):
    labels = set(test["labels"])
    return (
        selector.get("allTests") is True
        or bool(set(selector.get("any", [])) & labels)
        or (bool(selector.get("all")) and set(selector["all"]) <= labels)
        or test["name"] in selector.get("names", [])
    )


def select(policy, tests, changed, policy_kind):
    direct = set()
    reasons = defaultdict(list)
    unknown = []
    for item in changed:
        path = item["path"]
        area = item.get("area") or classify(policy, path)
        if area:
            if area not in policy["areas"]:
                raise ValueError(f"Mapping has no required area: {area}")
            direct.add(area)
        else:
            # A changed test fixture is selected by its actual configured command,
            # not by an invented suite name. Unreferenced fixtures need triage.
            matched = False
            if path.startswith("tests/"):
                for test in tests:
                    if any(path in arg.replace("\\", "/") for arg in test["command"]):
                        reasons[test["name"]].append("changed-test-input:" + path)
                        matched = True
            if not matched:
                unknown.append(path)
    affected = closure(policy["areas"], direct)
    for test in tests:
        for area in affected:
            if any(matches(test, selector) for selector in policy["areas"][area]["selectors"]):
                reasons[test["name"]].append("area:" + area)
        if policy_kind == "minor":
            reasons[test["name"]].append("minor-release-full-suite")
        if unknown:
            reasons[test["name"]].append("unclassified-change-conservative-full-suite")
    # CTest can implicitly run fixture setup/cleanup. Keep those tests explicit
    # in the plan/evidence and include declared order dependencies as well.
    setup = defaultdict(set)
    cleanup = defaultdict(set)
    by_name = {test["name"]: test for test in tests}
    for test in tests:
        for fixture in test.get("properties", {}).get("FIXTURES_SETUP", []):
            setup[fixture].add(test["name"])
        for fixture in test.get("properties", {}).get("FIXTURES_CLEANUP", []):
            cleanup[fixture].add(test["name"])
    pending = list(reasons)
    visited = set()
    missing_dependencies = set()
    while pending:
        name = pending.pop()
        if name in visited:
            continue
        visited.add(name)
        properties = by_name[name].get("properties", {})
        required = set(properties.get("DEPENDS", []))
        for fixture in properties.get("FIXTURES_REQUIRED", []):
            required.update(setup[fixture] | cleanup[fixture])
        for dependency in required:
            if dependency not in by_name:
                missing_dependencies.add(dependency)
                continue
            reasons[dependency].append("fixture-or-order-dependency:" + name)
            pending.append(dependency)
    selected = sorted(reasons)
    uncovered = [
        area
        for area in direct
        if not any(
            matches(test, selector)
            for test in tests
            for consumer in closure(policy["areas"], [area])
            for selector in policy["areas"][consumer]["selectors"]
        )
    ]
    review = (
        unknown
        or uncovered
        or missing_dependencies
        or (policy_kind == "patch" and len(selected) > policy["broadPatchBudget"])
    )
    return {
        "directAreas": sorted(direct),
        "affectedAreas": affected,
        "unknownPaths": unknown,
        "selected": [{"name": name, "reasons": sorted(set(reasons[name]))} for name in selected],
        "requiresReview": bool(review),
        "uncoveredAreas": sorted(uncovered),
        "budget": policy["broadPatchBudget"],
        "missingDependencies": sorted(missing_dependencies),
        "scope": "full" if len(selected) == len(tests) and tests else "focused",
    }


def file_hash(path):
    with path.open("rb") as stream:
        state = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            state.update(block)
        return state.hexdigest()


def execution_context(build, config, label=None):
    environment = {
        key: value
        for key, value in os.environ.items()
        if not key.startswith("GITHUB_") or key in ("GITHUB_TOKEN", "GITHUB_API_URL", "GITHUB_SERVER_URL")
    }
    cache = build / "CMakeCache.txt"
    tools = []
    if cache.is_file():
        for key, value in re.findall(
            r"(?m)^(CMAKE_(?:C|CXX)_COMPILER|CMAKE_MAKE_PROGRAM|WIO_BACKEND_CXX_COMPILER|WIO_BACKEND_AR):[^=]+=(.*)$",
            cache.read_text(encoding="utf-8"),
        ):
            path = Path(value) if Path(value).is_file() else Path(shutil.which(value) or "__unresolved__")
            tools.append([key, str(path), file_hash(path) if path.is_file() else "unresolved"])
    return {
        "platform": label or platform.system().lower() + "-" + platform.machine().lower(),
        "host": platform.system().lower() + "-" + platform.machine().lower(),
        "os": platform.platform(),
        "ciImage": {key: os.environ.get(key, "") for key in ("ImageOS", "ImageVersion")},
        "tools": tools,
        "config": config,
        "python": platform.python_version(),
        "ctest": command(["ctest", "--version"]).decode().splitlines()[0],
        "toolSha256": file_hash(Path(__file__)),
        "cmakeCacheSha256": file_hash(cache) if cache.is_file() else "missing",
        "environmentSha256": digest(environment),
    }


def execution_fingerprints(root, build, tests, policy, context):
    tracked = [safe_path(p) for p in git(root, "ls-files", "-z").decode().split("\0") if p]
    area_files = defaultdict(list)
    unknown = []
    for path in tracked:
        area = classify(policy, path)
        # Test sources are execution inputs even when a C++ target command does
        # not mention their filename. Conservative test-source hashing is cheap.
        if path.startswith("tests/") and not area:
            area = "test-sources"
        if path.endswith((".md", ".png", ".svg", ".jpg")) and not area:
            continue
        actual = root / path
        if not actual.is_file():
            value = "missing"
        else:
            value = file_hash(actual)
        if area:
            area_files[area].append((path, value))
        else:
            unknown.append((path, value))
    signatures = {name: digest(files) for name, files in area_files.items()}
    # CTest command lines do not necessarily mention every loaded DLL, runtime
    # archive or subprocess binary. Conservatively bind all built delivery/test
    # artifacts in the configured target directories; never benchmark scratch.
    artifacts = []
    for directory in ("app", "compiler", "runtime", "vm", "sdk", "bytecode", "libs"):
        for artifact in sorted((build / directory).rglob("*")):
            if artifact.is_file() and (
                artifact.suffix.lower() in (".exe", ".dll", ".so", ".dylib", ".a", ".lib")
                or ".so." in artifact.name
                or (os.name != "nt" and os.access(artifact, os.X_OK))
            ):
                artifacts.append((artifact.relative_to(build).as_posix(), file_hash(artifact)))
    artifact_signature = digest(artifacts)
    closures = {area: closure(policy["areas"], [area]) for area in policy["areas"]}
    cache = {}

    def normalize(value):
        if isinstance(value, str):
            return (
                value.replace(str(build), "<BUILD>")
                .replace(build.as_posix(), "<BUILD>")
                .replace(str(root), "<SOURCE>")
                .replace(root.as_posix(), "<SOURCE>")
            )
        if isinstance(value, list):
            return [normalize(item) for item in value]
        if isinstance(value, dict):
            return {key: normalize(item) for key, item in value.items()}
        return value

    result = {}
    for test in tests:
        watched = []
        for area, consumers in closures.items():
            if any(
                matches(test, selector) for consumer in consumers for selector in policy["areas"][consumer]["selectors"]
            ):
                watched.append((area, signatures.get(area, digest([]))))
        inputs = []
        missing = not bool(test["command"])
        for arg in test["command"]:
            candidate = Path(arg.split("=", 1)[-1])
            if candidate.is_file():
                key = str(candidate.resolve())
                if key not in cache:
                    cache[key] = file_hash(candidate)
                inputs.append((normalize(key), cache[key]))
        executable = Path(test["command"][0]) if test["command"] else Path("__missing__")
        if not executable.is_file():
            missing = True
        result[test["name"]] = {
            "sha256": digest(
                {
                    "context": context,
                    "policy": mapping_digest(policy),
                    "test": normalize(test),
                    "areas": watched,
                    "testSources": signatures.get("test-sources"),
                    "unclassifiedInputs": unknown,
                    "files": inputs,
                    "buildArtifacts": artifact_signature,
                }
            ),
            "reusable": not missing,
        }
    return result


def reusable_tests(evidence, tests, fingerprints, context, ancestor):
    reused = {}
    rejected = []
    names = {test["name"] for test in tests}
    for record in evidence:
        if not isinstance(record, dict) or not isinstance(record.get("results", []), list):
            raise ValueError("Malformed evidence record")
        commit = record.get("testedCommit", "")
        if (
            record.get("schemaVersion") != 1
            or record.get("kind") != "wio-test-evidence"
            or record.get("executionInputsStable") is not True
            or record.get("context") != context
            or not ancestor(commit)
        ):
            rejected.append({"commit": commit, "reason": "schema/context/ancestry-mismatch"})
            continue
        for item in record.get("results", []):
            if not isinstance(item, dict) or not isinstance(item.get("name"), str):
                raise ValueError("Malformed evidence test result")
            name = item.get("name")
            if (
                name in names
                and item.get("status") == "passed"
                and fingerprints[name]["reusable"]
                and item.get("fingerprint") == fingerprints[name]["sha256"]
            ):
                reused[name] = {
                    "name": name,
                    "status": "reused",
                    "testedCommit": commit,
                    "platform": context["platform"],
                    "config": context["config"],
                    "reason": "ancestor-and-identical-execution-input-fingerprint",
                }
    return reused, rejected


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    # Replace only our complete generated report; interrupted writes do not
    # leave a partially valid evidence record at the requested destination.
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", dir=path.parent, delete=False) as stream:
        temporary = Path(stream.name)
        json.dump(value, stream, indent=2, ensure_ascii=False)
        stream.write("\n")
    try:
        temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)


def protect_output(root, path):
    resolved = path.resolve()
    if ".git" in resolved.parts:
        raise ValueError("Reports must not be written inside .git")
    relative = relative_file(resolved, root)
    if (
        relative
        and subprocess.run(
            ["git", "-C", str(root), "ls-files", "--error-unmatch", "--", relative], capture_output=True
        ).returncode
        == 0
    ):
        raise ValueError("Refusing to overwrite a tracked file with a generated report")
    if (
        relative
        and subprocess.run(
            ["git", "-C", str(root), "check-ignore", "--quiet", "--", relative], capture_output=True
        ).returncode
        != 0
    ):
        raise ValueError("Use an ignored build/output directory; generated evidence does not belong in source control")
    if resolved.exists():
        try:
            previous = json.loads(resolved.read_text(encoding="utf-8"))
        except (ValueError, OSError):
            raise ValueError("Refusing to overwrite a file that is not an impact report") from None
        if not isinstance(previous, dict) or previous.get("kind") not in ("wio-test-impact-plan", "wio-test-evidence"):
            raise ValueError("Refusing to overwrite a non-impact JSON file")


def assess_changes(root, base, head):
    changed = changes(root, base, head)
    for item in changed:
        before, after = (revision_text(root, rev, item["path"]) for rev in (base, head))
        if metadata_only(item["path"], before, after):
            item["area"] = "version"
        elif selection_registration_only(item["path"], before, after):
            item["area"] = "selection"
    return changed


def effective_policy(root, base, head, requested):
    if requested not in ("patch", "minor"):
        raise ValueError("Unsupported release policy")
    old = json.loads(revision_text(root, base, "release-manifest.json") or "{}")
    new = json.loads(revision_text(root, head, "release-manifest.json") or "{}")
    if old.get("version", "").split(".")[:2] != new.get("version", "").split(".")[:2]:
        return "minor"
    return requested


def make_plan(options):
    root, build = options.root.resolve(), options.build.resolve()
    protect_output(root, options.output)
    policy = json.loads(options.mapping.read_text(encoding="utf-8"))
    validate_policy(policy)
    head = git(root, "rev-parse", "--verify", options.head + "^{commit}").decode().strip()
    base_input = options.base if options.base is not None else os.environ.get(options.base_env or "", "")
    if not base_input:
        raise ValueError("Base revision is missing")
    base = git(root, "rev-parse", "--verify", "--end-of-options", base_input + "^{commit}").decode().strip()
    if git(root, "status", "--porcelain", "--untracked-files=normal"):
        raise ValueError("Commit/stash is not automatic: plan requires a clean source worktree")
    if git(root, "rev-parse", "HEAD").decode().strip() != head:
        raise ValueError("Configured/current checkout must match --head")
    check_build_source(build, root)
    inventory = load_inventory(build, options.config)
    tests = catalog(inventory, root, policy)
    changed = assess_changes(root, base, head)
    policy_kind = options.policy
    policy_kind = effective_policy(root, base, head, policy_kind)
    scope = select(policy, tests, changed, policy_kind)
    context = execution_context(build, options.config, options.platform)
    fingerprints = execution_fingerprints(root, build, tests, policy, context)
    evidence_paths = [path.resolve() for path in options.evidence]
    evidence = [json.loads(path.read_text(encoding="utf-8")) for path in evidence_paths]

    def ancestor(commit):
        if not re.fullmatch(r"[0-9a-f]{40,64}", commit):
            return False
        return (
            subprocess.run(
                ["git", "-C", str(root), "merge-base", "--is-ancestor", commit, head], capture_output=True
            ).returncode
            == 0
        )

    reused, rejected = reusable_tests(evidence, tests, fingerprints, context, ancestor)
    chosen = {item["name"] for item in scope["selected"]}
    # Impacted tests always run fresh, even if an old record happens to match.
    reused = {name: value for name, value in reused.items() if name not in chosen}
    return {
        "schemaVersion": 1,
        "kind": "wio-test-impact-plan",
        "createdAtUtc": datetime.now(timezone.utc).isoformat(),
        "root": str(root),
        "build": str(build),
        "baseCommit": base,
        "headCommit": head,
        "policy": policy_kind,
        "mappingSha256": mapping_digest(policy),
        "context": context,
        "changed": changed,
        **scope,
        "inventory": tests,
        "fingerprints": fingerprints,
        "reused": list(reused.values()),
        "rejectedEvidence": rejected,
        "evidenceInputs": [{"path": str(path), "sha256": file_hash(path)} for path in evidence_paths],
        "notRun": sorted({test["name"] for test in tests} - chosen - reused.keys()),
        "note": "Reused is not freshly passed; unsigned evidence is accepted only by explicit --evidence.",
    }


def run_plan(options):
    started = datetime.now(timezone.utc).isoformat()
    plan = json.loads(options.plan.read_text(encoding="utf-8"))
    if plan.get("schemaVersion") != 1 or plan.get("kind") != "wio-test-impact-plan":
        raise ValueError("Unsupported selection plan")
    if plan["requiresReview"] and not options.accept_review:
        raise ValueError("Scope needs explicit review: unknown paths or patch budget exceeded; no tests truncated")
    root, build = Path(plan["root"]), Path(plan["build"])
    check_build_source(build, root)
    if options.plan.resolve() == options.output.resolve():
        raise ValueError("Evidence output must not replace its selection plan")
    for evidence in plan.get("evidenceInputs", []):
        path = Path(evidence["path"])
        if path.resolve() == options.output.resolve():
            raise ValueError("Evidence output must not replace retained input evidence")
        if file_hash(path) != evidence["sha256"]:
            raise ValueError("Retained evidence changed; create a fresh plan")
    protect_output(root, options.output)
    policy = json.loads(options.mapping.read_text(encoding="utf-8"))
    if mapping_digest(policy) != plan["mappingSha256"]:
        raise ValueError("Mapping changed; create a fresh plan")
    if git(root, "rev-parse", "HEAD").decode().strip() != plan["headCommit"] or git(root, "status", "--porcelain"):
        raise ValueError("Source revision/worktree changed; create a fresh plan")
    tests = catalog(load_inventory(build, plan["context"]["config"]), root, policy)
    if tests != plan["inventory"]:
        raise ValueError("Configured inventory changed; create a fresh plan")
    inferred = effective_policy(root, plan["baseCommit"], plan["headCommit"], plan["policy"])
    if inferred != plan["policy"]:
        raise ValueError("A minor transition cannot be downgraded to patch validation")
    scope = select(policy, tests, assess_changes(root, plan["baseCommit"], plan["headCommit"]), inferred)
    if any(scope[key] != plan[key] for key in scope):
        raise ValueError("Selection changed or plan was modified; create a fresh plan")
    if execution_context(build, plan["context"]["config"], plan["context"]["platform"]) != plan["context"]:
        raise ValueError("Execution context/environment changed; create a fresh plan")
    fresh = execution_fingerprints(root, build, tests, policy, plan["context"])
    if fresh != plan["fingerprints"]:
        raise ValueError("Execution inputs changed; create a fresh plan after building")
    names = {item["name"] for item in plan["selected"]}
    selected = [test for test in tests if test["name"] in names]
    if any(not fresh[test["name"]]["reusable"] for test in selected):
        raise ValueError("Selected executable missing: build affected targets and create a fresh plan")
    results = []
    code = 0
    if selected:
        options.output.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="wio-impact-", dir=options.output.parent) as temporary:
            indices = Path(temporary) / "tests.txt"
            indices.write_text("0,0,1," + ",".join(str(test["index"]) for test in selected) + "\n", encoding="ascii")
            # A numeric input file works with CMake 3.20 and avoids both giant
            # maintained regexes and Windows command-line length limits.
            args = [
                "ctest",
                "--test-dir",
                str(build),
                "-C",
                plan["context"]["config"],
                "-I",
                str(indices),
                "--output-on-failure",
                "--no-tests=error",
                "--output-junit",
                str(Path(temporary) / "results.xml"),
            ]
            completed = subprocess.run(args)
            code = completed.returncode
            xml = Path(temporary) / "results.xml"
            observed = {}
            if xml.exists():
                for case in ET.parse(xml).iter("testcase"):
                    status = (
                        "failed"
                        if case.find("failure") is not None or case.find("error") is not None
                        else ("skipped" if case.find("skipped") is not None else "passed")
                    )
                    if case.attrib.get("status") == "notrun" and status == "passed":
                        status = "not-observed"
                    observed[case.attrib["name"]] = status
            for test in selected:
                results.append(
                    {
                        "name": test["name"],
                        "status": observed.get(test["name"], "not-observed"),
                        "fingerprint": fresh[test["name"]]["sha256"],
                    }
                )
    stable = (
        not git(root, "status", "--porcelain")
        and git(root, "rev-parse", "HEAD").decode().strip() == plan["headCommit"]
        and execution_context(build, plan["context"]["config"], plan["context"]["platform"]) == plan["context"]
        and execution_fingerprints(root, build, tests, policy, plan["context"]) == fresh
    )
    if not stable:
        for result in results:
            if result["status"] == "passed":
                result["status"] = "invalidated-inputs-changed-during-run"
        code = code or 1
    report = {
        "schemaVersion": 1,
        "kind": "wio-test-evidence",
        "testedCommit": plan["headCommit"],
        "startedAtUtc": started,
        "finishedAtUtc": datetime.now(timezone.utc).isoformat(),
        "baseCommit": plan["baseCommit"],
        "context": plan["context"],
        "policy": plan["policy"],
        "affectedAreas": plan["affectedAreas"],
        "requiresReview": plan["requiresReview"],
        "reviewAccepted": options.accept_review,
        "budget": plan["budget"],
        "unknownPaths": plan["unknownPaths"],
        "uncoveredAreas": plan["uncoveredAreas"],
        "selected": plan["selected"],
        "results": results,
        "reused": plan["reused"],
        "notRun": plan["notRun"],
        "exitCode": code,
        "executionInputsStable": stable,
        "note": "Only results with status passed are fresh pass evidence; reused is separate.",
    }
    write_json(options.output, report)
    return code or (1 if any(item["status"] in ("failed", "not-observed") for item in results) else 0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    plan = sub.add_parser("plan", help="Produce an explainable selection without running tests")
    plan.add_argument("--root", type=Path, default=ROOT)
    plan.add_argument("--build", type=Path, required=True)
    base = plan.add_mutually_exclusive_group(required=True)
    base.add_argument("--base")
    base.add_argument(
        "--base-env", help="Read the base revision from this environment variable without shell interpolation"
    )
    plan.add_argument("--head", default="HEAD")
    plan.add_argument("--config", default="Release")
    plan.add_argument("--platform")
    plan.add_argument("--policy", choices=("patch", "minor"), default="patch")
    plan.add_argument("--evidence", type=Path, action="append", default=[])
    plan.add_argument("--output", type=Path, required=True)
    run = sub.add_parser("run", help="Execute exactly a reviewed plan and emit separate fresh/reused evidence")
    run.add_argument("--plan", type=Path, required=True)
    run.add_argument("--accept-review", action="store_true")
    run.add_argument("--output", type=Path, required=True)
    for item in (plan, run):
        item.add_argument("--mapping", type=Path, default=POLICY)
    options = parser.parse_args()
    options.output = options.output.resolve()
    options.mapping = options.mapping.resolve()
    try:
        if options.action == "run":
            return run_plan(options)
        result = make_plan(options)
        write_json(options.output, result)
        print(
            json.dumps(
                {
                    key: result[key]
                    for key in (
                        "baseCommit",
                        "headCommit",
                        "directAreas",
                        "affectedAreas",
                        "scope",
                        "requiresReview",
                        "unknownPaths",
                    )
                }
                | {
                    "selectedCount": len(result["selected"]),
                    "reusedCount": len(result["reused"]),
                    "notRunCount": len(result["notRun"]),
                }
            )
        )
        return 2 if result["requiresReview"] else 0
    except (ValueError, OSError, subprocess.SubprocessError, KeyError) as error:
        print(f"Impact selection error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
