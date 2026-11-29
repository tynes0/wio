"""Validate paired reference pages and optionally analyze complete Wio examples."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--examples', action='store_true')
    parser.add_argument('--wio', type=Path)
    parser.add_argument('--allow-incomplete', action='store_true')
    args = parser.parse_args()
    catalog = json.loads((ROOT / 'docs/reference/catalog.json').read_text(encoding='utf-8'))
    count = 0
    examples = {}
    missing = []
    for _, name, _, _, _ in catalog['documents']:
        paired = []
        for locale in catalog['locales']:
            path = ROOT / f'docs/{locale}/{name}.md'
            if not path.exists():
                missing.append(str(path.relative_to(ROOT)))
                continue
            content = path.read_text(encoding='utf-8')
            assert content.startswith('# '), path
            assert content.count('```') % 2 == 0, path
            fences = re.findall(r'```wio\n([\s\S]*?)\n```', content)
            paired.append(fences)
            for index, code in enumerate(fences):
                if re.search(r'(?:async\s+)?fn\s+Entry\s*\(|^application\s', code, re.M):
                    examples[(name, index)] = code
            count += 1
        if len(paired) == 2:
            assert paired[0] == paired[1], f'{name}: translated code changed'
    if missing:
        print('Missing:', ', '.join(missing))
        if not args.allow_incomplete:
            raise SystemExit(1)
    print(f'{count} pages; {len(examples)} complete, language-identical examples')
    if args.examples:
        if not args.wio:
            parser.error('--examples requires --wio')
        environment = os.environ.copy()
        environment['WIO_ROOT'] = str(ROOT)
        failures = []
        with tempfile.TemporaryDirectory(prefix='wio-docs-') as directory:
            for (name, index), code in examples.items():
                path = Path(directory) / f'{name}-{index}.wio'
                path.write_text(code + '\n', encoding='utf-8')
                result = subprocess.run([str(args.wio.resolve()), 'file', 'check', str(path)],
                                        cwd=ROOT, env=environment, capture_output=True,
                                        text=True, encoding='utf-8', errors='replace', timeout=60)
                if result.returncode:
                    failures.append(f'{name}/{index}: {result.stdout}\n{result.stderr}')
                else:
                    print(f'PASS {name}/{index}')
        if failures:
            print('\n'.join(failures))
            raise SystemExit(1)


if __name__ == '__main__':
    main()
