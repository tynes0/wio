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
        identity = hashlib.sha256(f'{module}|{qualified}|{signature}'.encode()).hexdigest()[:16]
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
