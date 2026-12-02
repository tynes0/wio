#!/usr/bin/env python3
"""Archive historical docs/evidence JSON without losing raw benchmark history.

Prepare is non-destructive. Apply requires the exact reviewed manifest digest,
checks that no source/build consumer references a snapshot, verifies the ZIP,
and redirects historical Markdown citations to their immutable Git revision.
"""

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
from urllib.parse import quote
from urllib.parse import unquote, urlsplit
import zipfile

from workspace_cleanup import checked_path


def git(root, *args):
    return subprocess.check_output(["git", "--no-optional-locks", "-C", str(root), *args])


def digest(data):
    return hashlib.sha256(data).hexdigest()


def manifest_digest(value):
    return digest(json.dumps({k: v for k, v in value.items() if k != "digest"}, sort_keys=True).encode())


def same_git_text(left, right):
    # core.autocrlf is not a manual content edit; archive the exact worktree
    # bytes, but compare text against the immutable LF Git blob correctly.
    return left.replace(b"\r\n", b"\n") == right.replace(b"\r\n", b"\n")


def prepare(root, report):
    head = git(root, "rev-parse", "HEAD").decode().strip()
    tracked = [p for p in git(root, "ls-files", "-z").decode().split("\0") if p]
    candidates = {p: (root / p).read_bytes() for p in tracked
                  if p.startswith("docs/evidence/") and p.endswith(".json") and (root / p).is_file()}
    references = {}
    code_extensions = {".py", ".ps1", ".cmake", ".wio", ".cpp", ".h", ".hpp", ".cs", ".yml", ".yaml", ".json",
                       ".js", ".mjs", ".ts", ".sh", ".cmd", ".bat", ".in", ".txt", ".csproj", ".props", ".targets"}
    for relative in tracked:
        if relative in candidates or Path(relative).suffix not in code_extensions:
            continue
        path = root / relative
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for snapshot in candidates:
            if Path(snapshot).name in text:
                references.setdefault(snapshot, []).append(relative)
    skipped, selected = {}, {}
    for relative, data in candidates.items():
        if relative in references:
            skipped[relative] = {"reason": "source/build consumer", "references": references[relative]}
        elif not same_git_text(git(root, "show", f"{head}:{relative}"), data):
            skipped[relative] = {"reason": "working copy differs from Git; preserve manual edits"}
        else:
            selected[relative] = data
    edits = []
    for relative in tracked:
        if not relative.endswith(".md") or not (root / relative).is_file():
            continue
        doc_path = root / relative
        raw = doc_path.read_bytes()
        text = raw.decode("utf-8")
        pattern = re.compile(r"(\]\()([^\s)]+)(\))")
        def replace(match):
            target = urlsplit(match[2])
            if target.scheme or target.netloc or not target.path:
                return match[0]
            resolved = (doc_path.parent / unquote(target.path)).resolve()
            if not resolved.is_relative_to(root):
                return match[0]
            snapshot = resolved.relative_to(root).as_posix()
            if snapshot not in selected:
                return match[0]
            url = f"https://github.com/tynes0/wio/blob/{head}/{quote(snapshot)}"
            return match[1] + url + ("#" + target.fragment if target.fragment else "") + match[3]
        updated = pattern.sub(replace, text).encode("utf-8")
        if updated != raw:
            if not same_git_text(git(root, "show", f"{head}:{relative}"), raw):
                raise ValueError(f"Historical citations in a manually edited document require review: {relative}")
            edits.append({"path": relative, "before_sha256": digest(raw), "after": updated.decode("utf-8")})
    report.mkdir(parents=True, exist_ok=True)
    archive_path = report / "evidence-json-backup.zip"
    if not archive_path.exists():
        with zipfile.ZipFile(archive_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
            for relative, data in selected.items():
                archive.writestr(relative, data)
    with zipfile.ZipFile(archive_path) as archive:
        if set(archive.namelist()) != set(selected):
            raise ValueError("Refusing to overwrite/reuse a different evidence archive")
        for relative, data in selected.items():
            if digest(archive.read(relative)) != digest(data):
                raise ValueError("Evidence archive verification failed")
    plan = {
        "root": str(root), "head": head, "archive": str(archive_path),
        "archive_sha256": digest(archive_path.read_bytes()),
        "files": [{"path": p, "sha256": digest(data), "bytes": len(data)} for p, data in selected.items()],
        "skipped": skipped, "markdown_edits": edits,
    }
    plan["digest"] = manifest_digest(plan)
    target = report / "evidence-plan.json"
    target.write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"plan": str(target), "digest": plan["digest"], "files": len(selected),
                      "bytes": sum(len(d) for d in selected.values()), "documents": len(edits), "skipped": skipped}, indent=2))


def apply(root, plan_path, confirmation):
    plan = json.loads(plan_path.read_text(encoding="utf-8"))
    if str(root) != plan["root"] or manifest_digest(plan) != plan["digest"] or confirmation != plan["digest"]:
        raise ValueError("Evidence plan root/digest/confirmation mismatch")
    if git(root, "rev-parse", "HEAD").decode().strip() != plan["head"]:
        raise ValueError("Git HEAD changed since review")
    archive_path = Path(plan["archive"])
    if digest(archive_path.read_bytes()) != plan["archive_sha256"]:
        raise ValueError("Retained evidence archive changed")
    # Complete preflight before editing any documentation or removing any data.
    with zipfile.ZipFile(archive_path) as archive:
        for record in plan["files"]:
            path = checked_path(root, record["path"])
            if path.parent != root / "docs/evidence" or path.suffix != ".json" or path.is_symlink():
                raise ValueError("Only the reviewed flat docs/evidence JSON snapshots are eligible")
            if digest(path.read_bytes()) != record["sha256"] or digest(archive.read(record["path"])) != record["sha256"]:
                raise ValueError(f"Evidence changed: {record['path']}")
    for record in plan["markdown_edits"]:
        path = checked_path(root, record["path"])
        if path.suffix != ".md" or digest(path.read_bytes()) != record["before_sha256"]:
            raise ValueError(f"Document changed since review: {record['path']}")
    # Mechanical citation-only rewrite; retain original line endings and prose.
    for record in plan["markdown_edits"]:
        (root / record["path"]).write_bytes(record["after"].encode("utf-8"))
    for record in plan["files"]:
        (root / record["path"]).unlink()
    print(json.dumps({"archived_and_removed_json": len(plan["files"]),
                      "preserved_archive": str(archive_path), "updated_documents": len(plan["markdown_edits"])}, indent=2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["prepare", "apply"])
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--report-dir", type=Path)
    parser.add_argument("--plan", type=Path)
    parser.add_argument("--confirm")
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    if not (root / ".git").exists():
        parser.error("An explicit Git workspace is required")
    output = args.report_dir if args.command == "prepare" else args.plan
    base = root / "artifacts/workspace-cleanup"
    if output is None or not output.resolve().is_relative_to(base):
        parser.error("Reports and plans must stay under artifacts/workspace-cleanup")
    if args.command == "prepare":
        prepare(root, output.resolve())
    else:
        apply(root, output.resolve(), args.confirm)


if __name__ == "__main__":
    main()
