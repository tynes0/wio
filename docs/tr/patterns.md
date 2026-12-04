# Ayrıntılı pattern matching

`match` girdisini bir kez değerlendirir ve kolları kaynak sırasıyla dener.
Pattern'i eşleşen ve guard'ı başarılı olan ilk kol seçilir. Switch benzeri
fallthrough yoktur. Match ifadesi değer üretir; match statement yalnızca yan
etki uygulayabilir ve uydurma varsayılan dönüş değeri gerektirmez.

## Literal, alternatif ve aralık kolları

```wio
fn Classify(value: i32) -> string {
    return match (value) {
        0: "zero";
        1 or 2: "small";
        3...9 if value != 5: "range";
        assumed: "other";
    };
}

fn Entry() -> i32 {
    return Classify(2) == "small" and Classify(9) == "range"
        and Classify(5) == "other" ? 0 : 1;
}
```

Bu 0 ile çıkar. Aralık kolu uçları içerir. Başarısız guard sonraki kola geçer;
match'i belirsiz bir değerle bitirmez. Son `assumed`, guard almayan fallback'tir.
Aralık pattern'i, her [aralık üyeliği koşul sözdiziminin](control-flow.md)
dondurulduğu anlamına gelmez.

## Dizi elemanlarını ayırmak

```wio
fn Sum(values: i32[]) -> i32 {
    return match (values) {
        [left, right] if left > 0: left + right;
        [only]: only;
        assumed: 0;
    };
}

fn Entry() -> i32 {
    return Sum([20, 22]) == 42 and Sum([7]) == 7
        and Sum([]) == 0 and Sum([0, 2]) == 0 ? 0 : 1;
}
```

Bu örnek 0.20.21'deki KI-029 düzeltmesinden sonra iki backend'de de 0 ile çıkar.
Konu bir kez değerlendirilir, binding okunmadan uzunluk kontrol edilir ve
başarısız guard kolun binding kopyalarını sonraki kol denenmeden temizler.
[Hata kaydına](../WIO_KNOWN_ISSUES.md) bakın. Pattern'ler tam
uzunlukla eşleşir: `[only]`, "ilk elemanı al,
kalanını yok say" demek değildir. Binding'ler değiştirilemez, kola yereldir;
guard ve kol gövdesinde kullanılabilir. Component binding'i değeri kopyalar;
object handle binding'i ortak kimliği korur. Binding'in değiştirilemez olması,
eriştiği object'in derin değişmezliğini sağlamaz.

## Result ve Option içerikleri

```wio
use std::result;
use std::option;

fn Read(result: std::Result<i32>) -> i32 {
    return match (result) {
        Ok(value): value;
        Err(error): -1;
    };
}

fn Optional(value: std::Option<i32>) -> i32 {
    return match (value) {
        Some(number) if number < 0: 0;
        Some(number): number;
        None(): -1;
    };
}

fn Entry() -> i32 {
    return Read(std::Ok(42)) == 42 and Optional(std::Some(-2)) == 0
        and Optional(std::None<i32>()) == -1 ? 0 : 1;
}
```

Bu 0 ile çıkar. Err, exception string'i değil yapılandırılmış hatayı bağlar.
Some ve None açık isteğe bağlı değer durumlarıdır. Başarı ve başarısızlığın
takma adı değillerdir; [Result-first](errors.md) kullanıcı düzeyindeki Option'ı
kaldırmaz.

## Kapsayıcılık ve tanılar

Bir ifade, kabul edilen her yolda uyumlu değer döndürmelidir. Eksiksiz kapsanan
enum/Option/Result alternatifleri assumed yazmayabilir. Guard tam kapsama
sağlamaz: her zaman doğru görünen kullanıcı koşulu bile başarısız olabilir.
Guard'sız durumu da kapsayın veya son fallback ekleyin.

Tekrarlı guard'sız alternatifler, aynı binding adı, uyumsuz girdi ve pattern
türleri, birden çok assumed, sonda olmayan assumed ve guard'lı assumed hatadır.
Statement, sahip olmadığı dönüş değeri kuralını karşılamak için assumed
gerektirmez. `_` belgelenen fallback yazımı değildir; gerektiğinde `assumed`
kullanın.

## Match mi kontrollü çağrı mı?

Her alternatifte anlamlı iş yapılacaksa match kullanışlıdır. Yerel kurtarma
gerekmeyen sıradan Result aktarımında kontrollü çağrı kullanın. Yalnızca aynı
Result'ı yeniden oluşturmak için unwrap etmeyin veya uygulama politikası olmadan
inandırıcı başarı değeri seçerek hatayı gizlemeyin. Native kaynaklarda seçilen
kol ve erken çıkış yollarının hepsi kaynak temizliği kurallarını izler.
