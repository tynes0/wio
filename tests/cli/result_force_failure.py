"""Force-call failures terminate both backends without inventing a payload."""
import argparse
import os
from pathlib import Path
import subprocess
import sys

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--wio', type=Path, required=True)
parser.add_argument('--root', type=Path, required=True)
parser.add_argument('--output', type=Path, required=True)
args = parser.parse_args()
wio = args.wio.resolve(strict=True)
root = args.root.resolve(strict=True)
output = args.output.resolve()
output.mkdir(parents=True, exist_ok=True)
environment = os.environ.copy()
environment['WIO_ROOT'] = str(root)


def run(command, success=True, message=None):
    result = subprocess.run([str(part) for part in command], cwd=output, env=environment,
                            capture_output=True, encoding='utf-8', errors='replace', timeout=180)
    text = result.stdout + result.stderr
    if success:
        assert result.returncode == 0, text
    else:
        assert result.returncode != 0, f'Force-call failure returned success: {text}'
        assert message in text, text
        assert 'unreachable-after-result-panic' not in text, text
    return result


suffix = '.dll' if os.name == 'nt' else '.dylib' if sys.platform == 'darwin' else '.so'
for name, message in (
    ('std_result_force_failure', 'force: expected-result-panic'),
    ('std_result_force_empty_failure', 'Result<T> does not contain a success value.'),
):
    source = root / 'tests' / (name + '.wio')
    native = output / (name + ('.exe' if os.name == 'nt' else ''))
    library = output / (name + suffix)
    bytecode = output / (name + '.wiob')
    run([wio, source, '--target', 'exe', '--output', native])
    run([native], success=False, message=message)
    run([wio, source, '--target', 'shared', '--native-bridge-only', '--output', library,
         '--bytecode-sidecar', bytecode])
    run([wio, '--vm-run-bytecode', bytecode, '--native-library', library], success=False, message=message)
print('PASS native/VM forced Result failure preserves message and stops execution')
