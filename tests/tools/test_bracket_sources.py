"""Guard maintained sources and the actual output of the project generator."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools/migration'))
from std_names import tokens


def check_source(path):
    source = path.read_text(encoding='utf-8-sig')
    for token in tokens(source):
        if token.text in ('@', 'with'):
            line = source.count('\n', 0, token.start) + 1
            raise AssertionError(f'{path}:{line}: legacy attachment {token.text!r}')
    return source


def check_templates(wio, scratch):
    templates = {
        'wio-native-app': ['using cpp::header("native_math.h");',
                           '[Native, CppName(native_math::Multiply)]'],
        'wio-module': ['[Export, CppName(WioAddNumbers)]'],
        'hybrid-module': ['[ModuleApiVersion]', '[ModuleLoad]', '[ModuleUpdate]', '[ModuleUnload]',
                          '[Export, Command("counter.get"), CppName(WioGetCounter)]',
                          '[Export, Command("counter.add"), CppName(WioAddToCounter)]',
                          '[Export, Event("game.tick"), CppName(WioApplyScriptTick)]'],
    }
    scratch.mkdir(parents=True, exist_ok=True)
    for template, attributes in templates.items():
        with tempfile.TemporaryDirectory(dir=scratch) as work:
            project = Path(work) / 'BracketExample'
            subprocess.run([wio, 'project', 'new', project.name, '--template', template,
                            '--output-dir', work], cwd=work, check=True)
            source = '\n'.join(check_source(path) for path in project.rglob('*.wio'))
            for attribute in attributes:
                if attribute + '\n' not in source:
                    raise AssertionError(f'{template}: expected separate {attribute} line:\n{source}')
            subprocess.run([wio, 'project', 'check', '--project', project], cwd=work, check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--wio', type=Path)
    parser.add_argument('--scratch', type=Path)
    args = parser.parse_args()
    if args.wio:
        if not args.scratch:
            parser.error('--wio requires --scratch')
        os.environ.setdefault('WIO_ROOT', str(ROOT))
        check_templates(args.wio.resolve(), args.scratch.resolve())
    else:
        # Exclude parser/diagnostic fixtures and any untracked user projects.
        files = subprocess.check_output(
            ['git', 'ls-files', '-z', '--', 'std', 'cli', 'scripts', 'tools', 'vm/stdlib',
             'examples', 'playground', 'docs/reference/examples'], cwd=ROOT)
        paths = [ROOT / os.fsdecode(item) for item in files.split(b'\0') if item.endswith(b'.wio')]
        if not paths:
            raise AssertionError('No maintained Wio sources found')
        for path in paths:
            check_source(path)
        print(f'Checked {len(paths)} maintained Wio sources')
