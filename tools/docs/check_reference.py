"""Validate paired reference pages and optionally analyze complete Wio examples."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[2]


def check_links(path, content):
    """Local reference links must exist; code and external URLs are not fetched."""
    text = re.sub(r'```[\s\S]*?```', '', content)
    for target in re.findall(r'\]\(([^\s)]+)\)', text):
        parsed = urlsplit(target.strip('<>'))
        if parsed.scheme or parsed.netloc or not parsed.path:
            continue
        destination = (path.parent / unquote(parsed.path)).resolve()
        assert destination.is_relative_to(ROOT), f'{path}: link escapes repository: {target}'
        assert destination.exists(), f'{path}: missing link: {target}'


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--examples', action='store_true')
    parser.add_argument('--wio', type=Path)
    parser.add_argument('--allow-incomplete', action='store_true')
    args = parser.parse_args()
    catalog = json.loads((ROOT / 'docs/reference/catalog.json').read_text(encoding='utf-8'))
    redirects = json.loads((ROOT / 'docs/reference/redirects.json').read_text(encoding='utf-8'))
    document_ids = {row[0] for row in catalog['documents']}
    for mapping in ('aliases', 'paths'):
        for key, target in redirects[mapping].items():
            assert target in document_ids, f'Unknown {mapping} target: {key} -> {target}'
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
            check_links(path, content)
            fences = re.findall(r'```wio\n([\s\S]*?)\n```', content)
            paired.append(fences)
            for index, code in enumerate(fences):
                if re.search(r'(?:async\s+)?fn\s+Entry\s*\(|^application\s', code, re.M):
                    examples[(name, index)] = code
            count += 1
        if len(paired) == 2:
            assert paired[0] == paired[1], f'{name}: translated code changed'
        heading_counts = [len(re.findall(r'^#{1,6} ', (ROOT / f'docs/{locale}/{name}.md').read_text(encoding='utf-8'), re.M)) for locale in catalog['locales']]
        assert len(set(heading_counts)) == 1, f'{name}: translated heading structure differs'
    if missing:
        print('Missing:', ', '.join(missing))
        if not args.allow_incomplete:
            raise SystemExit(1)
    for path in (ROOT / 'docs/reference/examples').glob('*.wio'):
        examples[(f'std-{path.stem}', 0)] = path.read_text(encoding='utf-8')
    retired = json.loads((ROOT / 'docs/reference/retired.json').read_text(encoding='utf-8'))['retired']
    for item in retired:
        assert not (ROOT / item['path']).exists(), item['path']
        for replacement in item['replacement']:
            assert (ROOT / replacement).exists(), replacement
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
                # These are complete runnable examples, not library fragments.
                # Application lifecycle roots require the executable context.
                result = subprocess.run([str(args.wio.resolve()), 'file', 'check', str(path), '--target', 'exe'],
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
