# Değişkenler ve başlangıç değerleri

`let` bağlamayı sabitler; `mut` yeniden atamaya izin verir; `const` derleyicinin
sabit olarak değerlendirebildiği bir başlangıç değeri ister. Bunlar birbirinin
yerine geçen performans ipuçları değildir. Bir bağlamanın sabit olması, o
bağlamayla erişilen yönetilen nesnenin tüm içeriğini değişmez yapmaz.

```wio
const Limit: i32 = 16;
let title = "counter";
mut count: i32 = 0;
count += 1;
mut message: string;
```

Türü yazılmış, başlangıç değeri olmayan bildirim türün izin verilen varsayılan
başlatmasını kullanır; C++'taki başlatılmamış ham bellek değildir. Hem tür hem
değer eksikse tür çıkarılamaz. Alan başlangıç değeri oluşturmanın parçasıdır;
[component](components.md) ve [object](objects.md) bölümlerine bakın.

## Tür çıkarımı ve sayısal literaller

Başlangıç ifadesi türü belirleyebilir. Beklenen tür, dizi elemanları dahil bir
literali sınırlandırabilir. Belirsiz genişliği seçmek için suffix kullanın:
`let sequence = 3u64;`. Sayısal dönüşüm ile literal çıkarımını karıştırmayın:
genel bir i64 değeri, alıcı i8 diye sessizce i8'e daraltılmaz.

## Sabitler

Sabit hesaplama sınırlıdır: mevcut uygulamada bağımlılık/ifade derinliği 128,
ziyaret edilen düğüm 16.384, katlanan metin 1 MiB ile sınırlıdır. Döngü veya kota
tükenmesi anlamsal hatadır; üretilen C++ sürprizi değildir.

Sabitler, derleyicinin sınırlı sabit ifade kuralları içinde skaler, enum/flagset,
`string` ve Unicode `text` değerlerini destekler:

```wio
const Product: string = "Wio " + "reference";
const Greeting: text = u"Merhaba 🌍";
```

Çalışma zamanı fonksiyon çağrısı, nesne ayırma veya normal bir değişken kendiliğinden
sabit ifade değildir. Yeniden atanmayacak çalışma zamanı değeri için `let`
kullanın. Sabit bağımlılık döngüleri ve geçersiz ifadeler derleme hatasıdır;
ertelenmiş başlatma değildir.

## Yaşam süresi ve varsayılan değerler

Referansın geçerli hedefi olmalıdır; varsayılan başlatma var olmayan depolamaya
güvenli ödünç erişim yaratmaz. Object handle null sözleşmesine göre boş olabilir;
string/component null ile aynı şey değildir. Nullable object'e erişmeden önce
canlı değerini doğrulayın. Özellikler arası başlatma ve lifetime uygunluk
denetimi `*` olarak sürer; constructor atlanamaz, borrow kısıtı kaldırılamaz.
