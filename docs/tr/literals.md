# Sözcüksel kurallar ve literaller

Kaynak yazımı tür çıkarımından önce token'ları belirler. Bu bölüm literal
gösterimini, bağlamsal türlemeyi ve runtime dönüşümü ayırır; tanıdık C/C++
yazımının yanlışlıkla Wio garantisi sayılmasını önler.

## Adlar, boşluk ve deyimler

Adın başında harf veya `_`, devamında harf, rakam veya `_` kullanın. Taşınabilir
genel API'ler ASCII tanımlayıcı kullanır. Unicode metin içeriği desteklenir;
bu, keyfi Unicode ad normalizasyonu garantisi değildir. Keyword ve kullanıcı
adları büyük/küçük harfe duyarlıdır. Belgelenen built-in attribute takma adları
istisnadır; genel ad araması harf duyarsız değildir.

Boşluk token'ları ayırır. Değişken, atama, ifade ve return sonundaki noktalı
virgül yerine newline geçmez. Gövdeleri süslü parantez ayırır. Boşluk token'ı
değiştirebilir: `+ +`, `++` değildir. Generic kapanışı ile ifade kaydırmasını
ayrıştırma bağlamı ayırır.

## Yorumlar

`#` ve `//` satırın kalanını tüketir. `#*`, ilk `*#` ile biten blok başlatır;
bloklar iç içe geçmez. Kapanmamış blok sözcüksel hatadır. `/* ... */` Wio yorumu
değildir; C++ örneğinden kopyalanmamalıdır. Tırnaklı literal içindeki yorum
işaretleri normal literal içeriğidir.

```wio
fn Entry() -> i32 {
    # Decimal, hexadecimal, binary and octal denote the same value.
    let decimal: u32 = 42;
    let hex: u32 = 0x2A;
    let binary: u32 = 0b101010;
    let octal: u32 = 0o52;
    #* This is a block comment. *#
    let letter: char = 'A';
    let code: i32 = letter;
    let nul: char = '\0';
    let message = $"${"Wio"}: ${hex}";
    return decimal == hex and hex == binary and binary == octal
        and code == 65 and nul == 0 and message == "Wio: 42" ? 0 : 1;
}
```

Program 0 ile çıkar. NUL karakter değeridir; boş literal veya her Wio string'e
dayatılmış sonlandırıcı değildir. Native C API kendi NUL-sonlu sınır
sözleşmesini dayatabilir.

## Sayısal token ve suffix

Tamsayı ondalık, `0x` hexadecimal, `0b` binary veya `0o` octal yazılır. Float,
`1.5`, `1e3`, `4.2E-1` gibi ondalık nokta veya üs kullanır. Tamsayı görünümündeki
`f32` suffix'li token da float literalidir. Rakam tabana uymalıdır. Float'a
integer suffix hatadır; bilinmeyen suffix kullanıcı literal türü oluşturmaz.

| Suffix | Seçilen tür |
| --- | --- |
| `i8`, `i16`, `i32`, `i64` | Karşılık gelen signed genişlik |
| `u8`, `u16`, `u32`, `u64` | Karşılık gelen unsigned genişlik |
| `isize`, `isz` | Pointer genişliğinde signed tamsayı |
| `usize`, `usz` | Pointer genişliğinde unsigned tamsayı |
| `i`, `u` | Sırasıyla i32, u32 |
| `f`, `f32`, `f64` | Sırasıyla f32, f32, f64 |

Suffix zorunlu değildir. Bağlamsız tamsayı aralığına göre i32, sonra i64, sonra
u64; bağlamsız float f64 seçer. Beklenen tür, türlü başlangıçta, çağrıda,
dönüşte ve koleksiyon elemanında suffix'siz literali sınırlar. Bu, runtime i64
değerine örtük daralma izni vermez. Doğrudan negatif literal `-128i8` gibi signed
minimumu destekler; eksi yine operatördür. [Sayısal kurallara](numbers.md) bakın.

## String, karakter ve escape

`"..."` byte-odaklı string, `'A'` tek byte-odaklı char üretir. Char literal
escape sonrasında tam bir karakter içermelidir; keyfi emoji veya çok byte'lı
Unicode grapheme değildir. Unicode içerik için text kullanılır.

Desteklenen escape'ler `\\`, `\"`, `\'`, `\0`, `\n`, `\r`, `\a`, `\b`,
`\f`, `\t`, `\v` biçimindedir. Bilinmeyen escape hatadır. C/C++ hex/Unicode
escape yazımını varsaymayın. Normal string escape edilmemiş kaynak newline'ını
aşamaz. İçerikte satır sonu isteniyorsa newline escape yazın.

## Interpolated ve Unicode literaller

`$"... ${expression} ..."` dengeli gömülü ifadeleri değerlendirir. Çağrı,
tırnaklı string, iç içe interpolation veya süslü parantez dış literali erken
kapatmaz. Normal tür, yan etki ve hata kuralları geçerlidir; metinsel macro
değildir. Mevcut lexer çok satırlı interpolation kabul eder; zorunlu çıktının
parçası olan newline için taşınabilir açık biçim `\n` kullanır.

`u"..."` doğrulanan Unicode text, `u$"..."` interpolated text üretir. Platform
wide string'i değildir. Geçersiz UTF-8 literal parçaları reddedilir. Text, byte
ve grapheme uzunluğu farklıdır; [Unicode text](text.md) sınırları açıklar.
Boolean literaller `true`/`false` biçimindedir; `null` evrensel uyumluluk değil
[açık nullable tür](types.md) kurallarını izler.

## Duration yazımı ve v1 sözleşmesi *

Mevcut lexer sayılarda `ns`, `us`, `ms`, `s`, `m`, `h` suffix'lerini tanır.
Bugünkü lowering bunları f32 saniye yapar; örneğin 500ms, 0.5 olur. V1 ayrı
duration türü ve açık bağlamsal sayısal dönüşüm tanımlar. Bu geçiş bitmemiştir.
Bugünkü unsigned-milisaniye Sleep API'sine `500ms` verip 500 anlamına geldiğini
varsaymayın; duration sözleşmesi tamamlanana kadar gerçek API birimini kullanın.
Adanmış byte-literal yazımı kesinleşmiş değildir; türlü byte/u8 sayı kullanın.

## Anahtar sözcükler ve bağlamsal adlar

| Grup | Yazımlar |
| --- | --- |
| Bildirimler | fn, let, mut, const, type, component, object, interface, extension, enum, flag, flagset, attribute |
| Primitive türler | i8/i16/i32/i64, u8/u16/u32/u64, isize/usize, f32/f64, byte, bit, bool, char, uchar, string, text, any, opaque, void |
| Değerler ve borrow | true, false, null, ref, view, deref, fit, is, self, super |
| Kontrol akışı | if, else, match, for, foreach, in, step, while, break, continue, return, when, where, assumed |
| Mantık | and, or, not |
| Modül/erişim | use, using, with, as, realm, public, private, protected |
| Async/application | async, await, spawn, detach, coroutine, system, application |
| Ayrılmış/uyumluluk yüzeyi | every, after, during, wait, yield, thread, loop, program |

Bir sözcüğün lexer'da tanınması, onunla ilişkili her gramerin uygulanmış olması
değildir. Ayrılmış token'dan tahmin yerine belgelenen mevcut loop/application/
async biçimlerini kullanın. Entry, OnConstruct ve OnDestruct bağlamsal özel
isimlerdir. Native/CppName attribute kimliğidir; bütün isimleri harf duyarsız
yapmaz. Dict, Tree, Result, Option ve Task tür/kütüphane yüzeyidir; birbirinin
yerine geçen primitive anahtar sözcükler değildir.
