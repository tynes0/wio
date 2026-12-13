"""Real frontend checks for canonical std spelling, without invoking C++."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--wio', type=Path, required=True)
    parser.add_argument('--root', type=Path, required=True)
    parser.add_argument('--scratch', type=Path, required=True)
    args = parser.parse_args()
    environment = os.environ.copy()
    environment['WIO_ROOT'] = str(args.root.resolve())
    args.scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='std-spelling-', dir=args.scratch) as temporary:
        directory = Path(temporary)
        for module, success in [('Std::Console', True), ('std::console', False),
                                ('std::Console', False), ('Std::console', False), ('Std::CONSOLE', False)]:
            source = directory / 'consumer.wio'
            source.write_text(f'use {module};\nfn Entry() -> i32 {{ return 0; }}\n', encoding='utf-8')
            result = subprocess.run([str(args.wio.resolve()), str(source), '--dry-run'],
                                    cwd=args.root, env=environment, capture_output=True, timeout=30)
            output = (result.stdout + result.stderr).decode(errors='replace')
            if (result.returncode == 0) != success:
                raise AssertionError(f'{module}: exit {result.returncode}\n{output}')
            if not success and 'Std' not in output and 'console' not in output and 'CONSOLE' not in output:
                raise AssertionError(f'Import error lost the requested module: {output}')
        # PascalCase is our std/tool convention, not a user filename restriction.
        (directory / 'lowercase.wio').write_text('fn Answer() -> i32 { return 42; }\n', encoding='utf-8')
        source.write_text('use lowercase;\nfn Entry() -> i32 { return Answer() - 42; }\n', encoding='utf-8')
        result = subprocess.run([str(args.wio.resolve()), str(source), '--dry-run'],
                                cwd=args.root, env=environment, capture_output=True, timeout=30)
        if result.returncode:
            raise AssertionError((result.stdout + result.stderr).decode(errors='replace'))
        cases = [
            ('reimported facade', 'use Std::Vector as Vectors;\nuse Std::Vector as Vectors;\n'
             'fn Entry() -> i32 { let point: Vectors::Vector2 = Std::Vector2(3.0f64, 4.0f64); return 0; }', True),
            ('wildcard facade', 'use Std::Vector::*;\n'
             'fn Entry() -> i32 { let point = Vector2(3.0f64, 4.0f64); return 0; }', True),
            ('dependency isolation', 'use Std::Meta;\nuse Std::Vector as Vectors;\n'
             'fn Entry() -> i32 { let leaked = Vectors::Types<i32>(); return 0; }', False),
            ('alias collision', 'realm Vectors { fn Other() {} }\nuse Std::Vector as Vectors;\n'
             'fn Entry() -> i32 { return 0; }', False),
        ]
        for name, code, success in cases:
            source.write_text(code + '\n', encoding='utf-8')
            result = subprocess.run([str(args.wio.resolve()), str(source), '--dry-run'],
                                    cwd=args.root, env=environment, capture_output=True, timeout=30)
            if (result.returncode == 0) != success:
                raise AssertionError(f'{name}: {(result.stdout + result.stderr).decode(errors="replace")}')
        if list(directory.glob('*.cpp')):
            raise AssertionError('Frontend-only spelling checks unexpectedly generated C++')
    print('canonical Std spelling and user filename independence: passed')


if __name__ == '__main__':
    main()
