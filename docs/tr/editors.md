# Editörler ve hata ayıklama

Editör istemcisi başka dil uygulamak yerine Wio proje/frontend sözleşmesini
yeniden kullanmalıdır. Renklendirme, analiz, build/run ve debug ayrı yeteneklerdir;
extension sürümünün eşleşmesi hepsinin tamamlandığını göstermez.

## VS Code

Release ile sağlanan VSIX'i kurun ve istenen Wio executable'ını seçin. Proje
analizi manifest'i bulup `wio project check` kullanmalı; her kayıtta tam native
build başlatmamalıdır. Tek kütüphane dosyası kontrolü executable Entry şartı
uyduramaz. Açık build/run komutu manifest'in native include, source, library
ve host ayarlarını kullanmaya devam eder.

## Rider, CLion ve Visual Studio *

V1 editör planı önce Rider okunabilirliği ve proje komutlarını, sonra ortak
JetBrains çekirdeğini CLion'da doğrulamayı, ardından Visual Studio entegrasyonunu
önceler. Renklendirme, parantez eşleme, katlama, girinti ve komutlar anlamsal
tamamlamadan önce sunulabilir. Yayımlanmamış istemciyi indirilebilir gibi
göstermeyin; araç kurulum sayfası gerçek paketleri belirtir.

## Ortak dil servisi *

Üretim servisi lexer/parser/ad/tür analizini derleyiciyle paylaşır. Kayıtta C++
derlemeden tanı, tamamlama, imza yardımı, hover, gezinme, referanslar, rename,
semantic token ve code action sunar. Kalıcı/artımlı workspace analizi ile istemci
protokol anlaşması mevcut tek seferlik `check` komutundan ayrı iştir.

## Hata ayıklama *

Native Debug build native debugger altyapısını kullanabilir; fakat iyi Wio
breakpoint, adımlama, yerel değer, kaynak eşleme ve karışık native frame desteği
entegrasyon ister. VM debug kendi runtime hook, stack/kaynak konumu ve değişken
görünümlerini ister. Debug bilgisi backend seçiminden bağımsızdır; Debug seçince
backend'in sessizce değişeceği vaadi yoktur.

## Formatter ve tanılar *

Formatter anlam değiştirmeden kabul edilen dil/std stilini izler. Tanılar sabit
kod, kaynak aralığı, not ve yararlı düzeltme ister. Tam ortak tanı kataloğu/logger
geçişi mevcut [hata kodları](diagnostics.md) referansının varlığından çıkarılamaz.

## Editör ile terminal farkını teşhis etmek

Önce terminalde `wio --version` ve `wio project check --project PATH` çalıştırın.
İstemciyi aynı executable'a yönlendirin; VS Code ayarı wio.executable'dır.
Yalnızca kopuk kaynak dosyası yerine manifesti içeren klasörü açın. Analiz,
native derleme ve başlatma hatalarını ayırmak için Wio: Check Current File,
Build Project, Run Project, Show Backend Information ve Show Output kullanın.

Terminal başarılı, editör hatalıysa executable sürümünü, proje yolunu, CWD'yi,
importları, native include ayarlarını ve argümanları karşılaştırın. Yanlış proje
keşfini aşmak için manifest include yollarını her dosyaya kopyalamayın. Kaydetme
tanısı native kod derlememeli; açık build hâlâ derleyebilir. Editörün yanlış
çağrısını susturmak için sahte Entry eklemek yerine kütüphane dosyasını kendi
kütüphane/proje hedef bağlamında tutun.

Rider/CLion/Visual Studio istemcileri ve tam Wio-aware debugging gerçekten
yayımlanana kadar `*` durumundadır. Native Debug/Release ile native/VM backend
bağımsızdır; native frame incelerken Debug'ı açık seçin. Üretilen C++ backend
teşhisine yararlıdır; Wio kaynak düzeyinde stepping'in yerine geçmez.
