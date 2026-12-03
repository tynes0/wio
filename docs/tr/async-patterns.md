# Async scope, iptal ve deadline

Önce [async modelini](async.md) okuyun. Task handle, kısmen başlatılmış sonuç
değil ilerideki tamamlanmayı temsil eder. Aşağıdaki tarifler task sahipliğini,
executor seçimini, timeout gözlemini ve iptali ayırır. Mevcut milisaniye API'lerini
kullanırlar; ayrı duration türüne geçiş `*` durumundadır.

## Eşzamanlı alt işleri sahiplenmek

```wio
use std::async as tasks;

async fn Part(value: i32, milliseconds: u64) -> i32 {
    await tasks::Sleep(milliseconds);
    return value;
}

async fn Total() -> i32 {
    mut result = 0;
    async scope with deadline(1000u64) {
        let left = spawn Part(20, 2u64);
        let right = spawn Part(22, 1u64);
        result = (await left) + (await right);
    }

    return result;
}

async fn Entry() -> i32 {
    return (await Total()) == 42 ? 0 : 1;
}
```

Bu 0 ile çıkar. İki task da sonuçlardan biri tüketilmeden oluşturulur. Left'i
await etmek right'ın ilerlemesini engellemez. En yakın async scope, spawn ettiği
alt işlere sahiptir ve çıkmadan önce bu sahiplik sınırını kapatır. Scope içindeki
return gerekli temizliği bırakamaz. Scope deadline'ı bir politikadır; kesin
gerçek zamanlı sonlandırma garantisi değildir.

## Farklı sahip değil executor seçmek

`spawn worker Compute()` ve `spawn blocking ReadForeignData()`, işi nerede
çalıştıracağını seçerken sözcüksel scope sahipliğini korur. Hesaplama/continuation
için worker; kaçınılmaz bloklayan işlem için blocking kullanın. Sıradan async
çağrısı ilk askıya alınmaya kadar çağıran üzerinde hemen başlar; async, "her
çağrıda yeni işletim sistemi thread'i oluştur" demek değildir.

`await main`, bağlanmış ve pompalanan main executor gerektirir. Application
runner bunu sağlar; özel host açıkça yapmalıdır. Worker'a gönderilen callable'ın
capture ve thread-transfer sözleşmeleri geçerli olmalıdır. Sahip object handle'ı
kopyalamak onun değişebilir alanlarını senkronize etmez.

## Değer uydurmadan durumu gözlemlemek

| Gözlem | Tüketicinin yapabileceği |
| --- | --- |
| Pending | Başka işe devam veya await; henüz T içeriği yoktur |
| Ready | Yayımlanmış sonucu desteklenen API ile tüketmek |
| Failed | Hata incelemek/aktarmak; varsayılan T kullanmamak |
| Cancelled | İptali terminal sonuç olarak ele almak |

Mevcut task Poll, isteğe bağlı değer/hata içeren durum görüntüsü döndürür;
sonraki gözlemin değişmeyeceğini taahhüt etmez. `WaitFor` false döndürürse gözlem
süresi dolmuştur; task zorla öldürülmüş değildir. `.Block()`/BlockOn açık senkron
beklemelerdir. Task'ın ilerlemek için ihtiyaç duyduğu executor'ı bloklamayın.

## Mevcut kütüphaneyle ele alınabilir iptal

```wio
use std::async as tasks;

async fn Slow() -> i32 {
    await tasks::Sleep(1000u64);
    return 42;
}

fn Entry() -> i32 {
    let source = tasks::CancellationSource();
    source.Cancel();
    let outcome = tasks::TryWithCancellation<i32>(Slow(), source.Token()).Block();
    let cancelled = outcome.IsNone() and source.IsCancelled();
    tasks::ShutdownRuntime();
    return cancelled ? 0 : 1;
}
```

Bu native ve VM backend'lerinde 0 ile çıkar. Mevcut Try yardımcısı bilerek Option
sonuç döndürür. `.Block()` açık senkron beklemedir ve saklanan sonucu tüketmez;
değer içerikleri kopyalanır, object handle'ları kimliğini korur. Ayrı task üye
durum/kontrol yüzeyinin VM eksikleri sürüyor `*` (KI-034);
[hata kaydına](../WIO_KNOWN_ISSUES.md) bakın. Bu, bugünkü
API'nin belgesidir; nihai Result-first isim/imzası değildir. Token'ı işlemden
önce iptal etmek `Slow()` argümanının hiç değerlendirilmediği anlamına gelmez:
argümanlar yardımcıya ulaşmadan değerlendirilir. Geri alınamaz yan etkiyi iptal
kontrolünden önce koyup iptalin onu geri almasını beklemeyin.

## Timeout, temizlik ve detach

İptal işbirliklidir. Desteklenen beklemeler uyanabilir; fakat keyfî native
syscall/callback kendi iptal mekanizmasını isteyebilir. Tamamlanma ile iptal
isteğinin yarışında terminal durum tanımlı olmalıdır; geç istek yayımlanmış değeri
silmez. Başarısız, iptal edilmiş ve erken return yollarında temizlik ve tam bir
kez release kuralları geçerlidir.

`detach`, sözcüksel join'den bilerek ayrılır. Spawn'ın performans eşanlamlısı
değildir: ayrılmış iş process/application kapanış sahipliği ister ve süresi dolan
stack borrow yakalamamalıdır. Select/race yardımcıları tamamlanma seçer; API
açıkça söylemiyorsa bütün kaybedenleri iptal ettiklerini varsaymayın. Nihai
Result-first API'leri, duration birimleri ve tam backend/host doğrulaması `*`
durumundadır; mevcut [std imzalarına](stdlib.md) bakın.
