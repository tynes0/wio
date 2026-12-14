"""Source inventory for the std reference; never executes Wio/native code.

The small lexer preserves declaration ranges and skips function bodies. This is
documentation tooling, not a second semantic analyzer. Inventory tests exercise
strings, comments, nested realms, overloads, fields and multiline signatures.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re

TOKEN = re.compile(r'//[^\n]*|#\*[\s\S]*?\*#|#(?!\*)[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_][\w]*|\d+(?:\.\d+)?|::|->|[^\s]', re.UNICODE)
CONTAINERS = {'realm', 'object', 'component', 'interface', 'extension', 'enum', 'flagset', 'attribute', 'application', 'system'}
LEAVES = {'fn', 'flag', 'opaque', 'alias', 'type', 'const', 'let', 'mut'}


# Exceptions for public #std/<module>~api-<id> links published before the
# 140-column migration. Keep this mapping frozen: new IDs use canonical input.
PUBLISHED_ANCHORS = {
    'ec1a3391ae99699e': '5c40210a22f53d11',  # Std::Async::ScopeRun
    '8c3f8b11cb134d62': '0f6e0581014265b1',  # Std::Async::ScopeRunBlocking
    '2fd37fdcc2ce6a5f': 'a304b8151fd452b2',  # Std::Async::ScopeRunBlocking
    '70fe8d8e04bfb2c0': '3c9f8c1b4126c979',  # Std::Async::SleepCancellable
    '52bd8f3f567f632e': 'd8f55acf0560c635',  # Std::Binary::Frame::OnConstruct
    '3241d18bf0967429': 'd4eca5c41c11107e',  # Std::Console::TryCapabilities
    '56f34ed6be0ab305': 'da07cc906104286b',  # Std::Events::Event::OnConstruct
    '16ed6826cc7bde6a': 'c43e6acf7943753e',  # Std::Events::Event::OnConstruct
    'fd529cc1b16d1dc9': '76fa54b31503c7a9',  # Std::Events::Event::OnConstruct
    'b2f4fdd78d2e9ee3': '40531117cb85e8a0',  # Std::Geometry::Point::OnConstruct
    'fb4c97e77bdfcad1': 'f5fc1fdb32bde9aa',  # Std::Geometry::Size::OnConstruct
    'e928da97c9552350': '3967d2d7f7ced485',  # Std::Geometry::Rect::OnConstruct
    '0a645525c43e5486': '19cab34591d13722',  # Std::Geometry::Color::OnConstruct
    '57ab8a358bd6a773': 'cdb67373068a2903',  # Std::Heap::Box::OnConstruct
    '6cf7374c78a2cf7d': '7b6477955bfef37d',  # Std::Json::Parser::OnConstruct
    '24cce3ffc4d10801': '0cda4239c03f1d8c',  # Std::Json::Parser::OnConstruct
    '58d19429597a1640': 'd22d951b6b70d3ff',  # Std::Json::Encode
    '8fd83075881deebd': 'f19ee93639336e97',  # Std::Json::Decode
    '403bb778c33a99d5': '230300068a059700',  # Std::Log::Field::OnConstruct
    '7a4132cc0d0fdb26': 'e598a13ca2858605',  # Std::Log::Logger::OnConstruct
    'b9256bfa1385dfc0': '70985d4f526cdfe7',  # Std::Log::Logger::OnConstruct
    'd4f2837e54725b65': 'a1c79f22cf3d6a33',  # Std::Log::Logger::OnConstruct
    'fb9f8d908b430abd': '140655e4372eeafc',  # Std::Net::Datagram::OnConstruct
    '33c569f1e0887df7': '55c77ee82f5ab1ee',  # Std::OptionPair::OnConstruct
    '06cdbd2b979c5c0a': 'baa4f40e27a5ed2a',  # Std::Option::OnConstruct
    '52f4ef124683530d': '36043c6d23bef657',  # Std::Option::OnConstruct
    '0e51332420e6b685': 'b5293d7e67c42099',  # Std::Os::FileChange::OnConstruct
    '605a46018ad912c1': 'bacdbb26ae75405f',  # Std::Processes::TryRunResultNative
    '01e9b82c0fcd345d': 'e59c944f016178f7',  # Std::Processes::PipeChunk::OnConstruct
    'a9623801129f0678': 'f9fac01cf7c5736f',  # Std::Processes::TryRunCaptureNative
    'b17f29c17f4a2021': 'fafa2caaaa869519',  # Std::Processes::Process::ReadAllStdoutAsync
    '214fa3fb8db3609d': '25cd77a6e8ae887b',  # Std::Processes::Process::ReadAllStderrAsync
    'b83871233ac0089c': '6da10a164d35fb9d',  # Std::Processes::Process::WaitAsync
    '3b00481e66e505ce': '0cc3873d1573a0a2',  # Std::RandomEngines::MtNextI32
    'c1370868aab60764': '5a1e286ba9e526fd',  # Std::RegularExpressions::TryIsMatchNative
    '77d4a6fecf0b4842': '24fdfd4cf253b23c',  # Std::RegularExpressions::TryFindNative
    '0e4b1e0a518b7c78': '94333caf943e7838',  # Std::RegularExpressions::TryFindAllNative
    'deba2bb9f6f7fc21': '3e1bc5018b8bece8',  # Std::RegularExpressions::TryFindAllDetailedNative
    '7cf7af1686a36be6': '7beaeec9e7259424',  # Std::RegularExpressions::TryReplaceNative
    'a93c00f6467fc3c2': '12ff4c4d3f554c59',  # Std::RegularExpressions::TrySplitNative
    'a74c988e7eb2939f': '270dcb8d11d9b846',  # Std::RegularExpressions::FindAllMatchesSafe
    '8d16c213a962d5d1': '4568d5a95ccedea0',  # Std::Resource::Borrowed::OnConstruct
    '6138b0630e79c9e5': '85f63b434032e9ee',  # Std::Resource::Owned::OnConstruct
    '8af75f6520eeb5b0': '078d830ecda3500f',  # Std::Resource::Owned::OnDestruct
    '53f103771cd2e09d': '9101e718accaa663',  # Std::Result::OnConstruct
    '74702cac200a3c52': '9da6f9e3fd79df94',  # Std::Result::OnConstruct
    'e70966f3f272e5cf': 'bb83765bd70b8196',  # Std::SemVer::ParseDetailedNative
    'd098218cfe4eb6d7': 'b897a914ea96d815',  # Std::Serialization::Codec::OnConstruct
    '692bc034a83dc8a3': 'e12c11439b8fd0df',  # Std::Serialization::MakeCodec
    'f700fc9dd066de7d': '60d306827f276a53',  # Std::Serialization::EncodeWith
    '34c90c1a532aa512': 'cc926644be872599',  # Std::Serialization::DecodeWith
    '135c6eeb927f7b1c': 'bc017e811c0ec717',  # Std::Stream::StringWriter::OnConstruct
    'dfb9ae9c23535037': '074512f78f520924',  # Std::Stream::StringReader::OnConstruct
    '09401c0e271dda8a': 'c68e42a7c8615121',  # Std::Time::BreakDownNative
    '10a3c8db25b6932e': 'd6bb6f7736e2b655',  # Std::Time::ToUnixMillisecondsNative
    '8716538d3ccf5b3d': 'af5a20ad7b5fba57',  # Std::Time::TryCreate
}


def anchor_id(module: str, qualified: str, signature: str) -> str:
    # Strip wrapping whitespace at parameter edges, never inside quoted defaults.
    parts = []
    end = 0
    previous = ''
    for match in TOKEN.finditer(signature):
        value = match.group()
        if previous != '(' and value != ')':
            parts.append(signature[end:match.start()])
        parts.append(value)
        previous, end = value, match.end()
    canonical = ''.join(parts)
    identity = hashlib.sha256(f'{module}|{qualified}|{canonical}'.encode()).hexdigest()[:16]
    return PUBLISHED_ANCHORS.get(identity, identity)


def inventory(source: str, module: str) -> list[dict]:
    tokens = [(m.group(), m.start(), m.end()) for m in TOKEN.finditer(source)
              if not m.group().startswith(('//', '#'))]
    output = []

    def text(a, b):
        return source[tokens[a][1]:tokens[b - 1][2]].strip() if b > a else ''

    def end(a, stop):
        depth = 0
        for k in range(a, stop):
            value = tokens[k][0]
            if value in ('(', '['):
                depth += 1
            elif value in (')', ']'):
                depth -= 1
            elif depth == 0 and value in ('{', ';'):
                return k
        return stop

    def close(a, stop):
        depth = 1
        for k in range(a + 1, stop):
            if tokens[k][0] == '{':
                depth += 1
            elif tokens[k][0] == '}':
                depth -= 1
                if not depth:
                    return k
        raise ValueError(f'{module}: unclosed declaration at {tokens[a][1]}')

    def add(kind, name, a, b, owner, visibility, body='', attributes=''):
        signature = re.sub(r'\s+', ' ', text(a, b)).rstrip(';').strip()
        # Postfix attachment is still present in current std. Preserve its
        # metadata but never mistake it for part of a return type.
        nesting = 0
        for match in TOKEN.finditer(signature):
            token = match.group()
            if token in ('(', '['):
                nesting += 1
            elif token in (')', ']'):
                nesting -= 1
            elif token == 'with' and nesting == 0:
                attributes += '\n[' + signature[match.end():].strip() + ']'
                signature = signature[:match.start()].rstrip()
                break
        modifiers = []
        k = a - 1
        while k >= 0 and tokens[k][0] in {'public', 'private', 'protected', 'async', 'view', 'ref', 'static', 'pack'}:
            modifiers.insert(0, tokens[k][0])
            k -= 1
        semantic_modifiers = [value for value in modifiers if value not in {'public', 'private', 'protected'}]
        if semantic_modifiers:
            signature = ' '.join(semantic_modifiers) + ' ' + signature
        qualified = '::'.join([*owner, name])
        identity = anchor_id(module, qualified, signature)
        output.append(dict(id=identity, module=module, kind=kind, name=name,
                           owner='::'.join(owner), qualified=qualified,
                           signature=signature, visibility=visibility,
                           line=source.count('\n', 0, tokens[a][1]) + 1,
                           body=body, attributes=attributes, modifiers=modifiers))

    def walk(a, stop, owner=(), parent='realm'):
        i = a
        prefix = a
        visibility = 'private' if parent == 'object' else 'public'
        while i < stop:
            value = tokens[i][0]
            if value in ('public', 'private', 'protected'):
                visibility = value
                i += 1
                continue
            if value in CONTAINERS | LEAVES | {'OnConstruct', 'OnDestruct'}:
                # `type` inside attributes is not a declaration; attributes are
                # skipped below as balanced applications before reaching here.
                kind = value
                if kind in {'let', 'mut'}:
                    kind = 'variable'
                if i + 1 >= stop:
                    break
                name = value if value.startswith('On') else tokens[i + 1][0]
                boundary = end(i, stop)
                if boundary == stop:
                    break
                has_body = tokens[boundary][0] == '{'
                finish = close(boundary, stop) if has_body else boundary
                if kind == 'fn':
                    if name in {'OnConstruct', 'OnDestruct'}:
                        kind = 'constructor' if name == 'OnConstruct' else 'destructor'
                    else:
                        kind = 'method' if parent in {'object', 'component', 'interface', 'extension'} else 'function'
                elif kind.startswith('On'):
                    kind = 'constructor' if kind == 'OnConstruct' else 'destructor'
                add(kind, name, i, boundary, owner, visibility,
                    source[tokens[boundary][2]:tokens[finish][1]] if has_body else '',
                    text(prefix, i))
                if value in CONTAINERS and has_body:
                    if value in ('enum', 'flagset'):
                        start = boundary + 1
                        for j in range(start, finish + 1):
                            if j == finish or tokens[j][0] == ',':
                                if j > start:
                                    case = next((k for k in range(start, j) if re.match(r'^[A-Za-z_]\w*$', tokens[k][0])), None)
                                    if case is not None:
                                        add('enum_case' if value == 'enum' else 'flagset_case', tokens[case][0], case, j, (*owner, name), 'public')
                                start = j + 1
                    else:
                        walk(boundary + 1, finish, (*owner, name), value)
                i = finish + 1
                if i < stop and tokens[i][0] == ';':
                    i += 1
                prefix = i
                visibility = 'private' if parent == 'object' else 'public'
                continue
            if value == '@':
                i += 2
                if i < stop and tokens[i][0] == '(':
                    depth = 1
                    i += 1
                    while i < stop and depth:
                        depth += (tokens[i][0] == '(') - (tokens[i][0] == ')')
                        i += 1
                continue
            if value == '[':
                depth = 1
                i += 1
                while i < stop and depth:
                    depth += (tokens[i][0] == '[') - (tokens[i][0] == ']')
                    i += 1
                continue
            if value == 'using' or value == 'use':
                while i < stop and tokens[i][0] != ';':
                    i += 1
                i += 1
                prefix = i
                continue
            if parent in {'component', 'object', 'extension'} and i + 1 < stop and tokens[i + 1][0] == ':':
                boundary = end(i, stop)
                add('field', value, i, boundary, owner, visibility)
                i = boundary + 1
                prefix = i
                visibility = 'private' if parent == 'object' else 'public'
                continue
            i += 1

    walk(0, len(tokens))
    return output


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    modules = []
    for path in sorted((args.root / 'std').glob('*.wio')):
        source = path.read_text(encoding='utf-8-sig')
        modules.append(dict(name=path.stem, sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                            declarations=inventory(source, path.stem)))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(dict(schemaVersion=1, modules=modules), ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(f'{len(modules)} modules, {sum(len(m["declarations"]) for m in modules)} declarations')


if __name__ == '__main__':
    main()
