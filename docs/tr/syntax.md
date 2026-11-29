# Kaynak dosyaları ve sözdizimi

`.wio` dosyaları import ve bildirimler içerir. İfadeler ile alan bildirimleri `;`
ile biter; bloklar süslü parantez kullanır. Anahtar sözcükler büyük/küçük harfe
duyarlıdır. Yerleşik attribute takma adları belgelenmiş bir istisnadır; tüm
isimlerin harf duyarsız olduğu anlamına gelmez.

```wio
use std::console as console;

// A realm qualifies names; it does not allocate an object.
realm demo {
    fn Twice(value: i32) -> i32 {
        return value * 2;
    }
}

fn Entry() -> i32 {
    console::PrintLine!(demo::Twice(21));
    return 0;
}
```

## İsimler ve erişim

`realm::Name`, realm veya tür düzeyindeki ismi; `value.member`, bir örneğin alanını
ya da metodunu seçer. İçe aktarılan modül yolu ile bildirilen realm aynı olmak
zorunda değildir. `use std::vector` ifadesinden `std::vector` adlı realm bulunduğu
sonucunu çıkarmayın; API'nin tam sahibine bakın. [Import](modules.md) bölümü ad
çözümleme ve takma adları açıklar.

## Literaller

Tamsayılar, kayan noktalı sayılar, boolean değerler, string ve karakter
literalleri, diziler ve sözlükler birer ifadedir. `u64` gibi suffix'ler çıkarım
gerektiğinde sayısal türü seçer. Beklenen tür bir literali sınırlandırabilir;
bilinen türü her kullanımda suffix ile tekrarlamak gerekmez. `'\0'` boş string
değil, NUL karakteridir.

Satır yorumu için `//` veya `#`, blok yorumu için `#* ... *#` kullanın. Bloklar
iç içe değildir; C/C++ `/* ... */` biçimi Wio yorumu değildir. String içindeki
tırnakları escape edin. Interpolated string gömülü ifadeleri değerlendirir;
iç içe ifadeler ve gösterim sınırları için [metin](text.md) bölümüne bakın.

## Attribute

V1 bildirim ekleme sözdizimi baştaki köşeli parantezlerdir:

```wio
using cpp::header("metrics.h");

[Native, CppName("metrics::Count")]
fn NativeCount() -> i32;
```

Eski ekleme biçimlerinin kaldırılması `*` olarak sürer; bugünkü std kaynaklarında
eski yazımlar bulunabilir. Yeni örnekler köşeli parantez kullanır.
`using cpp::header(...)` geçerlidir; rakip bir attribute ekleme biçimi değildir.

## Gramer sınırları

Lexer'da bir sözcüğün bulunması her kullanımının desteklendiğini göstermez.
[Operatörler](operators.md), [yineleme](control-flow.md) ve [durum](status.md)
bölümleri açık v1 ayrıntılarını belirtir. Makinece okunabilir tam normatif
gramer ve uygunluk testlerinin tamamlanması `*` olarak sürer.
