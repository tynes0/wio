"""Generate complete, bilingual source-aligned std data for the website.

All signatures/visibility/defaults/source ranges come from Wio declarations.
Reviewed operation/module prose is shared across overloads; source bodies remain
available so native/compatibility layers are never presented as invented APIs.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re

from export_std_reference import TOKEN, inventory
from std_api_contracts import describe
from std_module_guides import GUIDES
from attribute_guides import TEXT as ATTRIBUTE_TEXT

ROOT = Path(__file__).resolve().parents[2]
CALLABLE = {'function', 'method', 'constructor', 'destructor'}
KIND_TEXT = {
    'realm': ('Namespace for qualified declarations; importing a file does not create an instance.', 'Tam adlandırılmış bildirim kapsamı; dosya import etmek örnek oluşturmaz.'),
    'component': ('Nominal value type. Inspect its fields and construction; copying value storage differs from sharing an object handle.', 'Nominal değer türü. Alan/oluşturmaya bakın; değer depolama kopyası object handle paylaşımından farklıdır.'),
    'object': ('Managed identity type. Handle copies share the object; public and private members retain their declared access.', 'Yönetilen kimlik türü. Handle kopyası nesneyi paylaşır; üye erişimi bildirildiği gibi kalır.'),
    'interface': ('Typed behavior/constraint contract implemented by an explicitly related type.', 'Açık ilişkili türün uyguladığı davranış/kısıt sözleşmesi.'),
    'extension': ('External member-like operations for the declared receiver; no additional object identity is introduced.', 'Bildirilen alıcıya haricî üye benzeri işlemler; ek object kimliği oluşmaz.'),
    'type': ('Alias of the exact type expression in the declaration, not an independent cloned implementation.', 'Bildirimdeki tam tür ifadesinin takma adı; bağımsız klon uygulama değildir.'),
    'alias': ('Alias of the declaration shown by its signature.', 'İmzanın gösterdiği bildirimin takma adı.'),
    'field': ('Stored member with the declared type, default initializer and visibility. It is not automatically a property accessor.', 'Türü, başlangıç değeri ve görünürlüğü bildirilen saklı alan; otomatik property erişicisi değildir.'),
    'const': ('Constant declaration; its exact type/value expression is part of the source contract.', 'Sabit bildirim; tam tür/değer ifadesi kaynak sözleşmesidir.'),
    'variable': ('Stored binding under the declared let/mut initialization and visibility contract; do not confuse module state with a constant.', 'Let/mut başlatma ve görünürlük sözleşmeli saklı bağlama; modül durumu sabit değildir.'),
    'enum': ('Named alternative values with the declared underlying representation; ordinal position need not equal numeric value.', 'Bildirilen alt gösterimli adlı alternatifler; sıra konumu sayısal değer olmak zorunda değildir.'),
    'enum_case': ('Declared enum case. The signature preserves any explicit value; otherwise declaration ordering supplies the language default.', 'Enum durumu. İmza açık değeri korur; yoksa bildirim sırası dil varsayılanını belirler.'),
    'flagset': ('Named combinable flags under the declared bit representation.', 'Bildirilen bit gösteriminde birleştirilebilir adlı bayraklar.'),
    'flagset_case': ('Declared flagset member; interpret its value using the enclosing flagset contract.', 'Flagset üyesi; değeri içeren flagset sözleşmesiyle yorumlanır.'),
    'flag': ('Nominal marker/presence type, distinct from a multi-bit flagset.', 'Çok bitli flagset\'ten farklı nominal işaret/varlık türü.'),
    'opaque': ('Foreign identity whose implementation storage is not exposed as ordinary Wio fields.', 'Uygulama depolaması normal Wio alanı olarak açılmayan yabancı kimlik.'),
    'attribute': ('Typed compile-time attribute contract; parameters, targets and policy are shown in its declaration.', 'Parametre/hedef/politikası bildiriminde gösterilen türlü compile-time attribute sözleşmesi.'),
    'constructor': ('Initialize the enclosing value/object with the supplied parameters and declared defaults.', 'İçeren değer/nesneyi verilen parametre ve varsayılanlarla başlatır.'),
    'destructor': ('Release the enclosing type\'s lifecycle-owned state when destruction runs.', 'Yok etme çalışırken türün sahip olduğu yaşam döngüsü durumunu bırakır.'),
}


def split_parts(value):
    result, start, stack, quoted, escaped = [], 0, [], None, False
    for index, char in enumerate(value):
        if quoted:
            if escaped:
                escaped = False
            elif char == '\\':
                escaped = True
            elif char == quoted:
                quoted = None
            continue
        if char in '\"\'':
            quoted = char
        elif char in '([<':
            stack.append(char)
        elif char in ')]>' and stack:
            if not (char == '>' and index and value[index - 1] == '-'):
                stack.pop()
        elif char == ',' and not stack:
            result.append(value[start:index].strip())
            start = index + 1
    if value[start:].strip():
        result.append(value[start:].strip())
    return result


def parameters(signature):
    matches = list(TOKEN.finditer(signature))
    angle_depth = 0
    operator = bool(re.search(r'\boperator\s*[^\s(]+', signature))
    start = -1
    for token in matches:
        value = token.group()
        if value == '<' and not operator:
            angle_depth += 1
        elif value == '>' and angle_depth:
            angle_depth -= 1
        elif value == '(' and not angle_depth:
            start = token.start()
            break
    if start < 0:
        return [], ''
    depth, end = 0, None
    for token in matches:
        if token.start() < start:
            continue
        if token.group() == '(':
            depth += 1
        elif token.group() == ')':
            depth -= 1
            if not depth:
                end = token.start()
                break
    if end is None:
        raise ValueError(signature)
    output = []
    for part in split_parts(signature[start + 1:end]):
        attributes = []
        while part.startswith('['):
            bracket_depth, finish = 0, None
            for token in TOKEN.finditer(part):
                if token.group() == '[':
                    bracket_depth += 1
                elif token.group() == ']':
                    bracket_depth -= 1
                    if not bracket_depth:
                        finish = token.end()
                        break
            if finish is None:
                raise ValueError(f'Unclosed parameter attribute: {part}')
            attributes.append(part[:finish])
            part = part[finish:].strip()
        name, separator, annotation = part.partition(':')
        annotation = annotation.strip()
        type_name, has_default, default = annotation.partition('=')
        mode = 'ref' if type_name.lstrip().startswith('ref ') else 'view' if type_name.lstrip().startswith('view ') else 'value'
        output.append(dict(name=name.strip(), type=type_name.strip() if separator else '',
                           mode=mode, default=default.strip() if has_default else None,
                           attributes=attributes))
    tail = signature[end + 1:].strip()
    return output, tail[2:].strip() if tail.startswith('->') else 'void'


def canonical_attributes(value):
    # Only declaration-leading legacy applications are rewritten for display.
    # This does not change library source, native symbols or API types.
    tokens = list(TOKEN.finditer(value))
    edits = []
    i = 0
    while i < len(tokens):
        if tokens[i].group() != '@':
            i += 1
            continue
        start = tokens[i].start()
        i += 1
        if i >= len(tokens):
            break
        name_start = tokens[i].start()
        i += 1
        while i + 1 < len(tokens) and tokens[i].group() == '::':
            i += 2
        if i < len(tokens) and tokens[i].group() == '(':
            depth = 1
            i += 1
            while i < len(tokens) and depth:
                depth += (tokens[i].group() == '(') - (tokens[i].group() == ')')
                i += 1
        finish = tokens[i - 1].end()
        edits.append((start, finish, '[' + value[name_start:finish] + ']'))
    for start, finish, replacement in reversed(edits):
        value = value[:start] + replacement + value[finish:]
    output = []
    for line in value.splitlines():
        if re.search(r'\b(fn|object|component|interface|enum|flagset|attribute)\b', line) and ' with ' in line:
            before, after = line.split(' with ', 1)
            if '{' not in before and after.rstrip().endswith((';', '{')):
                indent = re.match(r'\s*', line)[0]
                terminator = after.rstrip()[-1]
                output.append(indent + '[' + after.rstrip()[:-1].strip() + ']')
                line = before.rstrip() + (' ' if terminator == '{' else '') + terminator
        output.append(line)
    return '\n'.join(output)


def generic_names(signature):
    match = re.search(r'\b(?:fn|object|component|interface|extension|type)\s+\w+\s*<', signature)
    if not match:
        return []
    start = match.end()
    depth, finish = 1, None
    for token in TOKEN.finditer(signature[start:]):
        if token.group() == '<':
            depth += 1
        elif token.group() == '>':
            depth -= 1
            if not depth:
                finish = start + token.start()
                break
    if finish is None:
        raise ValueError(f'Unclosed generic signature: {signature}')
    names = []
    for parameter in split_parts(signature[start:finish]):
        name = re.split(r'[:=]', parameter, maxsplit=1)[0].strip()
        names.append(re.sub(r'^const\s+', '', name))
    return names


def return_contract(type_name, asynchronous):
    if asynchronous:
        return (f'Calling produces coroutine<{type_name}>; await observes the eventual {type_name}, not a placeholder.',
                f'Çağrı coroutine<{type_name}> üretir; await geçici varsayılanı değil tamamlanan {type_name} değerini gözler.')
    if type_name == 'void':
        return ('No payload is returned. Side effects and failures still follow the operation contract.', 'Payload dönmez. Yan etki ve hatalar işlem sözleşmesini izler.')
    if re.search(r'\b(?:Result|UnitResult)(?:\s*<|\b)', type_name):
        return ('Returns the declared success/error value. An ordinary call preserves it; ! unwraps/panics and ? propagates from a compatible caller.',
                'Bildirilen başarı/hata değerini döndürür. Normal çağrı korur; ! açar/panic üretir, ? uyumlu çağırandan aktarır.')
    if re.search(r'\bOption\s*<', type_name):
        return ('Returns explicit presence/absence. This is the current Option API, not a fictional Result return.',
                'Açık var/yok sonucu döndürür. Bu mevcut Option API\'sidir; hayali Result dönüşü değildir.')
    if type_name.startswith(('coroutine<', 'Task<')):
        return ('Returns a task handle; pending work has no invented completed payload. Inspect polling/await/block behavior separately.',
                'Task handle döndürür; bekleyen işin uydurulmuş tamamlanma değeri yoktur. Poll/await/block davranışını ayrı inceleyin.')
    if type_name.startswith(('ref ', 'view ')):
        return ('Returns borrowed access whose mutability and lifetime remain constrained by the source.', 'Kaynağın değiştirilebilirlik/lifetime kısıtlarıyla ödünç erişim döndürür.')
    return (f'Returns {type_name} directly. A direct return is not proof that invalid input or native execution cannot fail.',
            f'Doğrudan {type_name} döndürür. Doğrudan dönüş, geçersiz girdi/native yürütmenin hata veremeyeceği kanıtı değildir.')


def parameter_contract(parameter):
    name, type_name, mode = parameter['name'], parameter['type'], parameter['mode']
    if mode == 'ref':
        text = ('Writable borrowed argument; provide live addressable storage. It can be an output parameter according to the operation.',
                'Yazılabilir ödünç argüman; canlı adreslenebilir depolama verin. İşleme göre çıktı parametresi olabilir.')
    elif mode == 'view':
        text = ('Read-only borrowed argument; its source must remain valid for the permitted use.',
                'Salt okunur ödünç argüman; izinli kullanım süresince kaynak geçerli kalmalıdır.')
    elif name in {'index', 'start', 'offset', 'position'}:
        text = ('Position in the module\'s declared units; distinguish bytes, elements and code points.',
                'Modülün belirtilen biriminde konum; byte, eleman ve code point\'i ayırın.')
    elif name in {'count', 'length', 'size'}:
        text = ('Requested amount in the declared units, not an end index. Inspect available/bounded behavior.',
                'Bildirilen birimde istenen miktar; bitiş indisi değildir. Mevcut/sınır davranışına bakın.')
    elif name in {'milliseconds', 'timeoutMilliseconds', 'delayMilliseconds'}:
        text = ('Duration/count in milliseconds.', 'Milisaniye cinsinden süre/sayı.')
    elif name in {'nanoseconds'}:
        text = ('Duration/count in nanoseconds.', 'Nanosaniye cinsinden süre/sayı.')
    elif name in {'capacity'}:
        text = ('Requested reserved capacity; it is distinct from logical element count.', 'İstenen ayrılmış kapasite; mantıksal eleman sayısından farklıdır.')
    elif name in {'fallback', 'defaultValue'}:
        text = ('Caller-selected replacement for the declared absence/failure path.', 'Bildirilen yokluk/hata yolu için çağıranın seçtiği yedek.')
    elif name in {'path', 'sourcePath', 'destinationPath', 'filePath'}:
        text = ('Filesystem path; relative paths use the operation\'s working/base directory.', 'Dosya sistemi yolu; relative yol işlemin çalışma/taban dizinine göredir.')
    elif name in {'pattern'}:
        text = ('Pattern syntax interpreted by this module, not an escaped literal by default.', 'Modülün yorumladığı desen; varsayılan olarak escape edilmiş literal değildir.')
    elif type_name.startswith('fn('):
        text = ('Typed callback. Match its argument/result and capture lifetime/transfer contract.', 'Türlü callback. Argüman/sonuç ve capture lifetime/aktarım sözleşmesini sağlayın.')
    else:
        text = (f'The {name} input, with the exact declared {type_name or "pack"} type; use the operation description and example for its role.',
                f'Tam bildirilen {type_name or "pack"} türünde {name} girdisi; rolü için işlem açıklaması ve örneğe bakın.')
    return dict(en=text[0], tr=text[1])


def sample_sources():
    samples = {}
    example_directory = ROOT / 'docs/reference/examples'
    for path in example_directory.glob('*.wio'):
        samples[path.stem] = (0, path, path.read_text(encoding='utf-8'))
    if set(samples) != set(GUIDES):
        raise ValueError('Every std module requires an authored reference example; do not substitute an old regression test.')
    return samples


def build(output):
    samples = sample_sources()
    version = json.loads((ROOT / 'release-manifest.json').read_text(encoding='utf-8'))['version']
    index = dict(schemaVersion=1, baseline=version, sourceDigestFormat='sha256-utf8-lf', modules=[], declarations=0)
    output.mkdir(parents=True, exist_ok=True)
    for path in sorted((ROOT / 'std').glob('*.wio')):
        module = path.stem
        source = path.read_text(encoding='utf-8-sig')
        entries = inventory(source, module)
        kinds = {entry['qualified']: entry['kind'] for entry in entries}
        owners = {entry['qualified']: entry for entry in entries}
        guide = GUIDES[module]
        document = dict(name=module, baseline=version, sourcePath=f'std/{path.name}',
                        sourceSha256=hashlib.sha256(source.replace('\r\n', '\n').encode('utf-8')).hexdigest(),
                        overview=dict(en=guide[0], tr=guide[1]), notes=dict(en=guide[2], tr=guide[3]),
                        nativeHeaders=sorted(set(re.findall(r'(?:cpp::header|CppHeader)\("([^"]+)"\)', source))),
                        entries=[], examples=[])
        if module == 'resource':
            document['development'] = dict(
                en='* This example passes native execution but currently fails on VM with WVM1042. The source API is documented, not claimed backend-parity complete (KI-022).',
                tr='* Bu örnek native çalışır; mevcut VM\'de WVM1042 verir. Kaynak API belgelenir, backend eşitliği tamamlanmış sayılmaz (KI-022).')
        if module == 'tuple':
            document['development'] = dict(
                en='* Direct Tuple construction/access works natively, but this example currently fails in VM with WVM1036 IntrinsicCall (KI-024). The separate Make generic mismatch is KI-021.',
                tr='* Doğrudan Tuple oluşturma/erişim native çalışır; bu örnek mevcut VM\'de WVM1036 IntrinsicCall verir (KI-024). Ayrı Make generic uyuşmazlığı KI-021 kaydıdır.')
        if module == 'attribute':
            document['development'] = dict(
                en='* The combined Around/Pre/Post handbook recipe currently executes only its body in VM (KI-030). Metadata composition and checked derive recipes pass both backends; this is not a claim that all attributes are unavailable.',
                tr='* Birleşik Around/Pre/Post rehber örneği mevcut VM\'de yalnızca gövdeyi çalıştırır (KI-030). Metadata birleşimi ve checked derive örnekleri iki backend\'de geçer; bütün attribute\'ların kullanılamadığı iddia edilmez.')
        for entry in entries:
            kind = entry['kind']
            prose = describe(module, entry['name'], entry['signature']) if kind in {'function', 'method'} else KIND_TEXT.get(kind)
            if module == 'attribute' and kind == 'attribute':
                prose = ATTRIBUTE_TEXT.get(entry['name'])
            if not prose:
                raise ValueError(f'Missing reviewed prose: {module} {entry["qualified"]} ({kind})')
            body = entry.pop('body')
            prefix = entry.pop('attributes')
            entry['description'] = dict(en=prose[0], tr=prose[1])
            entry['attributes'] = canonical_attributes(prefix).strip()
            entry['ownerKind'] = kinds.get(entry['owner'], 'realm')
            owner = owners.get(entry['owner'], {})
            entry['ownerNative'] = bool(re.search(r'\b(?:Native|native)\b', owner.get('attributes', '')))
            entry['genericParameters'] = generic_names(entry['signature'])
            entry['native'] = bool(re.search(r'\b(?:Native|native)\b', prefix))
            cpp = re.search(r'(?:CppName|cpp::name)\(([^\n]+?)\)', prefix)
            entry['nativeSymbol'] = cpp[1].strip().strip('"') if cpp else None
            entry['compatibility'] = bool(entry['name'].startswith('Try') or entry['name'].endswith(('Raw', 'ResultValue')))
            if module == 'tuple' and entry['name'] == 'Make' and kind == 'function':
                entry['development'] = dict(
                    en='* Current Make<i32, string> specialization fails semantic analysis with a Tuple<Args...> return mismatch. Construct Tuple<i32, string>(...) directly instead; this declaration is not claimed usable for every concrete pack.',
                    tr='* Mevcut Make<i32, string> özelleştirmesi Tuple<Args...> dönüş uyuşmazlığıyla anlamsal analizde başarısız olur. Doğrudan Tuple<i32, string>(...) oluşturun; bu bildirimin her somut pack ile çalıştığı iddia edilmez.')
            if module == 'resource' and ('Owned' in entry['qualified'] or entry['name'] == 'liveResourceCount'):
                entry['development'] = dict(
                    en='* The documented MakeOwned/Dispose example succeeds natively but fails in the current VM with WVM1042 (initialized mutable place). VM resource lifecycle parity is not qualified; see KI-022.',
                    tr='* Belgelenen MakeOwned/Dispose örneği native çalışır, mevcut VM\'de WVM1042 (başlatılmış mutable place) ile başarısız olur. VM resource yaşam döngüsü eşitliği doğrulanmış değildir; KI-022 kaydına bakın.')
            if module == 'attribute' and entry['name'] == 'Worker' and kind == 'attribute':
                entry['development'] = dict(en='* Reserved application worker scheduling; currently rejected.',
                                            tr='* Ayrılmış application worker zamanlaması; şu an reddedilir.')
            if kind in {'enum_case', 'flagset_case'} and entry['ownerNative']:
                entry['description'] = dict(en='Foreign enum/flag member. Its bound native value is not assumed to equal a Wio ordinal index.',
                                            tr='Yabancı enum/flag üyesi. Bağlı native değerinin Wio sıra indisine eşit olduğu varsayılmaz.')
            if kind in CALLABLE or kind == 'attribute':
                params, result = parameters(entry['signature'])
                for parameter in params:
                    parameter['description'] = parameter_contract(parameter)
                entry['parameters'] = params
                entry['returnType'] = result
                entry['asynchronous'] = 'async' in entry['modifiers']
                contract = return_contract(result, entry['asynchronous'])
                entry['returnContract'] = dict(en=contract[0], tr=contract[1])
                entry['implementation'] = entry['signature'] + (' {\n' + body.strip('\n') + '\n}' if body else ';')
                argument_names = ', '.join(parameter['name'] for parameter in params)
                generics = '<' + ', '.join(entry['genericParameters']) + '>' if entry['genericParameters'] else ''
                if kind == 'attribute':
                    entry['usage'] = f'[{entry["name"]}({argument_names})]' if params else f'[{entry["name"]}]'
                elif kind == 'constructor':
                    owner_generics = generic_names(owner.get('signature', ''))
                    owner_suffix = '<' + ', '.join(owner_generics) + '>' if owner_generics else ''
                    entry['usage'] = f'{entry["owner"]}{owner_suffix}({argument_names})'
                elif kind == 'destructor':
                    entry['usage'] = '// Runs through lifecycle cleanup; do not manually double-release.'
                elif entry['name'] == 'operator':
                    entry['usage'] = '// Use the operator shown in the signature with operands of its declared types.'
                elif kind == 'method':
                    entry['usage'] = f'receiver.{entry["name"]}{generics}({argument_names})'
                else:
                    entry['usage'] = f'{entry["qualified"]}{generics}({argument_names})'
            else:
                entry['usage'] = 'receiver.' + entry['name'] if kind == 'field' else entry['qualified']
            document['entries'].append(entry)
        if module in samples:
            _, sample_path, sample_code = samples[module]
            document['examples'].append(dict(sourcePath=sample_path.relative_to(ROOT).as_posix(),
                                              code=canonical_attributes(sample_code).strip() + '\n'))
        index['modules'].append(dict(name=module, count=len(entries),
                                     kinds={kind: sum(entry['kind'] == kind for entry in entries) for kind in sorted({entry['kind'] for entry in entries})},
                                     overview=document['overview'], sourceSha256=document['sourceSha256'],
                                     notes=document['notes'],
                                     symbols=[{key: entry[key] for key in ('id', 'name', 'qualified', 'kind', 'visibility', 'signature')} for entry in entries]))
        index['declarations'] += len(entries)
        (output / f'{module}.json').write_text(json.dumps(document, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    (output / 'index.json').write_text(json.dumps(index, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(f'{len(index["modules"])} modules, {index["declarations"]} declarations, {len(samples)} runnable-source examples')
    missing_examples = set(GUIDES) - samples.keys()
    if missing_examples:
        print('Modules without a standalone std-only example:', ', '.join(sorted(missing_examples)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', type=Path, default=ROOT / 'docs/reference/std')
    build(parser.parse_args().output)
