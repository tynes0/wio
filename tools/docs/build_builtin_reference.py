"""Render reviewed intrinsic reference data in both supported languages."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SECTIONS = {
    'string': (
        'Byte strings', 'Byte string',
        'Count and indices are bytes. Slice uses start/count, not start/end, and clamps to available contents. Reversing/splitting bytes can break UTF-8. Get returns the current Option contract; At/First/Last require a value. Integer parsing defaults to base 10 and returns a direct value; invalid input/range is a runtime failure, not Result. String has no built-in Reserve/Capacity.',
        'Count ve indisler byte birimindedir. Slice başlangıç/sayı alır; başlangıç/bitiş değildir ve mevcut içeriğe sınırlar. Byte ters çevirme/bölme UTF-8 yapısını bozabilir. Get mevcut Option sözleşmesini döndürür; At/First/Last değer ister. Tamsayı ayrıştırma varsayılan taban 10 ile doğrudan değer döndürür; geçersiz girdi/aralık runtime hatasıdır, Result değildir. String yerleşik Reserve/Capacity sağlamaz.'),
    'text': (
        'Unicode text', 'Unicode text',
        'Count/Slice use Unicode code points. ByteCount explicitly reports UTF-8 size. Indexing returns a read-only one-code-point text, not char/u32. Use CodePoints for numeric scalars; grapheme clusters and display columns are different units. No listed operation requires a mutable receiver. Text does not inherit string Get/At/Append/Trim/ToLower automatically.',
        'Count/Slice Unicode code point kullanır; ByteCount açıkça UTF-8 boyutudur. İndisleme char/u32 değil salt okunur tek code-point text döndürür. Sayısal skaler için CodePoints kullanın; grapheme ve görüntü sütunu farklı birimlerdir. Listelenen işlemler mut alıcı istemez. Text, string Get/At/Append/Trim/ToLower üyelerini otomatik devralmaz.'),
    'Arrays: T[] and [T; N]': (
        'Arrays', 'Diziler',
        'A is the exact receiver type: Clone/Sorted/Reversed preserve a fixed extent; Slice/Take/Skip return dynamic arrays, not borrowed spans. Concat requires the other exact array type. Only dynamic arrays resize. Equality/ordering intrinsics have their own supported-type restrictions; a user comparison overload does not automatically admit every component/object. Sort has no built-in comparator overload.',
        'A tam alıcı türüdür: Clone/Sorted/Reversed sabit boyutu korur; Slice/Take/Skip ödünç span değil dinamik dizi döndürür. Concat diğer dizide aynı tam türü ister. Yalnızca dinamik dizi boyut değiştirir. Eşitlik/sıralama yerleşiklerinin kendi tür kısıtları vardır; kullanıcı comparison overload tanımladı diye her component/object kabul edilmez. Sort yerleşik comparator overload sağlamaz.'),
    'Dictionaries: Dict<K, V> and Tree<K, V>': (
        'Dictionaries', 'Sözlükler',
        'Dict traversal is unordered; Tree traversal follows key order. D is the exact receiver dictionary type. TryGet does not mutate the dictionary, but writes its ref output only when found. Merge/Extend take the same dictionary type and the other value wins duplicate keys. Object handles stored as values keep shared identity when a dictionary is copied.',
        'Dict dolaşımı sırasızdır; Tree anahtar sırasını izler. D tam alıcı sözlük türüdür. TryGet sözlüğü değiştirmez; ref çıktıyı yalnızca bulunca yazar. Merge/Extend aynı sözlük türünü alır; aynı anahtarda diğer değer kazanır. Sözlük kopyasında değer olarak saklanan object handle aynı kimliği paylaşır.'),
    'enum': (
        'Enum values', 'Enum değerleri',
        'U is the declared underlying integer type, not always i32. These are instance methods. Type-level enum reflection is a separate std API.',
        'U bildirilen alttaki tamsayı türüdür; her zaman i32 değildir. Bunlar örnek metotlarıdır. Tür düzeyi enum reflection ayrı std API\'sidir.'),
    'flagset': (
        'Flagset values', 'Flagset değerleri',
        'F is the concrete flagset type. All listed operations return a value or observation without requiring mut. Clear does not mutate: assign its returned F back to change a variable. Enum Value/IsValid are not automatically flagset members.',
        'F somut flagset türüdür. İşlemler mut istemeden değer veya gözlem döndürür. Clear yerinde değiştirmez; değişkeni değiştirmek için dönen F\'yi geri atayın. Enum Value/IsValid otomatik flagset üyesi değildir.'),
    'Async: coroutine<T> and coroutine<void>': (
        'Coroutine members', 'Coroutine üyeleri',
        'Timeout arguments are milliseconds. No mut requirement does not mean purity: handles share task state. WaitFor/Block synchronously wait on the calling thread; Poll does not. Within returns a task, uses Option for a value result, and requests source cancellation on timeout. Failure/cancellation is not successful None. Poll/Within require their std::async declarations, and value Within also requires Option. Coroutine<void> overrides the listed result signatures; other members match the value task.',
        'Timeout argümanı milisaniyedir. Mut gerekmemesi saflık demek değildir; handle\'lar task durumunu paylaşır. WaitFor/Block çağıran thread\'i bekletir; Poll beklemez. Within task döndürür; değer sonucunda Option kullanır ve timeout\'ta kaynağa iptal ister. Hata/iptal başarılı None değildir. Poll/Within std::async bildirimlerini, değer Within ayrıca Option ister. Coroutine<void> belirtilen dönüşleri değiştirir; diğer üyeler değer task\'ıyla aynıdır.'),
    'Generic/value pack members': (
        'Pack members', 'Pack üyeleri',
        'Use args.size and args.array as properties, not calls. A heterogeneous pack view is not automatically T[]. ToStaticArray<T> takes exactly one generic type argument and no runtime arguments; N is the pack count. Type-pack to runtime-array conversion is unsupported; values must match the chosen element type.',
        'args.size ve args.array özellik olarak kullanılır; çağrı değildir. Farklı türde pack görünümü otomatik T[] olmaz. ToStaticArray<T> tam bir generic tür argümanı alır, runtime argümanı almaz; N pack sayısıdır. Type-pack\'ten runtime diziye dönüşüm desteklenmez; değerler seçilen eleman türüne uymalıdır.'),
}
GROUPS = {
    'Reading and searching — no mutable receiver required': 'Okuma ve arama — mut alıcı gerekmez',
    'Operations producing new values — no mutable receiver required': 'Yeni değer üreten işlemler — mut alıcı gerekmez',
    'Type conversions — no mutable receiver required': 'Tür dönüşümleri — mut alıcı gerekmez',
    'In-place mutation — mutable receiver required': 'Yerinde değiştirme — mut alıcı gerekir',
    'Shared by both array types — no mutable receiver required': 'İki dizi türünde ortak — mut alıcı gerekmez',
    'Shared by both array types — mutable receiver required': 'İki dizi türünde ortak — mut alıcı gerekir',
    'Dynamic T[] only — mutable receiver required': 'Yalnızca dinamik T[] — mut alıcı gerekir',
    'Shared — no mutable receiver required': 'Ortak — mut alıcı gerekmez',
    'Shared — mutable receiver required': 'Ortak — mut alıcı gerekir',
    'Tree<K, V> only — no mutable receiver required': 'Yalnızca Tree<K, V> — mut alıcı gerekmez',
}
EXAMPLE = '''use std::option;

fn Entry() -> i32 {
    mut values: i32[] = [3, 1, 2];
    values.Sort();
    let first = values.Get(0usize);
    mut title = "  Wio  ";
    title.TrimInPlace();
    let unicode: text = u"Merhaba 🌍";
    return first.Value() == 1 and title == "Wio" and unicode.Count() == 9usize ? 0 : 1;
}'''


def main():
    entries = json.loads((ROOT / 'docs/reference/builtins.json').read_text(encoding='utf-8'))['entries']
    for locale in ('en', 'tr'):
        tr = locale == 'tr'
        title = 'Yerleşik üyeler' if tr else 'Built-in members'
        intro = ('Bu kayıtlar derleyicinin sağladığı mevcut üyelerdir; std kaynak dosyalarında metot gövdesi bulunmayabilir. İmzadaki parametre adı açıklayıcı etikettir, named-argument desteği iddiası değildir. T/K/V eleman/anahtar/değer; A/D tam alıcı; E/F somut enum/flagset; U alttaki tamsayı türüdür. Void payload dönüşü yok demektir. Ref/view başka üye kümesi yaratmaz; nullable alıcı önce daraltılır.' if tr else
                 'These are current compiler-provided members; their method bodies need not appear in std source. Parameter names in a signature are descriptive labels, not a claim of named-argument support. T/K/V are element/key/value; A/D are exact receiver types; E/F are concrete enum/flagset; U is the underlying integer type. Void means no payload return. Ref/view does not create another member set; narrow nullable receivers first.')
        migration = ('Result-first standart erişim geçişi `*` olarak sürer. Aşağıdaki gerçek Option ve doğrudan dönüşleri hayali Result imzalarıyla değiştirmeyin. Get/At/GetOr farklı hata davranışlarına sahiptir. Option/async bildirimleri gereken işlemlerde ilgili std modülünü yükleyin.' if tr else
                     'Result-first standard retrieval migration is `*`. Do not replace these real Option/direct returns with fictional Result signatures. Get/At/GetOr have different missing-value behavior. Load the corresponding std modules where Option/async declarations are required.')
        result = [f'# {title}', '', intro, '', migration, '']
        for section, notes in SECTIONS.items():
            selected = [x for x in entries if x['section'] == section]
            assert selected, section
            result.extend([f'## {notes[1 if tr else 0]}', '', notes[3 if tr else 2], ''])
            current_group = None
            for entry in selected:
                if entry['group'] != current_group:
                    current_group = entry['group']
                    if current_group:
                        result.extend([f'### {GROUPS.get(current_group, current_group) if tr else current_group}', ''])
                    result.extend(['| İmza | Davranış ve dönüş |' if tr else '| Signature | Behavior and return |', '| --- | --- |'])
                description = entry['descriptionTr'] if tr else entry['description']
                requirement = entry.get('requirementTr' if tr else 'requirement', '')
                result.append(f'| `{entry["signature"]}` | {description} {requirement} |')
            result.append('')
        result.extend(['## Örnek' if tr else '## Example', '', '```wio', EXAMPLE, '```', '',
                       '[Metin rehberi](text.md) · [Koleksiyonlar](containers.md) · [Asenkron](async.md)' if tr else
                       '[Text guide](text.md) · [Containers](containers.md) · [Async](async.md)', ''])
        (ROOT / f'docs/{locale}/builtins.md').write_text('\n'.join(result), encoding='utf-8')
    print(f'Rendered {len(entries)} reviewed intrinsic rows in English and Turkish.')


if __name__ == '__main__':
    main()
