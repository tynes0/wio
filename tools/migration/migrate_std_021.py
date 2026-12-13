"""0.21 contributor migration for embedded Wio and renamed source paths.

Dry-run by default. This never rewrites .git/build, release records, benchmark
evidence or untracked/manual files. Standard C++ namespaces are not Wio names.
"""
from __future__ import annotations

import argparse
import io
import json
from pathlib import Path
import re
import subprocess
import tokenize

from cpp_wio_sources import WIO, decode, identity_edits, migrate_cpp, rename_identity
from std_names import FILES, ROOT, different_spelling, migrate_wio, pascal

EXTENSIONS = {'.cpp', '.h', '.hpp', '.inl', '.cmake', '.py', '.ps1', '.js', '.json',
              '.yml', '.yaml', '.txt', '.makewio', '.md', '.iss', '.wio'}


def excluded(path: Path) -> bool:
    parts = path.parts
    return (parts[0] in ('build', '.git') or parts[:2] in (('docs', 'evidence'), ('docs', 'releases'),
            ('tools', 'migration')) or path.name == 'COMPLETED.md'
            or path.name.startswith(('WIO_0_', 'test_std_names_migration', 'test_std_import_spelling'))
            or (parts[0] == 'docs' and parts[1] not in ('en', 'tr', 'reference')))


def python_source(source: str) -> str:
    lines = source.splitlines(keepends=True)
    starts = [0]
    for line in lines:
        starts.append(starts[-1] + len(line))
    edits = []
    try:
        parsed = list(tokenize.generate_tokens(io.StringIO(source).readline))
    except (tokenize.TokenError, SyntaxError):
        return source
    literals = []
    fstrings = []
    for token in parsed:
        if token.type == getattr(tokenize, 'FSTRING_START', -1):
            fstrings.append(token)
        elif token.type == getattr(tokenize, 'FSTRING_END', -1):
            opening = fstrings.pop()
            if not fstrings:
                literals.append((opening.string, opening.start, token.end))
        elif token.type == tokenize.STRING and not fstrings:
            literals.append((token.string, token.start, token.end))
    for spelling, begin, finish in literals:
        prefix = re.match(r'([rRbBuUfF]*)(\"\"\"|\x27\x27\x27|\"|\x27)', spelling)
        if not prefix:
            continue
        quote = prefix.group(2)
        start = starts[begin[0] - 1] + begin[1] + prefix.end()
        end = starts[finish[0] - 1] + finish[1] - len(quote)
        fragment = decode(source, start, end, raw='r' in prefix.group(1).lower())
        changes = []
        if WIO.search(fragment.decoded):
            migrate_wio(fragment.decoded, recorded_edits=changes)
        else:
            changes = identity_edits(fragment.decoded)
        for begin, finish, replacement in changes:
            a = fragment.mapping[begin][0] if begin < len(fragment.mapping) else end
            b = fragment.mapping[finish - 1][1] if finish > begin else a
            edits.append((a, b, replacement))
    for begin, end, text in sorted(edits, reverse=True):
        source = source[:begin] + text + source[end:]
    return source


def cmake_source(source: str) -> str:
    output = []
    start = 0
    for match in re.finditer(r'\[(?P<eq>=*)\[(?P<body>[\s\S]*?)\](?P=eq)\]', source):
        output.append(migrate_cpp(source[start:match.start()]))
        body = match.group('body')
        changed = migrate_wio(body) if WIO.search(body) else rename_identity(body)
        output.append(source[match.start():match.start('body')] + changed + source[match.end('body'):match.end()])
        start = match.end()
    output.append(migrate_cpp(source[start:]))
    return ''.join(output)


def markdown_source(source: str) -> str:
    output = []
    start = 0
    for match in re.finditer(r'^```(?P<language>\w*)[^\n]*\n(?P<body>[\s\S]*?)^```[^\n]*$', source, re.M):
        prose = source[start:match.start()]
        prose = re.sub(r'`([^`\n]+)`', lambda value: '`' + rename_identity(value.group(1)) + '`', prose)
        output.append(prose)
        body = match.group('body')
        language = match.group('language')
        if language == 'wio':
            body = migrate_wio(body)
        elif language in ('cpp', 'cxx'):
            body = migrate_cpp(body)
        output.append(source[match.start():match.start('body')] + body + source[match.end('body'):match.end()])
        start = match.end()
    output.append(re.sub(r'`([^`\n]+)`', lambda value: '`' + rename_identity(value.group(1)) + '`', source[start:]))
    return ''.join(output)


def planned_renames(root: Path, names: list[str]) -> dict[str, str]:
    result = {}
    for name in names:
        path = Path(name)
        if path.suffix != '.wio':
            continue
        destination = path
        if path.parts[0] == 'std' and path.stem in FILES:
            destination = path.with_name(FILES[path.stem] + '.wio')
        elif path.parts[0] in ('cli', 'tools') or path.parts[:2] in (('scripts', 'wio'), ('vm', 'stdlib')):
            destination = path.with_name(pascal(path.stem) + '.wio')
        if different_spelling(destination, path):
            result[path.as_posix()] = destination.as_posix()
    return result


def paths(source: str, relative: Path, renames: dict[str, str]) -> str:
    for old, new in sorted(renames.items(), key=lambda value: -len(value[0])):
        for separator in ('/', '\\', '\\\\'):
            source = source.replace(old.replace('/', separator), new.replace('/', separator))
        parent = relative.parent.as_posix()
        prefix = '' if parent == '.' else parent + '/'
        if old.startswith(prefix) and prefix:
            old_local, new_local = old[len(prefix):], new[len(prefix):]
            # Relative paths in a tool's own manifest/readme/source. Whole
            # filename tokens only: never rewrite e.g. another user's main.wio.
            source = re.sub(r'(?<![\w/\\.-])' + re.escape(old_local) + r'(?![\w.])',
                            lambda _: new_local, source)
    return source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    names = [name for name in subprocess.check_output(['git', '-C', str(root), 'ls-files', '-z']).decode().split('\0') if name]
    registry = Path(__file__).with_name('Std021Paths.json')
    renames = json.loads(registry.read_bytes()) if registry.exists() else planned_renames(root, names)
    for old, new in renames.items():
        for value in (old, new):
            candidate = Path(value)
            if candidate.is_absolute() or '..' in candidate.parts or candidate.suffix != '.wio':
                raise ValueError(f'Unsafe migration path registry: {value}')
    changes = []
    for name in names:
        relative = Path(name)
        if excluded(relative) or relative.suffix not in EXTENSIONS:
            continue
        path = root / relative
        if relative.suffix == '.wio' and name in renames:
            destination = root / renames[name]
            exact = {entry.name for entry in path.parent.iterdir()}
            if destination.exists() and path.name not in exact:
                path = destination
                relative = path.relative_to(root)
        if not path.exists() or path.is_symlink() or not path.resolve(strict=True).is_relative_to(root):
            raise ValueError(f'Unsafe/missing tracked input: {path}')
        original = path.read_bytes()
        source = original.decode('utf-8', errors='surrogateescape')
        if relative.suffix in ('.cpp', '.h', '.hpp', '.inl', '.json'):
            changed = migrate_cpp(source)
        elif relative.suffix == '.py':
            changed = python_source(source)
        elif relative.suffix == '.cmake' or path.name == 'CMakeLists.txt':
            changed = cmake_source(source)
        elif relative.suffix == '.md':
            changed = markdown_source(source)
        else:
            changed = source
        changed = paths(changed, relative, renames)
        encoded = changed.encode('utf-8', errors='surrogateescape')
        if encoded != original:
            changes.append((path, original, encoded))
            print(relative.as_posix())
    print(f'{len(changes)} tracked embedded-source/path updates; {"WRITE" if args.write else "DRY RUN"}')
    if args.write:
        for path, original, updated in changes:
            if path.read_bytes() != original:
                raise ValueError(f'Concurrent edit: {path}')
            path.write_bytes(updated)


if __name__ == '__main__':
    main()
