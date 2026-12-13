# Result ve hata yönetimi

`Std::Result<T>`, başarılı T veya `ResultError` taşır. Normal çağrı Result'ı
korur; kurtarma yöntemini çağıran seçer. `Option<T>` hata sözleşmesi olmadan
var/yok durumu taşır. V1 standart hata modeli değil, açıkça seçilen yardımcı türdür.

```wio
use Std::Result;

fn DoubleNonnegative(value: i32) -> Std::Result<i32> {
    if (value < 0) {
        return Std::Err<i32>(Std::MakeResultError(
            Std::ResultDomain::custom, 1, 0i64, "Expected a nonnegative value"));
    }

    return Std::Ok<i32>(value * 2);
}

fn Entry() -> i32 {
    let checked = DoubleNonnegative(21);
    if (checked.IsError()) {
        return 1;
    }

    return checked.Value() == 42 ? 0 : 1;
}
```

## Açık unwrap ve hata aktarımı

`Function!(argümanlar)` başarıyı açar, hatada panic üretir. Kurtarma kodundan
kaçınmak için değil, hata o yolu gerçekten sonlandırmalıysa kullanın.
`Function?(argümanlar)` başarıyı açar veya uyumlu Result döndüren çağırandan
hatayı aktarır. Kapsamdan çıkan yerellerin temizliği yine yapılır. İki belirteç
de hatasız fonksiyonu Result fonksiyonuna çevirmez.

`Std::UnitResult`, payload olmadan başarı için `Result<ResultUnit>` takma adıdır.
İç içe türü tekrarlamak yerine bunu kullanın. Mevcut std uyumluluk takma adları
da içerir; temizlik geçişi gereksiz genel yazımları kaldırır `*`.

## Result-first standart işlemler *

V1 denetimli erişim, ayrıştırma ve diğer hata üretebilen std işlemleri tutarlı
indis/anahtar/değer hatalarıyla Result kullanır. Hedefte `items.Get(index)` Result
döndürür, `items.Get!(index)` açar, `items.Get?(index)` aktarır. Geçiş tamamlanmadı:
bugünkü std tarayıcısı gerçek Option/Try/Raw imzalarını gösterir. Hedef API ileride
Result döndürecek diye mevcut Option işlemine `!` uygulamayın.

## Çağrı sözleşmesi

| Çağrı | Başarı | Hata |
| --- | --- | --- |
| `Read()` | `Result<T>` korunur | Kurtarma için yapısal hata korunur |
| `Read!()` | T açılır | Panic; varsayılan T döndürülmez |
| `Read?()` | T açılır | Aynı hata kapsayan `Result<U>` fonksiyonundan döndürülür |

Çağrı ve argümanları bir kez yürütülür. `UnitResult` dahil canonical Result
alias'ları aynı kurallara uyar. Başka realm'de yalnızca adı Result olan tür ve
`Option<T>` bu modifier'ları kazanmaz. İç içe Result örtük düzleştirilmez:
`Result<Result<T>>` açılınca `Result<T>` elde edilir.

## Hata kimliği

`Std::ResultCode`, taşınabilir hataları `ResultDomain::standard` (sayısal domain 6)
içinde tanımlar. Bu yeni kimlikler Console, I/O, dosya sistemi, runtime ve custom
domain kodlarının yeniden yorumlanması değildir. Eski domain değerleri 0–5 ve
kendi kodları korunur. Her zaman **domain ve code birlikte** karşılaştırılır.

| Kod | Değer | Anlam |
| --- | --- | --- |
| Unknown | 1 | Daha kesin sınıflandırması olmayan hata |
| InvalidArgument | 2 | İşlemin sözleşmesine aykırı argüman |
| OutOfRange | 3 | Kabul edilen sınırların dışında indis, aralık veya değer |
| NotFound | 4 | İstenen değer, anahtar veya kaynak bulunamadı |
| AlreadyExists | 5 | Oluşturma var olan kaynakla çakışıyor |
| PermissionDenied | 6 | Gerekli erişim reddedildi |
| IoFailure | 7 | Girdi/çıktı işlemi başarısız |
| InvalidEncoding | 8 | Geçersiz kodlanmış veri veya Unicode scalar |
| ParseFailure | 9 | Girdi gereken dilbilgisine uymuyor |
| Timeout | 10 | Süre sınırı doldu |
| Cancelled | 11 | Açık iptal işlemi durdurdu |
| Unsupported | 12 | Yetenek desteklenmiyor |
| InvalidState | 13 | İşlem mevcut durumda geçersiz |
| Overflow | 14 | Sonuç temsil edilemiyor |
| EndOfStream | 15 | Gerekli girdi tükendi |
| ResourceExhausted | 16 | Gerekli kapasite veya kaynak bulunamıyor |
| WouldBlock | 17 | Nonblocking işlem şu anda tamamlanamıyor |

Sıfır, hatasız kayıt için ayrılmıştır; taşınabilir hata kodu değildir. SDK aynı
değerleri `WioResultDomain::Standard` ve `WioResultCode` olarak sunar; dört alanlı
hata düzeni değişmez. Native kod özgün OS/kütüphane ayrıntısıdır. İnsan mesajı
çevrilebilir; kimlik belirlemek için metin ayrıştırılmamalıdır.

```wio
use Std::Result;

fn Entry() -> i32
{
    let error = Std::MakeResultError(Std::ResultCode::NotFound, -71i64, "missing");
    let contextual = error.WithContext("load settings");
    if (not contextual.Is(Std::ResultCode::NotFound)) return 1;

    if (contextual.nativeCode != -71i64 or error.message != "missing") return 2;

    let result = Std::Err<i32>(contextual);
    return result.IsError(Std::ResultCode::NotFound) ? 0 : 3;
}
```

`error.Is(code)` standard domain'i de denetler. `error.Matches(domain, code)` açık
bir domain/code çiftini karşılaştırır. `WithContext` kopya döndürür; üç makine
alanını koruyup boş olmayan bağlamı insan mesajının başına ekler. Özgün kayıt
değişmez. Boş bağlam mesajı değiştirmez.

Başarı için `Std::Ok<T>(value)` veya `Result<T>(value)`, hata için
`Std::Err<T>(error)` kullanılır. Tek argümanlı `Result<T>(error)` artık örtük hata
constructor'ı değildir: yalnızca hata kaydı geçerli bir T payload'ıysa kabul
edilir ve o durumda **başarıdır**. Böylece `Result<ResultError>` belirsiz olmaz.
`ResultFailure` düşük seviyeli constructor işaretidir; normal kullanımda
`Err`/`ErrUnit` tercih edilir. Başarılı Result'ın `ErrorValue()` çağrısı hatasız
kayıt döndürür; başarılı payload verisini hata olarak yorumlamaz.

`ResultError`; domain, code, native code ve message taşır. İşletim sistemi hatasını
sarmalarken yapısal kimliği koruyun; çevrilmiş insan mesajı sabit makine anahtarı
değildir. Native exception belgelenmiş köprü sınırında tutulmalıdır. Panic,
tamamlanmış task hatası ve bekleyen task ayrı durumlardır; "hazır değil" kendiliğinden hata değildir.

## Kurtarmayı doğru sınırda seçmek

| Durum | Kontrol akışı |
| --- | --- |
| Kullanıcı geçersiz değer girdi | ResultError'ı inceleyip düzeltilmiş girdi istemek |
| Eksik dosya beklenen politika | Her OS hatasını eksik saymak yerine o domain/code'u ele almak |
| Yardımcı kurtaramıyor | Uyumlu Result döndüren çağırandan aktarmak |
| Invariant kesinlikle geçerli olmalı | Yararlı tanı bağlamıyla açık unwrap/panic |
| Hatasız isteğe bağlı içerik | Uydurma hata değil kullanıcı düzeyi Option |
| Task pending | Await/poll; uydurma başarı değeri veya hata yok |

Makine kimliği olarak domain ve code'u, özgün OS ayrıntısı için nativeCode'u
kullanın. Çevrilmiş mesaj metnine göre dallanmayın. Bağlam eklerken özgün hatayı
koruyun. İçeriksiz başarı OkUnit'tir; null object veya boş hata kaydı değildir.
Native exception containment desteklenen sınır hatasını bildirir; önceki yazmaları
geri almaz. Aktarma/iptal temizlik yükümlülüklerini kaldırmaz; [sahipliğe](memory.md) bakın.
