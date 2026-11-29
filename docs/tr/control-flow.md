# Koşullar ve yineleme

`if` dal seçer, `match` örüntü seçer, `return` fonksiyondan çıkar. Koşul operatörü
iki ifadeden birinin değerini seçer. İfade olarak kullanılan dalların sonuç
türleri uyumlu olmalıdır.

```wio
fn Category(value: i32) -> string {
    if (value < 0) {
        return "negative";
    }

    return value == 0 ? "zero" : "positive";
}
```

## Yineleme ve kaynak temizliği

Mevcut derleyici koşullu `while`, C biçimli `for` ve desteklenen `for-in`
yineleyici yüzeyini sağlar. `break` döngüden çıkar; `continue` sonraki yinelemeye
geçer. Kapsamdan çıkan yerel değerler gereken temizliği yine alır. Döngü çıkışı
sahip olunan native kaynağın bırakılmasını atlayamaz.

```wio
fn Sum(values: i32[]) -> i32 {
    mut total: i32 = 0;
    for (value in values) {
        total += value;
    }

    return total;
}
```

## Kanonik loop anahtar sözcüğü *

V1, `while` yerine `loop` kullanır. Geçiş ve koşullu/koşulsuz biçimin kesin yazımı
geliştirilmektedir; mevcut kodda yalnızca sözcüğü değiştirmenin kabul edildiği
varsayılmaz. Çalıştırılan mevcut örnekler, işaretli geçiş örneği sağlanana kadar
bugünkü yazımı kullanır. Kapsam, break/continue ve temizlik kuralları geçişte korunur.

## Range üyeliği *

Üyelik koşulları inceleme kapsamındadır; ancak örnek olarak konuşulan `if s in
5...10` kesin gramer değildir. Uçların dahil olması, boş/ters aralıklar, öncelik
ve operandların bir kez değerlendirilmesi birlikte belirlenmelidir. Mevcut kodda
`value >= low and value <= high` gibi açık karşılaştırma veya somut range
türünün gerçek `Contains` API'sini kullanın.

## Match

Birden çok durum veya tür örüntüsü kararı daha iyi anlatıyorsa iç içe `if`
yerine `match` kullanın. İfade match'i kabul edilen her yol için değer üretir;
deyim match'i eylem yapabilir. Örüntü bağlamaları seçilen kolun kapsamındadır.
C/C++ switch fallthrough davranışı varsaymayın; flagset'i tek enum durumu gibi
yorumlamayın. Desteklenmeyen veya eksik eşleştirme sessizce başka kolu seçmemeli,
tanı üretmelidir.

```wio
fn Describe(value: i32) -> string {
    return match (value) {
        0: "zero";
        1 or 2: "small";
        3...9 if value != 5: "range";
        assumed: "other";
    };
}
```

`Some(value)`/`None()` ve `Ok(value)`/`Err(error)` mevcut Option/Result payload'ını
açar. `[first, second]` tam uzunluklu array eşler. Bağlamalar boolean guard'ın
eriştiği değişmez, kola yerel değerlerdir. Guard kapsam tamlığını kanıtlamaz;
girdi bir kez değerlendirilir. Enum/Option/Result değer match'i tüm durumlar
guardsız kapsanıyorsa assumed istemez. Tekrarlanan guardsız durum hatadır.
Kullanılıyorsa `assumed` son ve guardsızdır. Deyim match'i hayalî sonuç değeri
veya gereksiz assumed kolu üretmek zorunda değildir.
