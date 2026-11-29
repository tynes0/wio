# Operatörler ve dönüşümler

Aritmetik, karşılaştırma, atama ve mantık operatörleri tür denetimli işlemlerdir.
Seçilen overload ve sonuç türü backend üretiminden önce sabitlenir. Karma bir
ifadede niyet belirsizleşiyorsa parantez kullanın.

```wio
mut count: i32 = 2;
count += 3;
let positive = count > 0;
let label = positive ? "positive" : "other";
let bounded = 500 fit i8;
```

## Sayısal davranış

Normal tamsayı aritmetiği bildirilen genişlikte belirli modüler davranış kullanır.
Sıfıra bölme ve sıfırla kalan işlemi çalışma zamanı hatasıdır. Taşarak dönme
istenmiyorsa checked veya saturating API kullanın. Bugünkü checked sayısal
yardımcılar `Option` döndürebilir; Result-first geçişi `*` olarak sürer.

`f32` işlemleri f32 sınırında yuvarlanır. Sonucu f64'e genişletmek kaybolan
hassasiyeti geri getirmez. Native/VM karşılaştırması genişlik hatasını toleransla
saklayamaz. Sayısal uygulamada algoritmanın hata toleransı ayrıca seçilir;
bu, backend uygunluk denetiminden farklıdır.

## fit

Uygulanmış açık dönüşüm biçimi `ifade fit Tür` şeklindedir. Sayısal daraltma
desteklenen sınırlandırma/kesme sözleşmesini izler; belleği denetimsiz yeniden
yorumlamaz. Örneğin `500 fit i8`, 127 verir. Metinsel sayı string/convert API'si
ile ayrıştırılır; `"42" fit i32` bir sayı ayrıştırma işlemi değildir.

Object/interface dönüşümleri ve `is` testleri dinamik kimlik kullanır.
`if (value is SomeInterface fit selected)` başarılı dalda türü doğrulanmış
bağlama sağlar. Keyfi component yerleşimlerini birbirinin yerine geçirmez.

## fit ile cast ayrımı *

V1 dönüşüm niyetlerini ayırır; ancak tam `cast`/`fit` matrisi henüz
kesinleştirilmelidir. Taşma, sonlu olmayan sayılar, başarısız object dönüşümü,
`any`, nullable değer ve referans için ayrı kurallar gerekir. `cast`, denetimsiz
pointer kaçış kapısı olarak tanımlanmış değildir. Karar uygulanana kadar tahminî
sözdizimi yerine mevcut `fit` ve denetimli std dönüşümlerini kullanın.

## Değiştirme ve değerlendirme

Artırma/azaltma değiştirilebilir depolama ister. Prefix ve postfix aynı alanı
değiştirirken farklı ifade değeri üretir. Birleşik atama hedefini bir bellek
konumu olarak değerlendirir; indisli alıcının yan etkilerini tekrarlamamalıdır.
Mantık koşullarında `and`, `or`, `not` kullanılır. Operatör overload'ları için
[fonksiyonlar](functions.md), farklı çağrı belirteçleri `!` ve `?` için
[hatalar](errors.md) bölümüne bakın.

## Bağlanma sırası ve pipeline

Mevcut gruplar güçlüden zayıfa şöyledir: `fit`; erişim/çağrı/indis; prefix
(`ref`, `deref`, `await`, `spawn`, `detach`, `not`, `!`, `~`, artırma/azaltma);
çarpma/bölme/kalan; toplama/çıkarma; kaydırma; range; ilişkisel; eşitlik/`is`;
bitwise `&`, sonra `^`, sonra `|`; mantıksal and, sonra or; pipeline; atama.
Atama sağdan bağlanır. Ayrıştırma, genel `in` üyeliği dahil anlamsal destek
kanıtı değildir. Karışık dönüşüm ve koşul ifadelerinde C++ önceliği varsaymak
yerine parantez kullanın.

`value |> F` ve `F <| value`, `F(value)` çağrısıdır. Mevcut argüman varken
`value |> F(a, b)` değeri başa, `F(a, b) <| value` sona ekler. Değer bir kez
değerlendirilir. `|>` soldan, `<|` sağdan bağlanır. Overload/generic denetimi
normal çağrı denetimidir; shell borusu değildir. `condition ? yes : no`
yalnız seçilen kolu değerlendirir; hata aktarma çağrı biçiminden ayrıdır.
