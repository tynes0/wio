"""Migrate Wio references in explicitly selected web/editor source repositories.

Tracked textual sources only; dry-run by default. This does not reinterpret JS
or JSON escapes, change C++ std types, rewrite release records, or touch generated
content/dependencies. Import aliases remain author-selected identifiers.
"""
import argparse
from pathlib import Path
import re
import subprocess

from std_names import FILES, REALMS, TYPE_PATHS


def migrate_references(source):
    modules = '|'.join(re.escape(name) for name in sorted(REALMS, key=len, reverse=True))

    def qualified(match):
        module, name = match.group(1, 2)
        public = TYPE_PATHS.get((module, name))
        if public:
            return 'Std::' + public
        return 'Std::' + REALMS[module] + '::' + name

    source = re.sub(r'(?<![\w:])(?:std|Std)::(' + modules + r')::([A-Z]\w*|box\b)', qualified, source)
    source = re.sub(r'(?<![\w:])std::([A-Z]\w*)', r'Std::\1', source)
    source = re.sub(r'(?:\b|(?<=\\n))use\s+(?:std|Std)::([A-Za-z_]\w*)',
                    lambda match: 'use Std::' + FILES.get(match.group(1), match.group(1)), source)
    return source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    names = subprocess.check_output(['git', 'ls-files', '-z'], cwd=root).decode().split('\0')
    planned = []
    for name in filter(None, names):
        relative = Path(name)
        if relative.suffix not in ('.js', '.jsx', '.json', '.md', '.mjs') or any(
                part in {'.git', 'node_modules', 'dist', 'content', 'releases', 'evidence'} for part in relative.parts):
            continue
        path = root / relative
        if path.is_symlink() or not path.resolve(strict=True).is_relative_to(root):
            raise ValueError(f'Unsafe consumer path: {path}')
        original = path.read_bytes()
        updated = migrate_references(original.decode('utf-8')).encode('utf-8')
        if original != updated:
            print(name)
            planned.append((path, original, updated))
    print(f'{len(planned)} consumer references; {"WRITE" if args.write else "DRY RUN"}')
    if args.write:
        for path, original, updated in planned:
            if path.read_bytes() != original:
                raise ValueError(f'Concurrent edit: {path}')
            path.write_bytes(updated)


if __name__ == '__main__':
    main()
