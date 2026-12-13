"""Stage regenerated Std reference names, preserving non-reference content.

Dry-run by default. Generated replacements must already be present and have
the canonical module name and source path before any old index path is removed.
"""
import argparse
import json
from pathlib import Path
import subprocess

from std_names import FILES


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    directory = root / 'docs/reference/std'
    indexed = set(subprocess.check_output(['git', 'ls-files', '-z'], cwd=root).decode().split('\0'))
    for old, new in FILES.items():
        source, target = directory / f'{old}.json', directory / f'{new}.json'
        relative = source.relative_to(root).as_posix()
        if relative not in indexed:
            continue
        document = json.loads(target.read_bytes())
        if document.get('name') != new or document.get('sourcePath') != f'std/{new}.wio':
            raise ValueError(f'Unqualified replacement: {target}')
        if any(path.is_symlink() or not path.resolve().is_relative_to(directory) for path in (source, target)):
            raise ValueError(f'Unsafe reference path: {source}')
        print(f'{source.name} -> {target.name}')
        if not args.write:
            continue
        destination = target.relative_to(root).as_posix()
        if old.casefold() == new.casefold():
            temporary = source.with_name(source.name + '.case-move')
            if temporary.exists():
                raise ValueError(f'Existing temporary path: {temporary}')
            staging = temporary.relative_to(root).as_posix()
            subprocess.run(['git', 'mv', relative, staging], cwd=root, check=True)
            subprocess.run(['git', 'mv', staging, destination], cwd=root, check=True)
        else:
            # A renamed module (fs -> FileSystem) has a separately generated
            # replacement. Remove only its obsolete generated reference file.
            subprocess.run(['git', 'rm', '-f', '--', relative], cwd=root, check=True)
            subprocess.run(['git', 'add', '--', destination], cwd=root, check=True)


if __name__ == '__main__':
    main()
