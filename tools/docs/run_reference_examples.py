"""Execute new documentation programs on native and VM without rebuilding Wio.

Programs are namespace-isolated in a generated batch to avoid dozens of identical
std C++ compilations. Application programs keep their own synthesized entry.
Exit status is checked for every case. Stdout containing executable paths or OS
observations is not falsely treated as a same-input numeric parity benchmark.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

from check_reference import ROOT


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--wio', type=Path, required=True)
    parser.add_argument('--runner', type=Path, required=True)
    parser.add_argument('--scratch', type=Path, required=True)
    parser.add_argument('--only', default='')
    parser.add_argument('--source', type=Path, action='append', default=[],
                        help='Run only explicit reference/reproducer files instead of collecting the handbook')
    parser.add_argument('--vm-only', action='store_true', help='Skip native execution already qualified in a prior run')
    args = parser.parse_args()
    environment = os.environ.copy()
    environment['WIO_ROOT'] = str(ROOT)
    cases = {}
    for path in sorted((ROOT / 'docs/en').glob('*.md')):
        for index, code in enumerate(re.findall(r'```wio\n([\s\S]*?)\n```', path.read_text(encoding='utf-8'))):
            if re.search(r'(?:async\s+)?fn\s+Entry\s*\(|^application\s', code, re.M):
                cases[f'{path.stem}_{index}'] = code
    for path in sorted((ROOT / 'docs/reference/examples').glob('*.wio')):
        cases['std_' + path.stem] = path.read_text(encoding='utf-8')
    if args.source:
        cases = {path.stem: path.read_text(encoding='utf-8') for path in args.source}
    if args.only:
        cases = {name: code for name, code in cases.items() if re.search(args.only, name)}
    if not cases:
        raise SystemExit('No documentation cases selected')
    imports, bodies, calls, applications = {'use std::console;'}, [], [], []
    for number, (name, code) in enumerate(cases.items()):
        if re.search(r'^application\s', code, re.M):
            applications.append((name, code))
            continue
        imports.update(re.findall(r'^use\s+[^;]+;', code, re.M))
        body = re.sub(r'^use\s+[^;]+;\s*', '', code, flags=re.M)
        asynchronous = bool(re.search(r'async\s+fn\s+Entry\s*\(', body))
        body = re.sub(r'\bEntry(?=\s*\()', 'Run', body)
        realm = f'DocCase{number}'
        bodies.append(f'realm {realm} {{\n{body}\n}}')
        entry_arguments = '[]' if re.search(r'fn\s+Entry\s*\(\s*args\s*:', code) else ''
        call = f'{realm}::Run({entry_arguments})'
        if asynchronous:
            call = f'std::async::BlockOn<i32>({call})'
        calls.append(f'    let result{number} = {call};\n'
                     f'    std::console::PrintLine!($"{name}: ${{result{number}}}");\n'
                     f'    if (result{number} != 0) return {number + 1};')
    units = []
    if bodies:
        batch = '\n'.join(sorted(imports)) + '\n\n' + '\n\n'.join(bodies)
        batch += '\n\nfn Entry() -> i32 {\n' + '\n'.join(calls) + '\n    return 0;\n}\n'
        units.append(('batch', batch))
    units.extend(applications)
    args.scratch.mkdir(parents=True, exist_ok=True)

    def run(command, timeout=300):
        result = subprocess.run(list(map(str, command)), cwd=ROOT, env=environment,
                                capture_output=True, timeout=timeout)
        if result.returncode:
            raise RuntimeError(f'{command}\n{result.stdout.decode(errors="replace")}\n{result.stderr.decode(errors="replace")}')
        return result.stdout.decode(errors='replace')

    with tempfile.TemporaryDirectory(prefix='docs-runtime-', dir=args.scratch) as directory:
        work = Path(directory)
        for name, code in units:
            source = work / (name + '.wio')
            source.write_text(code, encoding='utf-8')
            native = work / (name + '.exe')
            library = work / (name + '.dll')
            bytecode = work / (name + '.wiob')
            common = [args.wio.resolve(), source, '--backend-arg', '-O0']
            if not args.vm_only:
                print(f'Compile native: {name} ({len(cases)} selected source programs)', flush=True)
                run([*common, '--target', 'exe', '--output', native])
                print(run([native]), flush=True)
            print(f'Compile VM adapter: {name}', flush=True)
            run([*common, '--target', 'shared', '--output', library,
                 '--native-bridge-only', '--bytecode-sidecar', bytecode])
            print(run([args.runner.resolve(), bytecode, '--native-library', library,
                       '--instruction-limit', '500000000']), flush=True)
    print(f'PASS: {len(cases)} documentation source programs on {"VM" if args.vm_only else "native and VM"}', flush=True)


if __name__ == '__main__':
    main()
