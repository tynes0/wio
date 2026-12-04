# Asenkron işlemler ve coroutine

`async fn`, task handle ile daha sonra oluşacak değeri ayırır. Çağrı
`coroutine<T>` (`Task<T>` adıyla da sunulur) üretir; gövde içindeki `return` T
döndürür. Task, beklerken geçici olarak sıfır veya null içeren bir T değildir.

```wio
use std::async as tasks;

async fn ReadScore() -> i32 {
    await tasks::Sleep(2u64);
    return 42;
}

async fn Entry() -> i32 {
    let work = ReadScore();
    let score = await work;
    return score == 42 ? 0 : 1;
}
```

## Başlama, askıya alma ve tamamlanma

Async çağrı ilk askıya alma noktasına kadar çağıran thread'de hemen çalışır.
`await`, yalnızca beklemek için worker'ı bloklamadan tamamlanma sözleşmesini
tüketir. Askıya alma sonrası kod başka executor thread'inde sürebilir. Task
handle kopyası aynı tamamlanma durumunu paylaşır; işi yeniden başlatmaz. Birden
çok awaiter aynı sonucu değer/sahiplik sözleşmesine göre gözleyebilir.

Pending, ready, failed, cancelled ayrı durumlardır. Poll beklemez. Block/BlockOn
gibi açık bloklama işlemi senkron sınırdır ve çağıranı durdurabilir. Async Entry
bu sınırı process girişinde köprüler. İlerlemek için main executor isteyen işi
beklerken main executor'ı bloklamayın.

## Task üye işlemleri

`Start()` aynı task'a başka bir handle döndürür; `Detach()` handle döndürmeden
başlatır. Tamamlanan işi yeniden başlatmazlar. `IsReady()`, hata ve iptal dahil
terminal tamamlanmayı bildirir. `IsCancelled()` iptali ayırır; `IsFaulted()`
iptal dışındaki hatalı tamamlanmayı bildirir.

`WaitFor(milliseconds)` main executor'ı pompalayan senkron beklemedir. Başarıyı
değil, tamamlanmayı bildirir; süre dolunca iptal etmez. `Poll()` bloklamaz:
pending/ready/failed/cancelled durumu, uygunsa opsiyonel değer ve hata metni
verir. Tekrarlı `Poll()` ve `Block()` saklanan sonucu tüketmez: değer payload'ı
kopyalanır, object handle'ı nesne kimliğini korur.

`Within(milliseconds)` yeni task döndürür. Süre aşımı kaynağı iptal edip
`None<T>` (void için `false`), tamamlanma `Some<T>` (void için `true`) döndürür.
Mevcut void biçimi başarıyı değil tamamlanmayı bildirir; hata sonucu önemliyse
`Poll()`/`Block()` kullanın. Değer task'ının hatası türetilen task'a aktarılır.
`CancelAfter(milliseconds)`, süre dolunca bitmemiş kaynağı iptal eden timer
task'ı döndürür; sıfır süre hemen uygulanır. Geç iptal yayımlanan sonucu silmez.

Bunlar mevcut API'lerdir; ilerideki Result-first/duration geçişi değildir.

## Yapısal sahiplik

`async scope`, spawn edilen çocuklara sahip olur. Normal çıkış gerekli çocukları
birleştirir; terk edilen/hatalı yollar kapsam politikasına göre iptal ve temizlik
yapar. `spawn worker` CPU/devam işini, `spawn blocking` sınırlı blocking executor'ı
seçer. Bilerek detach edilen iş bu sahiplikten çıkar ve açık kapanış politikası
ister. Ham ödünç capture, detach edilerek güvenli yapılamaz.

## Main thread ve iptal

`await main` aynı coroutine'i bağlı main executor'da sürdürür. Application runner
yaşam döngüsü/update sınırlarında onu pompalar; özel host kendisi bağlayıp drain
etmelidir. İptal işbirliklidir: desteklenen beklemeyi uyandırabilir, native syscall
veya keyfi C++ callback'i zorla öldürmez. Tamamlanma sonrası iptal yayımlanan
sonucu silmez.

## Duration ve standartlaşma *

Bugünkü sleep/deadline yardımcılarında işaretsiz milisaniye API'leri vardır.
Kanonik duration değeri ve bağlamsal sayısal literal kolaylığı planlıdır;
dönüşüm birimi/yuvarlama sözleşmesi kesinleşmelidir. Mevcut timeout yardımcıları
Option veya readiness snapshot döndürebilir. Result-first geçişi pending'i normal
durum olarak korumalı; "hazır değil" için yapay hata üretmemelidir.
