"""Check real CLI phase stops using compiler-owned trace events and artifacts."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument('--wio', required=True, type=Path)
parser.add_argument('--source-root', required=True, type=Path)
parser.add_argument('--scratch', required=True, type=Path)
args = parser.parse_args()
args.scratch.mkdir(parents=True, exist_ok=True)
root = Path(tempfile.mkdtemp(prefix='stages-', dir=args.scratch.resolve()))
environment = os.environ.copy()
environment['WIO_ROOT'] = str(args.source_root.resolve())
rows = []


def run(mode, flags, required, forbidden, output_kind=None, invalid=False):
    case = root / mode
    case.mkdir()
    source = case / 'main.wio'
    source.write_text('fn Entry() -> i32 { return ' + ('missing' if invalid else '0') + '; }\n')
    profile = case / 'profile.json'
    output = case / ('app.exe' if os.name == 'nt' else 'app')
    command = [str(args.wio.resolve()), str(source), '--no-builtin', '--profile-compiler',
               str(profile), '--output', str(output), *flags]
    completed = subprocess.run(command, cwd=case, env=environment, text=True,
                               encoding='utf-8', errors='replace', capture_output=True, timeout=120)
    (case / 'stdout.txt').write_text(completed.stdout, encoding='utf-8')
    (case / 'stderr.txt').write_text(completed.stderr, encoding='utf-8')
    rows.append({'mode': mode, 'command': command, 'exit': completed.returncode})
    (root / 'commands.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
    assert (completed.returncode != 0) == invalid, (mode, completed.stdout, completed.stderr)
    events = json.loads(profile.read_text(encoding='utf-8'))['traceEvents']
    names = {event.get('name') for event in events}
    assert set(required) <= names, (mode, 'missing stages', set(required) - names)
    assert not (set(forbidden) & names), (mode, 'unexpected stages', set(forbidden) & names)
    if output_kind != 'native':
        assert not output.exists(), (mode, 'unexpected executable')
    if output_kind != 'cpp':
        assert not list(case.glob('*.cpp')), (mode, 'unexpected C++ emission')
    if output_kind == 'native':
        assert output.is_file(), 'native build did not publish an artifact'
        executed = subprocess.run([str(output)], cwd=case, env=environment, timeout=30)
        assert executed.returncode == 0
    print(mode, 'passed', flush=True)


native = ['Backend.NativeCompiler', 'Native.PreprocessProbe', 'Native.ToolchainProbe']
run('analysis', ['--dry-run'], ['Semantic.Total'], ['WIR.Typed.Build', 'WIR.Lower', 'Backend.Cpp.Generate', *native])
run('typed', ['--emit-typed-wir'], ['WIR.Typed.Build', 'WIR.Typed.Verify'], ['WIR.Lower', 'Backend.Cpp.Generate', *native])
run('lowered', ['--emit-lowered-wir'], ['WIR.Typed.Build', 'WIR.Lower'], ['Backend.Cpp.Generate', *native])
run('bytecode', ['--emit-bytecode'], ['WIR.Typed.Build', 'WIR.Lower'], ['Backend.Cpp.Generate', *native])
run('cpp', ['--emit-cpp'], ['WIR.Typed.Build', 'WIR.Lower', 'Backend.Cpp.Generate'], native, 'cpp')
run('invalid', ['--emit-bytecode'], ['Semantic.Total'], ['WIR.Typed.Build', 'WIR.Lower', 'Backend.Cpp.Generate', *native], invalid=True)
run('native', [], ['WIR.Typed.Build', 'WIR.Lower', 'Backend.Cpp.Generate', 'Backend.NativeCompiler'], [], 'native')
print('CLI phase-boundary acceptance passed; evidence:', root)
