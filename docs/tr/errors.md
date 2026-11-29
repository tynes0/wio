# Result ve hata yönetimi

`std::Result<T>`, başarılı T veya `ResultError` taşır. Normal çağrı Result'ı
korur; kurtarma yöntemini çağıran seçer. `Option<T>` hata sözleşmesi olmadan
var/yok durumu taşır. V1 standart hata modeli değil, açıkça seçilen yardımcı türdür.

```wio
use std::result;

fn DoubleNonnegative(value: i32) -> std::Result<i32> {
    if (value < 0) {
        return std::Err<i32>(std::MakeResultError(
            std::ResultDomain::custom, 1, 0i64, "Expected a nonnegative value"));
    }

    return std::Ok<i32>(value * 2);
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

`std::UnitResult`, payload olmadan başarı için `Result<ResultUnit>` takma adıdır.
İç içe türü tekrarlamak yerine bunu kullanın. Mevcut std uyumluluk takma adları
da içerir; temizlik geçişi gereksiz genel yazımları kaldırır `*`.

## Result-first standart işlemler *

V1 denetimli erişim, ayrıştırma ve diğer hata üretebilen std işlemleri tutarlı
indis/anahtar/değer hatalarıyla Result kullanır. Hedefte `items.Get(index)` Result
döndürür, `items.Get!(index)` açar, `items.Get?(index)` aktarır. Geçiş tamamlanmadı:
bugünkü std tarayıcısı gerçek Option/Try/Raw imzalarını gösterir. Hedef API ileride
Result döndürecek diye mevcut Option işlemine `!` uygulamayın.

## Hata kimliği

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
