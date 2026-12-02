# Türler ve null değerler

Wio, bir değerin gösterimini ve yaşam süresini değişkenin yazımından ayırır.
Tür denetimi iki backend de yürütülebilir kod üretmeden önce yapılır. `any`,
çalışma zamanında tür bilgisi taşıyan değerdir; tür güvenliğini kapatmaz.

## Temel ve birleşik türler

| Aile | Türler ve anlamları |
| --- | --- |
| İşaretli tamsayı | `i8`, `i16`, `i32`, `i64`, `isize` |
| İşaretsiz tamsayı | `u8`, `u16`, `u32`, `u64`, `usize` |
| Kayan nokta | `f32`, `f64`; genişlik yuvarlamayı etkiler |
| Metinsel | `char`, `string`, Unicode `text` |
| Mantıksal ve tür silmeli | `bool`, `any` |
| İkili ve karakter biçimleri | `bit`, `byte`, `uchar`; Unicode skaler için platform wide-character varsayımı değil `text`/`u32` API kullanılır |
| Payload yok ve native kimlik | `void`, `opaque` |
| Bileşik | component, tuple, dizi, sözlük, enum, flagset |
| Yönetilen kimlik | object ve interface handle |
| Ödünç erişim | `ref T` ve salt okunur `view T` |
| Çağrılabilir | örneğin `fn(i32) -> i32` |
| Native sınır | açıkça bildirilen opaque/native türler |

Pointer genişliğindeki tamsayılar hedef mimariye bağlıdır. `usize` değerinin her
zaman 64 bit olduğunu varsayarak serileştirmeyin; dosya/ağ biçiminde sabit genişlik seçin.

## Null her türün değeri değildir

Object/interface yönetilen handle modeline sahiptir. Component bir değerdir;
`string` ve `text`, null nesne kimliği yerine boş metin değerine sahiptir.
Boş string ile null handle farklı durumlardır. Boş dizi de eksik object demek
değildir. Referanslar sarkık yer tutucular olarak kullanılamaz. Eksik değeri
nasıl göstereceğinize karar vermeden tür kategorisine bakın.

Kullanıcı isteğe bağlı veri seçtiğinde `Option<T>` kullanılabilir. `Result<T>`
başarı veya hata bilgili başarısızlık taşır; nullable T değildir. V1'de standart
işlemlerin otomatik Result-first geçişi `*` olarak sürer.

## Açık nullable türler

Object/interface handle, opaque handle, fonksiyon değeri ve borrow açıkça nullable
yazılmadıkça null değildir. `null`, `T?` veya `any` türüne dönüşür; keyfi non-null
T'ye dönüşmez. Non-null T, T?'ye yükselir; tersi null olmadığının kanıtını ister.
Primitive, component, string/text ve koleksiyon `?` eklenerek nullable yapılamaz.

```wio
mut service: Service? = null;
let callback: (fn(i32) -> i32)? = null;
let observer: (view Service)? = null;
let slots: Service?[] = [Service(), null];
```

Parça Service tanımlı varsayar. `Service?[]` nullable handle array'idir;
array'in kendisi nullable olamayacağı için `Service[]?` geçersizdir.
`ref Service?` nullable depolamayı ödünç alır; `(ref Service)?`, non-null
depolamaya nullable borrow'dur. Birbirlerinin yerine kullanılamazlar.

Doğrudan nullable değişken başarılı non-null dalında ve null erken-return
guard'ından sonra daralır. Kısa devre koşul sağ operandın güvenliğini kanıtlayabilir.
Birleşik guard'lar her erişilebilir yolun garantilerini birleştirir. Atama
daraltmayı bozar; keyfi çağrılar mutable/global kanıtlarını geçersiz kılar.
Yeniden denetleyin veya kararlı yerel kopya kullanın. Kanıt olmayan yolda üye
erişimi derleme hatasıdır.
`Option<Service?>`, olmayan Option ile null içeren Option'ı ayırabilir;
ikisi de hata Result'ı değildir.

## Takma adlar ve nominal kimlik

`type Name = ExistingType;` okunabilir takma ad tanımlar. Ayrı bildirilen
component/object, alanları aynı görünse bile farklı nominal türdür. İki native
bildirimin C++ bellek yerleşiminin aynı olması onları birbirinin yerine kullanılabilir
yapmaz. Generic özelleştirmeler somut tür kimliğini korur.

## Enum, flag ve flagset

Enum adlandırılmış durumlardan birini seçer; flag işaretleyici türdür; flagset
adlandırılmış bitleri birleştirir. Native sınırda alttaki gösterime bakın.
Durum/değer işlemleri için [reflection](reflection.md) kullanın. Boş std
işaretleyici component'lerinin flag'e geçişi yalnızca sözleşme korunuyorsa yapılır `*`;
unit payload'lar mekanik olarak flag'e çevrilmez.

```wio
[Type(u8)]
enum Direction {
    North,
    East,
    South,
    West
}

[Type(u32)]
flagset Permission {
    Read = 1,
    Write = 2,
    Execute = 4
}

flag Dirty;
```

Durumlar kapsamlıdır: küresel `North` yerine `Direction::North` kullanılır.
`direction.Value()` bildirilen alt tamsayıyı döndürür; `direction.IsValid()` bu
gösterimin bildirilmiş bir duruma karşılık gelip gelmediğini sorgular. Native kod
bilinmeyen gösterim döndürebilir: reflection adı boş olsa da sayısı gözlemlenebilir.
Sayısal sıra, bildirim indeksi ve bit konumu farklıdır.

Tamsayıdan denetimli oluşturma için mevcut reflection'da `TryFromValue<T>`
(Option) ve `FromValue<T>` (katı hata) vardır. Dış enum verisini doğrulamak
yerine `fit` kullanmayın. Flagset işlemleri [yerleşik üyeler](builtins.md)
bölümündedir. `Clear` gibi kopya üreten işlemler sonucu atanmadıkça değişkeni
güncellemez. `flag`, tamsayı maskesi değil nominal işaretleyicidir.

## Array ve callable yazımı

`T[]` dinamik array; `[T; N]` derleme zamanı boyutlu array'dir. Fonksiyon değeri
`fn(T1, T2) -> R` yazılır; imzası türünün parçasıdır. Object handle array'i,
nesnelerin tüm grafiğini kopyalamaz; nesneleri paylaşır. Dictionary'nin anahtar
ve değer türleri kimliğe katılır. İndeksleme, boş literal, tuple ve span kuralları
için [koleksiyonlar](containers.md) bölümüne bakın.
