"""Migrate embedded Wio, not C++ std. Preserve literal escapes and fragment boundaries."""
from __future__ import annotations

from dataclasses import dataclass
import re

from std_names import REALMS, migrate_wio

LEX = re.compile(
    r'(?P<comment>//[^\n]*|/\*[\s\S]*?\*/)'
    r'|(?P<raw>(?:u8|u|U|L)?R"(?P<delimiter>[^ ()\\\t\r\n]{0,16})\((?P<body>[\s\S]*?)\)(?P=delimiter)")'
    r'|(?P<string>(?:u8|u|U|L)?"(?:\\[\s\S]|[^"\\])*")'
    r"|(?P<char>(?:u8|u|U|L)?'(?:\\[\s\S]|[^'\\])*')")
GAP = re.compile(r'(?:\s|//[^\n]*|/\*[\s\S]*?\*/)*\Z')
WIO = re.compile(r'\b(?:use\s+(?:std|Std)::|fn\s+\w+\s*[<(]|realm\s+\w+\s*\{)')


@dataclass
class Fragment:
    start: int
    end: int
    decoded: str
    mapping: list[tuple[int, int]]
    literal_start: int = 0
    literal_end: int = 0


def decode(source: str, start: int, end: int, raw: bool) -> Fragment:
    decoded = []
    mapping = []
    i = start
    simple = {'n': '\n', 'r': '\r', 't': '\t', 'b': '\b', 'a': '\a', 'f': '\f', 'v': '\v', 'e': '\x1b'}
    while i < end:
        begin = i
        char = source[i]
        i += 1
        if not raw and char == '\\' and i < end:
            escape = source[i]
            i += 1
            if escape == '\n':
                continue
            if escape == '\r' and i < end and source[i] == '\n':
                i += 1
                continue
            if escape in '01234567':
                while i < end and i - begin < 4 and source[i] in '01234567':
                    i += 1
                char = chr(int(source[begin + 1:i], 8))
            elif escape in 'xuU':
                limit = end if escape == 'x' else min(end, i + (4 if escape == 'u' else 8))
                digits = i
                while i < limit and source[i] in '0123456789abcdefABCDEF':
                    i += 1
                value = int(source[digits:i], 16) if i > digits else 0xfffd
                char = chr(value) if value <= 0x10ffff else '\ufffd'
            else:
                char = simple.get(escape, escape)
        decoded.append(char)
        mapping.append((begin, i))
    return Fragment(start, end, ''.join(decoded), mapping)


MODULES = '|'.join(re.escape(name) for name in sorted(REALMS, key=len, reverse=True))
IDENTITY = re.compile(
    r'(?<![\w:])std::(?P<module>' + MODULES + r')::(?P<member>[A-Z]\w*|box\b)'
    r'|(?<![\w:])std::(?P<root>[A-Z]\w*)'
    r'|(?<![\w:])std_(?P<flat>' + MODULES + r')(?=::|$)(?P<box>::box\b)?'
    r'|(?P<prefix>_W[A-Z]_)std_(?:(?P<mangled>' + MODULES + r')_(?P<name>\w+)|(?P<symbol>[A-Z]\w*))')


def identity_edits(value: str) -> list[tuple[int, int, str]]:
    """Linear span edits; never diff large repetitive generated C++ strings."""
    edits = []
    for match in IDENTITY.finditer(value):
        if match.group('module'):
            member = match.group('member')
            if match.group('module') == 'heap' and member == 'box':
                member = 'Box'
            replacement = 'Std::' + REALMS[match.group('module')] + '::' + member
        elif match.group('root'):
            replacement = 'Std::' + match.group('root')
        elif match.group('flat'):
            replacement = 'Std_' + REALMS[match.group('flat')]
            if match.group('box'):
                replacement += '::Box' if match.group('flat') == 'heap' else '::box'
        elif match.group('mangled'):
            name = match.group('name')
            if match.group('mangled') == 'heap' and name.startswith('box'):
                name = 'Box' + name[3:]
            replacement = match.group('prefix') + 'Std_' + REALMS[match.group('mangled')] + '_' + name
        else:
            replacement = match.group('prefix') + 'Std_' + match.group('symbol')
        edits.append((*match.span(), replacement))
    return edits


def rename_identity(value: str) -> str:
    """Only root Wio identities; wio::runtime::std_heap and C++ std stay intact."""
    for start, end, replacement in reversed(identity_edits(value)):
        value = value[:start] + replacement + value[end:]
    return value


def migrate_cpp(source: str) -> str:
    fragments = []
    for match in LEX.finditer(source):
        fragment = None
        if match.group('raw') is not None:
            fragment = decode(source, *match.span('body'), raw=True)
        elif match.group('string') is not None:
            quote = source.index('"', match.start(), match.end())
            fragment = decode(source, quote + 1, match.end() - 1, raw=False)
        if fragment is not None:
            fragment.literal_start = match.start()
            fragment.literal_end = match.end()
            fragments.append(fragment)
    groups: list[list[Fragment]] = []
    for fragment in fragments:
        # The gap includes the old closing/opening quote and any raw delimiter.
        if groups:
            last = groups[-1][-1]
            if GAP.fullmatch(source[last.literal_end:fragment.literal_start]):
                groups[-1].append(fragment)
                continue
        groups.append([fragment])
    edits = []
    for group in groups:
        decoded = ''.join(fragment.decoded for fragment in group)
        mapping = [position for fragment in group for position in fragment.mapping]
        if not mapping:
            continue
        changes = []
        if WIO.search(decoded):
            migrate_wio(decoded, recorded_edits=changes)
        else:
            changes = identity_edits(decoded)
        for begin, end, replacement in changes:
            if begin == end:
                position = mapping[begin][0] if begin < len(mapping) else mapping[-1][1]
                edits.append((position, position, replacement))
                continue
            # Split at fragment boundaries: quoted concatenation stays quoted
            # concatenation, even when an identifier spans several fragments.
            remaining = replacement
            raw_start = mapping[begin][0]
            raw_end = mapping[begin][1]
            for index in range(begin + 1, end):
                start, finish = mapping[index]
                if start != raw_end:
                    edits.append((raw_start, raw_end, remaining))
                    remaining = ''
                    raw_start = start
                raw_end = finish
            edits.append((raw_start, raw_end, remaining))
    for start, end, replacement in sorted(edits, reverse=True):
        source = source[:start] + replacement + source[end:]
    return source
