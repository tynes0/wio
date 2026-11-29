"""Capture read-only CLI help and render a bilingual option reference.

The checked-in snapshot is functional documentation data, not test evidence.
Rendering never executes Wio; --capture refreshes it from an explicit binary.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
COMMANDS = ['project new', 'project describe', 'project check', 'project build',
            'project run', 'project test', 'project package', 'build', 'test',
            'bind new', 'bind import', 'env print', 'env setup', 'env status',
            'env remove', 'env doctor', 'package', 'perf smoke',
            'migrate attributes', 'migrate applications', 'file run', 'file check',
            'file tokens', 'file ast', 'file typed-wir', 'file lowered-wir',
            'file bytecode', 'file disassemble']
SNAPSHOT = ROOT / 'docs/reference/cli.json'


def options(help_text):
    found = []
    for line in help_text.splitlines():
        match = re.match(r'^\s+(-\S.*?)\s{2,}(.+?)\s*$', line)
        if match:
            found.append({'spelling': match[1], 'description': match[2], 'repeatable': False})
        elif '[Multi-value]' in line and found:
            found[-1]['repeatable'] = True
    return found


def capture(wio):
    def run(arguments):
        result = subprocess.run([str(wio), *arguments], cwd=ROOT, capture_output=True,
                                text=True, encoding='utf-8', errors='replace', timeout=20)
        if result.returncode:
            raise RuntimeError(f'Help capture failed: {arguments}: {result.stderr}')
        return result.stdout
    version = run(['--version']).strip()
    commands = [{'name': command, 'options': options(run([*command.split(), '--help']))}
                for command in COMMANDS]
    for command in commands:
        for row in command['options']:
            if row['spelling'].split()[0] in {'--arg', '--backend-arg'}:
                row['repeatable'] = True
        if command['name'].startswith('migrate ') and not command['options']:
            command['options'] = [
                {'spelling': '--check', 'description': 'Report legacy syntax without modifying source.', 'repeatable': False},
                {'spelling': '--write', 'description': 'Rewrite supported legacy syntax in place; review the diff.', 'repeatable': False}]
    compiler = options(run(['docs/reference/projects/interop-lab/wio/module.wio', '--help']))
    SNAPSHOT.write_text(json.dumps({'schemaVersion': 1, 'baseline': version,
                                   'commands': commands, 'compilerOptions': compiler},
                                  ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def render():
    from cli_translations import TURKISH
    data = json.loads(SNAPSHOT.read_text(encoding='utf-8'))
    descriptions = {row['description'] for command in data['commands'] for row in command['options']}
    descriptions.update(row['description'] for row in data['compilerOptions'])
    missing = sorted(descriptions - TURKISH.keys())
    if missing:
        raise ValueError('Unreviewed CLI translations: ' + repr(missing))
    for locale in ('en', 'tr'):
        english = locale == 'en'
        lines = [('# Command options and compiler switches' if english else '# Komut seçenekleri ve derleyici anahtarları'), '',
                 ('These tables list the installed CLI option surface. Read [CLI workflows](cli.md) and '
                  '[project settings](projects.md) for defaults, conflicts and manifest resolution. '
                  'A spelling accepted by a parser does not waive a command-specific validation rule.' if english else
                  'Bu tablolar kurulu CLI seçeneklerini listeler. Varsayılanlar, çakışmalar ve manifest çözümü için '
                  '[CLI akışlarını](cli.md) ve [proje ayarlarını](projects.md) okuyun. Parser bir yazımı kabul etse '
                  'bile komuta özel doğrulama kuralı kaldırılmaz.'), '',
                 ('Direct compiler switches belong after a source filename. File commands forward supported compiler '
                  'arguments; project commands use their own tables and manifest. In particular, --single-file ignores '
                  'user imports and is not a replacement for checking a library in its project context.' if english else
                  'Doğrudan derleyici anahtarları kaynak dosya adından sonra gelir. File komutları desteklenen derleyici '
                  'argümanlarını aktarır; project komutları kendi tablolarını ve manifesti kullanır. Özellikle --single-file '
                  'kullanıcı importlarını yok sayar; kütüphaneyi proje bağlamında denetlemenin yerine geçmez.'), '']
        def table(rows):
            lines.extend(['| ' + ('Option | Meaning | Repeatable' if english else 'Seçenek | Anlamı | Tekrarlanır') + ' |',
                          '| --- | --- | --- |'])
            for row in rows:
                description = row['description'] if english else TURKISH[row['description']]
                lines.append(f'| `{row["spelling"]}` | {description.replace("|", " / ")} | '
                             + (('Yes' if english else 'Evet') if row['repeatable'] else '—') + ' |')
            lines.append('')
        for command in data['commands']:
            lines.extend(['## wio ' + command['name'], ''])
            if command['options']:
                table(command['options'])
            else:
                lines.extend([('Uses the [file-command syntax](cli.md) and supported compiler arguments below.' if english else
                               '[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.'), ''])
        lines.extend(['## ' + ('Direct compiler options' if english else 'Doğrudan derleyici seçenekleri'), ''])
        table(data['compilerOptions'])
        lines.extend(['## ' + ('Defaults and validation' if english else 'Varsayılanlar ve doğrulama'), '',
                      ('The project manifest supplies configuration, entry, output and native dependencies. Explicit overrides '
                       'take precedence only where the command accepts them. Select one emission mode; --run requires an executable. '
                       '--native-bridge-only requires a paired bytecode sidecar and shared target. Repeated backend/include/link '
                       'arguments are individual argv items, not shell command strings. --dry-run is an inspection/build mode; '
                       'use file check/project check for the analysis-only contract. Native adapter internals are advanced build '
                       'controls, not a promise that an arbitrary stale DLL can be reused.' if english else
                       'Proje manifesti config, giriş, çıktı ve native bağımlılıkları sağlar. Açık override yalnızca komut '
                       'kabul ediyorsa önceliklidir. Tek emission modu seçin; --run executable ister. --native-bridge-only '
                       'eşlenmiş bytecode sidecar ve shared hedef ister. Tekrarlı backend/include/link argümanları shell komut '
                       'stringleri değil ayrı argv öğeleridir. --dry-run inceleme/derleme modudur; yalnızca analiz sözleşmesi '
                       'için file check/project check kullanın. Native adapter ayrıntıları ileri derleme kontrolleridir; '
                       'keyfî eski DLL tekrar kullanılabilir vaadi değildir.'), ''])
        (ROOT / f'docs/{locale}/cli-options.md').write_text('\n'.join(lines), encoding='utf-8')
    print(f'{len(data["commands"])} command forms; {len(descriptions)} reviewed option descriptions')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--capture', action='store_true')
    parser.add_argument('--capture-only', action='store_true')
    parser.add_argument('--wio', type=Path)
    arguments = parser.parse_args()
    if arguments.capture or arguments.capture_only:
        if not arguments.wio:
            parser.error('--capture requires --wio')
        capture(arguments.wio.resolve())
    if not arguments.capture_only:
        render()
