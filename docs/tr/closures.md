# Fonksiyon değerleri ve capture semantiği

Çağrılabilir değerin `fn(i32) -> i32` gibi bir imzası vardır. Bu her zaman ham
C fonksiyon pointer'ı değildir: lambda yakalanmış duruma ihtiyaç duyabilir.
İsimli fonksiyonlar, lambdalar, bağlı receiver'lar ve native callback adapter'ları,
görünen parametre türleri benzer olsa da farklı sahiplik ve ABI yükümlülükleri taşır.

## Türü yazılmış ve bağlamsal lambdalar

```wio
fn Map(value: i32, transform: fn(i32) -> i32) -> i32 {
    return transform(value);
}

fn Entry() -> i32 {
    let double: fn(i32) -> i32 = (value) => value * 2;
    let add = (left: i32, right: i32) -> i32 => left + right;
    return Map(20, double) + add(1, 1) == 42 ? 0 : 1;
}
```

Program 0 ile çıkar. double üzerindeki tür bilgisi lambda parametresinin türünü
sağlar; add parametre ve dönüşünü açıkça yazar. Yanlış tür döndürmek bir hatadır;
başka imzalı callable oluşturmaya izin vermez. Seçilen overload/generic
özelleştirmesi semantic analysis aşamasında sabitlenir.

## Capture neyi kopyalar?

```wio
component Sample {
    public value: i32;
}

object Shared {
    public value: i32;

    OnConstruct(value: i32) {
        self.value = value;
    }

    public fn Reader() -> fn() -> i32 {
        return () => self.value;
    }
}

fn Entry() -> i32 {
    mut number = 10;
    mut sample = Sample();
    sample.value = 20;
    let shared = Shared(30);
    mut borrowed = 40;
    let reference = ref borrowed;

    let readNumber: fn() -> i32 = () => number;
    let readSample: fn() -> i32 = () => sample.value;
    let readShared: fn() -> i32 = () => shared.value;
    let readBorrow: fn() -> i32 = () => deref reference;
    let readSelf = Shared(50).Reader();

    number = 11;
    sample.value = 21;
    shared.value = 31;
    borrowed = 41;
    return readNumber() == 10 and readSample() == 20
        and readShared() == 31 and readBorrow() == 41
        and readSelf() == 50 ? 0 : 1;
}
```

Bu da 0 ile çıkar. Capture her lambda oluşturulduğunda gerçekleşir:

| Yakalanan değer | Anlamı |
| --- | --- |
| Primitive | Anlık kopya; dış değişkene sonraki atama görülmez |
| Component | Değer kopyası; saklama alanı dış componentin alias'ı değildir |
| Object handle | Aynı object'e sahip olan kopya handle; alan değişimi görünür |
| ref/view | Sahip olmayan borrow kopyası; hedef canlı kalmalıdır |
| Object self | Geçici object'ten dönen lambda dâhil o receiver'ı canlı tutar |

Self'i canlı tutmak, ilgisiz ödünç stack verisinin yaşam süresini ayrıca uzatmaz.
Managed alanları olan componentin kopyası, her alanın kendi kopyalama sözleşmesini
izler; grafındaki bütün objectleri özyinelemeli klonlamaz.

## Değişim ve kaçış

Yakalanan kopyalar lambda içinde değiştirilebilir; ancak yakalanmış primitive'e
atama dış değişkene atama değildir. Paylaşılan değişim isteniyorsa örtük referans
capture beklemek yerine açık object kimliği veya geçerli borrow seçin. Kendini
yakalayan lambda'yı saklayan object de sahiplik döngüsü oluşturabilir; intrusive
RC bu döngüyü toplamaz.

Callable döndürmek veya saklamak, yakalanan her şeyin yaşam süresini korumalıdır.
İmzanın function pointer'a benzemesi kaçan stack borrow'u güvenli yapmaz.
Thread sınırını geçen işte sahiplik yeterli değildir: thread-transfer ve erişim
kuralları da geçerlidir. [Eşzamanlamaya](concurrency.md) bakın.

## Native callback'ler

Callable'ı yabancı koda vermeden önce native API'nin onu senkron çağırıp
çağırmadığını, saklayıp saklamadığını, başka thread'den veya kayıt kaldırma
sırasında çağırıp çağırmadığını belirleyin. Retained callback; kod/bağlam
sahipliği, açık release/unregister yolu ve gerekiyorsa foreign-thread entry ister.
Userdata, closure'ı C API'sinden geçirebilir; C++ fonksiyon adresini tahmin etmek
geçiremez. Gerçek [native callback sözleşmesini](native.md) ve anlaşılmış SDK
yeteneğini kullanın. Kitin tam ergonomik kapsamı hâlâ `*` durumundadır.
