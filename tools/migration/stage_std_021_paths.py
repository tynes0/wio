"""Stage reviewed 0.21 case-only renames without changing Git case settings.

Dry-run by default. Only paths in the fixed migration registry are touched.
No branch, commit, stash, user source, or unrelated index entry is reset.
"""
import argparse
import json
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    registry = json.loads(Path(__file__).with_name('Std021Paths.json').read_bytes())
    indexed = set(subprocess.check_output(['git', 'ls-files', '-z'], cwd=root).decode().split('\0'))
    for old, new in registry.items():
        source, destination = root / old, root / new
        for path in (source, destination):
            if '..' in path.parts or not path.resolve().is_relative_to(root):
                raise ValueError(f'Unsafe indexed migration path: {path}')
        if old not in indexed or new in indexed:
            continue
        if not destination.is_file() or destination.is_symlink():
            raise ValueError(f'Missing migrated source: {destination}')
        if destination.name not in {path.name for path in destination.parent.iterdir()}:
            raise ValueError(f'Incorrect on-disk case: {destination}')
        print(f'{old} -> {new}')
        if not args.write:
            continue
        if old.casefold() == new.casefold():
            temporary = source.with_name(source.name + '.git-case-move')
            if temporary.exists():
                raise ValueError(f'Existing temporary path: {temporary}')
            relative = temporary.relative_to(root).as_posix()
            subprocess.run(['git', 'mv', old, relative], cwd=root, check=True)
            try:
                subprocess.run(['git', 'mv', relative, new], cwd=root, check=True)
            except Exception:
                subprocess.run(['git', 'mv', relative, new], cwd=root, check=True)
                raise
        else:
            subprocess.run(['git', 'add', '-A', '--', old, new], cwd=root, check=True)


if __name__ == '__main__':
    main()
