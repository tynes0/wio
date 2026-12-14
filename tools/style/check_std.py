"""Read-only checks for the mechanical subset of docs/WIO_STYLE_GUIDE.md."""
from __future__ import annotations

import configparser
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
STD = ROOT / 'std'
sys.path.insert(0, str(ROOT / 'tools/migration'))
from std_names import tokens

config = configparser.ConfigParser()
config.read_string('[root]\n' + (STD / '.editorconfig').read_text(encoding='utf-8'))
WIDTH = config.getint('*.wio', 'max_line_length')
INDENT = config.getint('*.wio', 'indent_size')


def source_lines(source: str) -> list[str]:
    """Mask comments, literal contents, interpolations and dictionary initializers."""
    chars = ['\n' if c == '\n' else ' ' for c in source]
    nesting = 0
    previous = ''
    for token in tokens(source):
        t = token.text
        if t == '{' and (nesting or source[token.start - 1:token.start] == '$' or previous in ('=', 'return', '(', ',')):
            nesting += 1
        if nesting:
            if t == '}':
                nesting -= 1
        elif token.kind == 'literal':
            chars[token.start] = 'x'
        else:
            chars[token.start:token.end] = t
        previous = t
    return [s.strip() for s in ''.join(chars).split('\n')]


def check(source: str):
    if source.startswith('\ufeff') or '\r' in source or not source.endswith('\n') or source.endswith('\n\n'):
        yield 1, 'expected UTF-8 without BOM, LF and one final newline'
    lines = source.split('\n')
    code = source_lines(source)
    scopes = []
    previous = ''
    parens = 0
    for i, raw in enumerate(lines[:-1] if source.endswith('\n') else lines):
        line = code[i]
        n = i + 1
        if len(raw) > WIDTH:
            yield n, f'exceeds {WIDTH} columns'
        if '\t' in raw or raw.rstrip() != raw or (len(raw) - len(raw.lstrip())) % INDENT:
            yield n, f'use multiples of {INDENT} spaces, no tabs or trailing whitespace'
        if not raw:
            if not i or not lines[i - 1] or code[i - 1] == '{' or re.fullmatch(r'\[.*\]', code[i - 1]):
                yield n, 'unexpected blank line'
            if n < len(code) and (code[n] in ('}', '};', '{') or re.match(r'else\b', code[n])):
                yield n, 'blank line before brace or else'
        if i and code[i - 1] in ('}', '};') and line not in ('}', '};') and not re.match(r'else\b', line):
            if raw:
                yield n, 'missing blank line after block'
        if not line:
            continue
        level = len(scopes) - int(line in ('}', '};'))
        if len(raw) - len(raw.lstrip()) < level * INDENT:
            yield n, 'under-indented block content'
        if line == '{':
            scopes.append(previous.split(' ', 1)[0])
        elif line in ('}', '};'):
            if scopes:
                scopes.pop()
        elif '{' in line or '}' in line:
            yield n, 'put block braces on separate lines'
        if re.search(r'\b(?:if|match|for|while|loop)\(', line):
            yield n, 'missing space before control parentheses'
        if re.match(r'(?:if|else|while|for|loop)\b', line):
            following = code[n] if n < len(code) else ''
            if line.endswith(';'):
                if not re.fullmatch(r'if \(.+\) return(?: .+)?;', line) or re.match(r'else\b', following):
                    yield n, 'only standalone early returns can omit braces'
            elif line.count('(') == line.count(')') and following != '{':
                yield n, 'only standalone early returns can omit braces'
        if re.match(r'\[(?:native|cpp::name|apply)\b', line):
            yield n, 'use PascalCase built-in attributes'
        if not parens and re.match(r'\[.*\]\s*(?:public |private |fn |component |object |attribute )', line):
            yield n, 'put declaration attributes on separate lines'
        if not parens and scopes and scopes[-1] in ('object', 'component', 'extension'):
            if re.match(r'(?:(?:view|ref|async|static) )*(?:fn |On(?:Construct|Destruct)\(|\w+: )', line):
                yield n, 'missing explicit member access'
            if re.match(r'(?:public|private) On(?:Construct|Destruct)\(', line):
                yield n, 'write lifecycle methods with fn'
        if not parens and i and code[i - 1].endswith(';') and scopes and scopes[-1] in (
            'realm', 'object', 'component', 'extension', 'interface'
        ):
            if re.match(r'(?:\[|(?:(?:public|private|static|view|ref|async) )*(?:fn|attribute|type|const) )', line):
                yield n, 'missing blank line between declarations'
        parens += line.count('(') - line.count(')')
        previous = line


def errors():
    for path in sorted(STD.rglob('*.wio')):
        for number, message in check(path.read_bytes().decode('utf-8')):
            yield f'{path.relative_to(ROOT)}:{number}: {message}'


if __name__ == '__main__':
    failures = list(errors())
    for error in failures:
        print(error, file=sys.stderr)
    sys.exit(bool(failures))
