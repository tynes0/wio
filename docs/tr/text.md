# String ve Unicode text

Byte odaklı metin API'leri için `string`, Unicode skaler odaklı işlemler için
`text` seçin. UTF-8 byte indisi, Unicode code point, grapheme kümesi ve terminal
görüntü sütunu farklı birimlerdir.

```wio
use std::console as console;

fn Entry() -> i32 {
    let name = "Ada";
    let message = $"Hello, ${name}; result = ${2 + 3}";
    let greeting: text = u"Merhaba 🌍";
    console::PrintLine!(message);
    return 0;
}
```

## Literal ve interpolation

`u$"Hello ${name}"` interpolated Unicode text, `$"Hello ${name}"` string
üretir. Text güvenle UTF-8 string'e dönüşür; keyfi string byte'ları text olmadan
önce hata döndürebilen Unicode doğrulaması ister. Text wchar_t değildir.

Unicode literal `u"..."` biçimindedir. Normal/interpolated string kendi biçimini
korur. `${...}` dengeli bir ifade gömer; iç içe çağrı ve tırnaklı string içerebilir.
Çağrının içindeki tırnak dış string'i kapatmaz:

```wio
fn Label(value: string) -> string {
    return $"label: ${value}";
}

fn Entry() -> i32 {
    let nested = $"outer ${Label("inner")}";
    return nested == "outer label: inner" ? 0 : 1;
}
```

## İndisleme ve dönüşüm

`char` tam emoji/grapheme soyutlaması değildir. `string` byte indisleriyle keyfi
UTF-8 metni güvenli bölemezsiniz. Çözme, normalizasyon, case folding, grapheme
dilimleme ve görüntü genişliği için gerçek Unicode API'lerini kullanın.
Dış byte'ları Unicode'a çevirmek doğrulama ister; byte sayısını code-point sayısı
yerine sessizce koymak yerine hatayı koruyun.

String `ToI32` gibi dönüşümler ile `std::convert` ailesinin belirli hata
sözleşmeleri vardır. Normal, `!` veya `?` çağrısını seçmeden bugünkü yerleşik/std
imzasına bakın. Result-first birleştirmesi `*` olarak sürer.

## Oluşturma ve performans

Tekrarlanan değişmez birleştirme büyüyen içeriği kopyalayabilir. Builder,
append/reserve yolu depolamayı yeniden kullanıyorsa faydalıdır; yalnızca adı
daha düşük maliyet garantisi değildir. Binary çıktı için her byte'ı metne
biçimlendirmek yerine byte dizisi/buffer ve binary G/Ç kullanın. Gerçek iş yükünün
tahsis ve çalışma süresini ölçün. [Performans](performance.md) ile güncel
`builders`, `buffer`, `unicode`, `strings` referanslarına bakın.
