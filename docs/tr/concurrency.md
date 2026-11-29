# Thread ve eşzamanlama

Asenkron ve paralel yürütme farklıdır. Coroutine yeni thread açmadan askıya
alınabilir; worker işi çağıranla aynı anda çalışabilir. Paylaşılan değiştirilebilir
durum için yalnızca task sarmalı değil, uygun eşzamanlama seçin.

## Aktarım güvenliği

Primitive ve yapısal aktarım güvenli component değerleri desteklenen executor
sınırlarını geçebilir. Ödünç `ref`/`view`, ham opaque handle, iç callable veya
eşzamanlanmamış object otomatik aktarılabilir değildir. Send/Sync işaretleri tür
yazarının sözleşmesidir; kilit eklemez veya güvensiz native kodu onarmaz.

## Eşzamanlama araçları

Mevcut `concurrency` modülü mutex/condition/atomic/thread ve channel/future/promise
yüzeyleri sağlar. Somut işlemin sahiplik ve timeout sözleşmesini okuyun.
Lock/unlock ile notify/wait sırası farklı işlemlerdir. Bildirim başarılı diye
koşulun doğru olduğunu varsaymayın; primitive gerektiriyorsa korunan durumu
tekrar denetleyin. Başka thread erişebilirken mutex'i yok etmeyin.

## Sınırlı executor'lar

CPU/devam, blocking ve portable G/Ç havuzlarının işleri ve sınırlı kuyruk
politikaları farklıdır. Tüm bloklayan işleri continuation havuzuna atmak async
ilerlemeyi aç bırakabilir. Kuyruk dolması, kapanış ve iptal edilen kabulün
belirli davranışı olmalıdır. Ortam ayarları runtime başlamadan yapılır; sonradan
değiştirmek canlı havuz boyutlandırma API'si değildir.

## GUI ve yabancı thread

UI/render API'si çoğunlukla sahibi thread'i ister. Main executor veya dispatcher
kullanın ve sahibi thread'de drain edin. Keyfi thread callback'i affinity
kurallarını aşamaz. Yabancı thread'den native callback onaylı giriş adapter'ı,
canlı bağlam ve exception sınırı gerektirir.

## Kapanış ve v1 doğrulaması *

Native bağımlılığı bırakmadan yeni işi durdurun, sahip task'ları tamamlayın/iptal
edin ve gereken temizliği drain edin. DLL unload edildikten sonra nesneyi tutan
task, referans sayısı sıfırdan büyük olsa da güvenli değildir. Tam stres/race/
unload kabulü `*` olarak sürer; dil eşzamanlanmamış yazmaların belirli sırada
çalışmasını vaat etmez.

## Join edilen atomik sayaç

```wio
use std::concurrency as threads;

fn Entry() -> i32 {
    let total = threads::AtomicI64(0i64);
    let first = threads::Thread(() => {
        mut index = 0;
        while (index < 100) {
            total.Add(1i64);
            index += 1;
        }
    });
    let second = threads::Thread(() => {
        mut index = 0;
        while (index < 100) {
            total.Add(1i64);
            index += 1;
        }
    });
    first.Join();
    second.Join();
    return total.Load() == 200i64 ? 0 : 1;
}
```

İki closure, kopya primitive sayaç değil aynı thread-safe atomik object'i tutar.
Join son okumadan önce iki worker'ın da bittiğini belirler. Atomiği sıradan
object alanıyla değiştirmek güvenliği korumaz. Atomik dönüş/compare-exchange
semantiği için C++ memory-order argümanı varsaymak yerine mevcut [std
imzalarına](stdlib.md) bakın.

## Kanal, future ve kapanış

Channel<T> bloklamayan kuyruk tarzı koordinasyondur; BlockingChannel<T> veri
bekleyebilir. Close kabulü bitirir; zaten kuyrukta olan değerler o türün
sözleşmesiyle tüketilebilir. Başarılı receive ile boşaltılmış kapalı kanal
farklıdır. Mevcut TryReceive/Receive uyumluluk sonuçları Option olabilir;
geçişten önce Result çağrı operatörleri uygulamayın.

Promise<T>, Future<T>'ye bir tamamlanma yayımlar. İkinci Complete ikinci sonuç
değildir. AwaitFor timeout üreticinin durduğu anlamına gelmez; üreticiyi kendi
sözleşmesiyle join veya iptal edin. Mutex/condition kodunda koşulu koruyun,
yeniden denetleyen döngüde bekleyin; kilide ihtiyaç duyan worker'ı join etmeden
kilidi bırakın. Notify saklanan uygulama durumu değildir. Üreticileri durdurun,
kanalları kapatın, worker'ları join edin, sonra ortak native bağımlılıkları bırakın.
Önceki işlem hata verse de bu kurallar geçerlidir.
