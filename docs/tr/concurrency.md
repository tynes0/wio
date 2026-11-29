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
