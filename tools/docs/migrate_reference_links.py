"""Repair links to retired public docs; dry-run by default.

Only repository Markdown links are rewritten. Historical release/spec links
retain their immutable source, while user-guide links move to topic chapters.
Planning text, benchmark history and implementation sources are never rewritten.
"""
import argparse
import json
from pathlib import Path
import posixpath
import re
import subprocess
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[2]
LINK = re.compile(r'(?P<lead>\]\()(?P<target><[^>]+>|[^\s)]+)(?P<tail>\))')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    manifest = json.loads((ROOT / 'docs/reference/retired.json').read_text(encoding='utf-8'))
    retired = {item['path']: item for item in manifest['retired']}
    paths = subprocess.check_output(['git', 'ls-files', '-co', '--exclude-standard', '*.md'], cwd=ROOT).decode().splitlines()
    changed = 0
    for relative in sorted(set(paths)):
        path = ROOT / relative
        if not path.is_file():
            continue
        source = path.read_text(encoding='utf-8-sig')

        def replace(match):
            target = match['target'].strip('<>')
            url = urlsplit(target)
            if url.scheme or url.netloc or not url.path:
                return match.group()
            resolved = posixpath.normpath(posixpath.join(posixpath.dirname(relative), unquote(url.path)))
            item = retired.get(resolved)
            if not item:
                return match.group()
            if '_RELEASE_NOTES' in resolved or '/spec/' in resolved:
                destination = item['history'] + ('#' + url.fragment if url.fragment else '')
            else:
                destination = posixpath.relpath(item['replacement'][0], posixpath.dirname(relative) or '.')
            return match['lead'] + destination + match['tail']

        updated = LINK.sub(replace, source)
        if updated != source:
            changed += 1
            print(('WRITE ' if args.write else 'WOULD UPDATE ') + relative)
            if args.write:
                path.write_text(updated, encoding='utf-8')
    print(f'{changed} Markdown files; {"written" if args.write else "dry run"}.')


if __name__ == '__main__':
    main()
