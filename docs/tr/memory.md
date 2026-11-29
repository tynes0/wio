# Sahiplik ve kaynak temizliği

Wio native ve VM backend'leri aynı sahiplik sözleşmesini paylaşır. Backend
değeri farklı gösterebilir; ancak değer kopyasını alias yapamaz, object retain
işlemini kaybedemez veya native kaynağı iki kez bırakamaz.

## Değer, handle ve borrow

Component ve koleksiyon değerleri türlerinin değer semantiğini izler. Object
handle yönetilen kimliğin payına sahip olur. `ref` ve `view` bir konumu sahip
olmadan ödünç alır. Object handle içeren component kopyalanırken component
depolaması kopyalanır, aynı object kimliği retain edilir. Bu nedenle her Wio
atamasını topluca "derin kopya" diye açıklamak doğru değildir.

## Kapsam temizliği

Değer kapsamdan çıkarken, `return`, döngü çıkışı ve Result hata aktarımı dahil,
temizlik yapılır. Başarısız oluşturma önceden edinilen parçaları temizler.
Sahip değerin taşınması temizlik yükümlülüğünü devreder; ikinci bırakma eklemez.
WIR copy/move kararları kaynak dilin davranışını korumalıdır.

## Native kaynaklar

Sahip olunan dosya/socket/process/yabancı kaynak için tek bırakma yetkilisi
gerekir. Native pointer ödünç almak bu yetkiyi devretmez. Açık `Close` hata
döndürebilir ve wrapper yok edilmeden çağrılabilir. "Wrapper canlı" ile "kaynak
açık" durumlarını ayırın. Ödünç native kaynağı Wio wrapper kapsamdan çıkıyor
diye elle yok etmeyin.

## Koleksiyon ve span

Span/view arkasındaki depolamanın geçerli kalmasını ister. Depolamayı büyütmek
veya değiştirmek ödünç adresleri geçersizleştirebilir. Pool handle geçerli owner
ve generation ister; iade edilmiş slot yeniden kullanıldığında eski handle
geçerli hâle gelmemelidir. Denetimleri pointer aritmetiğiyle aşmak yerine gerçek
buffer/pool API'sini kullanın.

## Döngüler ve thread

Intrusive referans sayımı döngü toplama değildir. Sahiplik döngülerini bilinçli
kırın. Thread aktarımı da sahiplik ve eşzamanlama kurallarını izler; atomik
referans sayacı object alanlarını kendiliğinden kilitlemez. Değiştirilebilir
veri paylaşmadan [eşzamanlılık](concurrency.md) bölümünü okuyun.

## Kalan v1 doğrulaması *

Tam lifetime/başlatma matrisi, desteklenen tüm native exception/iptal yollarında
tam bir kez temizlik ve SDK'lar arası kapsam kabul çalışması olarak sürer.
Bunlar uygunluk yükümlülüğüdür; backend'e özel sahiplik modu izni değildir.
