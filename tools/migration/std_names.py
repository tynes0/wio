"""Auditable, token-aware 0.21 Std migration. Dry-run by default; tracked sources only.

This is a contributor migration helper, not a second compiler or a CLI runtime
dependency. Native C++ names, ordinary literals/comments and release history are
not rewritten. Interpolation expressions are source, not literal contents.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
MODULES = (
    'algorithms assert async attribute benchmark bigint binary buffer builders chars collections '
    'compression concurrency config console convert csv encoding environment event fs geometry hash '
    'heap io iterator json localization log math meta mime net numeric option os path platform process '
    'queue random range reflect regex resource result semver serialization sets sort span statistics '
    'stream strings time traits tuple unicode uuid vector'
).split()


def pascal(value: str) -> str:
    return ''.join(part[:1].upper() + part[1:] for part in value.split('_'))


def different_spelling(left: Path, right: Path) -> bool:
    # WindowsPath equality intentionally ignores case. Filename migration must
    # compare spelling, otherwise Main.wio silently stays main.wio on disk/Git.
    return left.as_posix() != right.as_posix()


FILES = {name: pascal(name) for name in MODULES}
FILES.update(fs='FileSystem', bigint='BigInt', semver='SemVer')
REALMS = dict(FILES)
REALMS.update(buffer='Buffers', event='Events', option='Options', process='Processes',
              queue='Queues', random='RandomEngines', regex='RegularExpressions',
              result='Results', span='Spans', tuple='Tuples', vector_internal='VectorInternal', detail='Detail',
              vector2='Vector2Math', vector3='Vector3Math', vector4='Vector4Math')

# Public facade aliases preserve the existing nominal declaration, layout,
# generic arity and specialization identity. Context-only implementation types
# (for example Json.Parser) are not promoted into the public facade.
EXPORTS = {
    'async': {'Task<T>': 'Task<T>', 'TaskStatus': 'TaskStatus', 'TaskPoll<T>': 'TaskPoll<T>',
              'VoidTaskPoll': 'VoidTaskPoll', 'TaskSelection<T>': 'Selection<T>',
              'CancellationSource': 'CancellationSource', 'AsyncChannel<T>': 'AsyncChannel<T>',
              'AsyncScope': 'Scope', 'Dispatcher': 'Dispatcher', 'TaskGroup<T>': 'TaskGroup<T>',
              'VoidTaskGroup': 'VoidTaskGroup', 'ChannelSendStatus': 'ChannelSendStatus',
              'ChannelReceiveStatus': 'ChannelReceiveStatus', 'ChannelReceivePoll<T>': 'ChannelReceivePoll<T>'},
    'benchmark': {'MemorySnapshot': 'MemorySnapshot', 'AllocationSnapshot': 'AllocationSnapshot',
                  'BenchmarkStatistics': 'Statistics', 'BenchmarkReport': 'Report'},
    'bigint': {'BigInteger': 'BigInteger'}, 'binary': {'BinaryFrame': 'Frame'},
    'builders': {'StringBuilder': 'StringBuilder', 'ByteWriter': 'ByteWriter', 'ByteReader': 'ByteReader',
                 'ReaderErrorCode': 'ReadErrorCode'},
    'buffer': {'ByteBuffer': 'ByteBuffer', 'BytePool': 'BytePool', 'Pool<T>': 'Pool<T>', 'PoolHandle': 'PoolHandle'},
    'collections': {'Array<T>': 'Array<T>', 'Dictionary<K, V>': 'Dictionary<K, V>',
                    'OrderedDictionary<K, V>': 'OrderedDictionary<K, V>'},
    'concurrency': {'Mutex': 'Mutex', 'ConditionVariable': 'ConditionVariable', 'AtomicI64': 'AtomicI64',
                    'Thread': 'Thread', 'CancellationToken': 'CancellationToken', 'Channel<T>': 'Channel<T>',
                    'ThreadGroup': 'TaskGroup', 'BlockingChannel<T>': 'BlockingChannel<T>',
                    'Future<T>': 'Future<T>', 'Promise<T>': 'Promise<T>'},
    'config': {'Ini': 'Ini'},
    'console': {f'Console{name}': name for name in (
        'StatusCode Status ErrorDomain Color Encoding Key Modifiers SpecialKey ErrorInfo '
        'CapabilitiesInfo CursorPositionInfo SizeInfo RectInfo KeyInfo StandardStreamInfo').split()},
    'convert': {'ParseError': 'ParseError'}, 'fs': {'FileSystemError': 'Error', 'FileMetadata': 'MetadataValue'},
    'event': {'Event': 'Event'}, 'geometry': {name: name for name in ('Point', 'Size', 'Rect', 'Color')},
    'heap': {'Box<T>': 'Box<T>'}, 'io': {'File': 'File', 'FileOpenMode': 'OpenMode', 'FileError': 'FileError',
                                     'SeekOrigin': 'SeekOrigin', 'FileReadError': 'ReadError', 'FileWriteError': 'WriteError'},
    'json': {'JsonValue': 'Value', 'JsonKind': 'Kind', 'JsonParseOptions': 'ParseOptions',
             'JsonDuplicateKeyPolicy': 'DuplicateKeyPolicy'},
    'localization': {'Catalog': 'Catalog'}, 'log': {'LogField': 'Field', 'LogLevel': 'Level', 'Logger': 'Logger'},
    'meta': {'Types<Ts...>': 'Types<Ts...>', 'Values<Args...>': 'Values<Args...>'},
    'net': {'Uri': 'Uri', 'Socket': 'Socket', 'Listener': 'Listener', 'Datagram': 'Datagram', 'UdpSocket': 'UdpSocket'},
    'os': {'FileChangeKind': 'FileChangeKind', 'FileChange': 'FileChange', 'FileWatcher': 'FileWatcher'},
    'platform': {'OperatingSystem': 'OperatingSystem', 'Architecture': 'Architecture'},
    'process': {'ProcessError': 'Error', 'ProcessOutput': 'Output', 'ProcessPipeChunk': 'PipeChunk', 'Process': 'Process'},
    'queue': {'Queue<T>': 'Queue<T>'},
    'random': {'Mt19937': 'Mt19937', 'Xoroshiro128Plus': 'Xoroshiro128Plus', 'Lxm': 'Lxm',
               'WichmannHill': 'WichmannHill', 'Random': 'Random'},
    'range': {'IndexRange': 'IndexRange'},
    'regex': {'Regex': 'Regex', 'RegexError': 'Error', 'RegexCapture': 'Capture', 'RegexMatch': 'Match', 'RegexLimits': 'Limits'},
    'resource': {'Borrowed<T>': 'Borrowed<T>', 'Owned<T>': 'Owned<T>'},
    'semver': {'Version': 'Version', 'SemanticVersion': 'SemanticVersion'},
    'serialization': {'Codec<TValue, TWire>': 'Codec<TValue, TWire>'},
    'sets': {'Set<T>': 'Set<T>', 'UnorderedSet<T>': 'UnorderedSet<T>', 'OrderedSet<T>': 'OrderedSet<T>'},
    'span': {'Span': 'Span'}, 'statistics': {'StatisticsSummary': 'Summary'},
    'stream': {'StringWriter': 'StringWriter', 'StringReader': 'StringReader'},
    'tuple': {'Tuple<Args...>': 'Tuple<Args...>'},
}
TYPE_PATHS = {(module, original.split('<')[0]): public.split('<')[0]
              for module, exports in EXPORTS.items() for public, original in exports.items()}
TYPE_PATHS.update({('result', 'Result'): 'Result', ('result', 'Error'): 'ResultError',
                   ('result', 'Unit'): 'ResultUnit', ('result', 'Domain'): 'ResultDomain',
                   ('result', 'UnitResult'): 'UnitResult', ('option', 'Option'): 'Option',
                   ('option', 'Pair'): 'OptionPair', ('heap', 'box'): 'Box',
                   ('collections', 'Queue'): 'Queue', ('collections', 'Set'): 'Set',
                   ('collections', 'UnorderedSet'): 'UnorderedSet', ('collections', 'OrderedSet'): 'OrderedSet'})
TYPE_PATHS.update({('heap', name): name for name in ('ByteBuffer', 'BytePool', 'Pool', 'PoolHandle')})
TYPE_PATHS.update({('vector', name): name for name in ('Vector2', 'Vector3', 'Vector4')})


@dataclass(frozen=True)
class Token:
    text: str
    start: int
    end: int
    kind: str = 'punct'


def tokens(source: str) -> list[Token]:
    result: list[Token] = []

    def string(i: int, quote: str, interpolated: bool) -> int:
        start = i
        i += 1
        while i < len(source):
            if source[i] == '\\':
                i += 2
            elif source[i] == quote:
                result.append(Token('', start, i + 1, 'literal'))
                return i + 1
            elif interpolated and source.startswith('${', i):
                result.append(Token('', start, i, 'literal'))
                result.append(Token('{', i + 1, i + 2))
                i = code(i + 2, True)
                start = i
            else:
                i += 1
        result.append(Token('', start, i, 'literal'))
        return i

    def code(i: int, stop: bool = False) -> int:
        depth = 0
        while i < len(source):
            if source.startswith('//', i):
                end = source.find('\n', i)
                i = len(source) if end < 0 else end
            elif source.startswith('/*', i):
                nesting = 1
                i += 2
                while i < len(source) and nesting:
                    if source.startswith('/*', i):
                        nesting += 1
                        i += 2
                    elif source.startswith('*/', i):
                        nesting -= 1
                        i += 2
                    else:
                        i += 1
            elif source[i] in '\"\'':
                i = string(i, source[i], source[i] == '"' and i > 0 and source[i - 1] == '$')
            elif source[i].isspace():
                i += 1
            elif source[i].isalpha() or source[i] == '_':
                end = i + 1
                while end < len(source) and (source[end].isalnum() or source[end] == '_'):
                    end += 1
                result.append(Token(source[i:end], i, end, 'identifier'))
                i = end
            else:
                width = 2 if source.startswith('::', i) else 1
                text = source[i:i + width]
                result.append(Token(text, i, i + width))
                i += width
                if text == '{':
                    depth += 1
                elif text == '}':
                    if stop and depth == 0:
                        return i
                    depth -= 1
        return i

    code(0)
    return result


def migrate_wio(source: str, standard: bool = False, tool_stems: dict[str, str] | None = None,
                recorded_edits: list[tuple[int, int, str]] | None = None) -> str:
    ts = tokens(source)
    tool_stems = tool_stems or {}
    aliases: dict[str, str] = {}
    alias_modules: dict[str, str] = {}
    import_indices: set[int] = set()
    edits: dict[int, tuple[int, str]] = {}
    protected: set[int] = set()
    mock_standard = any(ts[i].text == 'realm' and ts[i + 1].text in ('std', 'Std')
                        for i in range(len(ts) - 1))

    def edit(t: Token, value: str):
        if value != source[t.start:t.end]:
            edits[t.start] = (t.end, value)

    for i, token in enumerate(ts):
        native_name = token.text == 'CppName' or (
            token.text == 'name' and i >= 2 and ts[i - 1].text == '::' and ts[i - 2].text == 'cpp')
        if native_name and i + 1 < len(ts) and ts[i + 1].text == '(':
            depth = 0
            for j in range(i + 1, len(ts)):
                protected.add(j)
                depth += ts[j].text == '('
                depth -= ts[j].text == ')'
                if depth == 0:
                    break

    for i, token in enumerate(ts):
        if token.text != 'use' or i in protected:
            continue
        j = i + 1
        path: list[Token] = []
        while j < len(ts) and ts[j].text not in ('as', ';'):
            if ts[j].kind == 'identifier':
                path.append(ts[j])
            import_indices.add(j)
            j += 1
        is_std = path and path[0].text in ('std', 'Std')
        module = path[-1].text if path else ''
        if is_std:
            edit(path[0], 'Std')
            for part in path[1:]:
                edit(part, FILES.get(part.text, part.text))
        else:
            for part in path:
                edit(part, tool_stems.get(part.text, part.text))
        if j < len(ts) and ts[j].text == 'as' and j + 1 < len(ts):
            alias = ts[j + 1]
            # Custom aliases belong to their author; avoid creating collisions
            # with generic parameters or user types by title-casing them.
            name = REALMS[module] if alias.text == module and module in REALMS and is_std else alias.text
            aliases[alias.text] = name
            if is_std:
                alias_modules[alias.text] = module
            edit(alias, name)
            import_indices.add(j + 1)

    for i, token in enumerate(ts):
        if i in protected or i in import_indices or token.kind != 'identifier':
            continue
        next_text = ts[i + 1].text if i + 1 < len(ts) else ''
        previous = ts[i - 1].text if i else ''
        if previous == 'realm' and (standard or mock_standard or token.text in ('std', 'tooling_support')):
            edit(token, 'Std' if token.text == 'std' else REALMS.get(token.text, pascal(token.text)))
        if (standard or mock_standard) and token.text == 'box':
            edit(token, 'Box')
        if next_text != '::':
            continue
        if token.text in ('std', 'Std') and previous != '::':
            edit(token, 'Std')
            if i + 2 < len(ts):
                module = ts[i + 2]
                edit(module, REALMS.get(module.text, module.text))
                if not standard and not mock_standard and i + 4 < len(ts) and ts[i + 3].text == '::':
                    public = TYPE_PATHS.get((module.text, ts[i + 4].text))
                    if public:
                        edits.pop(token.start, None)
                        edits.pop(module.start, None)
                        edits[token.start] = (ts[i + 4].end, 'Std::' + public)
        elif token.text in aliases:
            edit(token, aliases[token.text])
            if not standard and not mock_standard and i + 2 < len(ts):
                public = TYPE_PATHS.get((alias_modules.get(token.text, ''), ts[i + 2].text))
                if public:
                    edits[token.start] = (ts[i + 2].end, 'Std::' + public)
        elif (standard or mock_standard) and token.text in REALMS:
            edit(token, REALMS[token.text])
        elif token.text == 'tooling_support':
            edit(token, 'ToolingSupport')

    # A collapsed qualified path supersedes all edits inside that path.
    result: list[str] = []
    previous_end = 0
    for start, (end, text) in sorted(edits.items()):
        if start < previous_end:
            continue
        if recorded_edits is not None:
            recorded_edits.append((start, end, text))
        result.extend((source[previous_end:start], text))
        previous_end = end
    result.append(source[previous_end:])
    return ''.join(result)


def root_names(source: str) -> set[str]:
    ts = tokens(source)
    depth = 0
    result: set[str] = set()
    for i, token in enumerate(ts[:-1]):
        if token.text == '{':
            depth += 1
        elif token.text == '}':
            depth -= 1
        elif depth == 1 and token.text in ('type', 'component', 'object', 'enum', 'flag', 'flagset', 'interface'):
            result.add(ts[i + 1].text)
    return result


def add_facade(source: str, module: str) -> str:
    existing = root_names(source)
    lines = [f'    type {public} = {REALMS[module]}::{original};'
             for public, original in EXPORTS.get(module, {}).items() if public.split('<')[0] not in existing]
    if not lines:
        return source
    position = source.rfind('}')
    if position < 0:
        raise ValueError(f'Missing Std realm: {module}')
    newline = '\r\n' if '\r\n' in source else '\n'
    return source[:position] + newline.join(lines) + newline + source[position:]


def tracked(root: Path) -> list[Path]:
    result = []
    for name in subprocess.check_output(['git', '-C', str(root), 'ls-files', '-z']).decode().split('\0'):
        if not name:
            continue
        path = root / name
        relative = path.relative_to(root)
        destination = path
        if path.suffix == '.wio':
            if relative.parts[0] == 'std' and path.stem in FILES:
                destination = path.with_name(FILES[path.stem] + '.wio')
            elif relative.parts[0] in ('cli', 'tools') or relative.parts[:2] in (('scripts', 'wio'), ('vm', 'stdlib')):
                destination = path.with_name(pascal(path.stem) + '.wio')
        # Git may still index the pre-migration spelling before staging. Do not
        # mistake a Windows case-insensitive alias for an actual distinct file.
        if different_spelling(destination, path) and destination.exists():
            exact = {entry.name for entry in path.parent.iterdir()}
            if path.name not in exact:
                path = destination
        result.append(path)
    return result


def plan_wio(root: Path) -> list[tuple[Path, Path, bytes, bytes]]:
    files = tracked(root)
    stems = {path.stem: pascal(path.stem) for path in files
             if path.suffix == '.wio' and path.relative_to(root).parts[0] in ('cli', 'tools')}
    stems['tooling_support'] = 'ToolingSupport'
    changes = []
    for path in files:
        if path.suffix != '.wio':
            continue
        relative = path.relative_to(root)
        if relative.parts[0] == 'build' or relative.parts[:2] == ('docs', 'evidence'):
            continue
        original = path.read_bytes()
        # Invalid-encoding fixtures must keep their original bytes. Only ASCII
        # source identifiers change; no implicit transcoding/normalization.
        source = original.decode('utf-8', errors='surrogateescape')
        standard = relative.parts[0] == 'std'
        tooling = relative.parts[0] in ('cli', 'tools') or relative.parts[:2] in (('scripts', 'wio'), ('vm', 'stdlib'))
        migrated = migrate_wio(source, standard, stems if tooling else {})
        if standard:
            module = path.stem if path.stem in FILES else {value: key for key, value in FILES.items()}[path.stem]
            if module == 'heap':
                migrated = migrated.replace('        type Box<T> = Box<T>;', '')
            migrated = add_facade(migrated, module)
        destination = path
        if standard:
            destination = path.with_name(FILES[module] + '.wio')
        elif relative.parts[0] in ('cli', 'tools') or relative.parts[:2] in (('scripts', 'wio'), ('vm', 'stdlib')):
            destination = path.with_name(pascal(path.stem) + '.wio')
        encoded = migrated.encode('utf-8', errors='surrogateescape')
        if original != encoded or different_spelling(path, destination):
            changes.append((path, destination, original, encoded))
    return changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--write', action='store_true')
    args = parser.parse_args()
    root = args.root.resolve(strict=True)
    changes = plan_wio(root)
    for source, destination, original, _ in changes:
        if not source.resolve(strict=True).is_relative_to(root) or not destination.resolve().is_relative_to(root):
            raise ValueError(f'Unsafe source/destination: {source} -> {destination}')
        if source.is_symlink() or source.read_bytes() != original:
            raise ValueError(f'Changed/symlink input: {source}')
        actual_names = {entry.name for entry in source.parent.iterdir()}
        if destination.is_symlink() or (different_spelling(source, destination) and destination.name in actual_names):
            raise ValueError(f'Existing distinct destination: {destination}')
        if destination.exists() and not source.samefile(destination):
            raise ValueError(f'Existing destination: {destination}')
        print(f'{source.relative_to(root).as_posix()} -> {destination.relative_to(root).as_posix()} '
              f'{hashlib.sha256(original).hexdigest()[:12]}')
    print(f'{len(changes)} tracked Wio sources; {"WRITE" if args.write else "DRY RUN"}')
    if args.write:
        for source, destination, original, updated in changes:
            if source.read_bytes() != original:
                raise ValueError(f'Concurrent input change: {source}')
            if different_spelling(source, destination):
                temporary = source.with_name(source.name + '.std-case-move')
                if temporary.exists():
                    raise ValueError(f'Preserve existing recovery file: {temporary}')
                source.rename(temporary)
                try:
                    temporary.rename(destination)
                except BaseException:
                    temporary.rename(source)
                    raise
            destination.write_bytes(updated)


if __name__ == '__main__':
    main()
