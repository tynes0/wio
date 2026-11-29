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
