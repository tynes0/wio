# Native ve VM backend

Wio programın türlendirilmiş anlamını analiz eder, Typed WIR ve Lowered WIR
oluşturur, ardından backend seçer. Native C++ üretimi ve bytecode üretimi bu
indirgenmiş sözleşmenin ayrı tüketicileridir. VM yorumlayıcıdır; JIT değildir.

| Soru | Native | VM |
| --- | --- | --- |
| Wio gövdesinin yürütülmesi | Üretilen C++ makine koduna derlenir | Wio bytecode runtime tarafından yorumlanır |
| Tipik derleme maliyeti | C++ derleme ve bağlama | Bytecode üretimi ve gerekli native hazırlık |
| C/C++ entegrasyonu | Native bağlamalar ve runtime | Native koda registry/adapter köprüsü |
| Executable | Native yürütülebilir | Paketlenmiş runner, bytecode ve native destek |
| Shared/static library | Derlenmiş modül | Bytecode gömme wrapper'ı ve uyumlu VM runtime |
| Dil davranışı | Aynı Wio sözleşmesi | Aynı Wio sözleşmesi |

## Derleyici aşamalarının sınırları

Kaynak ağacındaki C++ tüketicileri `wio::pipeline`, `wio::typed_wir`,
`wio::lowered_wir`, `wio::cpp_backend` veya `wio::bytecode_compiler` hedeflerini
CLI facade'ından bağımsız bağlayabilir. `WIO_PIPELINE_ONLY=ON`, bunları native
driver, VM yürütme motoru, native runtime ve generated-code toolchain olmadan
yapılandırır. Değer tabanlı model/verifier, lowering ve backend bağımlılık
grafiğinde frontend/semantic hedefi yoktur; yalnız AST→Typed builder bunları ister.

`CompilerPipeline::run`, başarılı frontend analizini alır; analiz, doğrulanmış
Typed WIR, canonical Lowered WIR, C++ metni veya doğrulanmış bytecode sonrasında
durur. Trace, tahmini iş değil gerçekten başlatılan aşamaları kaydeder. Başarısız
girdi sonraki aşamaları başlatmaz; frontend tanıları `AnalysisResult` üzerinde kalır.
IR; tip/sembol tanımlarını, kaynak yollarını ve metadata'yı değer olarak sahiplenir.
Kaynak AST, analyzer/tip bağlamı ve üreten thread sona erdikten sonra da yaşar.
Frontend sahibi yalnız Typed WIR oluşturulurken canlı kalmalıdır; C++/bytecode
üretimi bu sahibin depolamasına tutunmaz.

CLI aynı API'leri kullanır. Ayrı `NativeCompilerDriver`, compile/archive/link
için açık toolchain/girdi/cache/yayınlama durumunu alır; Wio parse etmez ve global
CLI flag'lerini okumaz. Check için gereken native header keşif/doğrulaması frontend
hazırlığıdır; native derleme değildir. Yalnız bytecode üretmek C++ üretmez; VM
projesinin foreign binding veya embedding wrapper adımları yine kendi native
build/cache işlemlerini gerektirebilir.

Bunlar kaynak ağacı compiler API'leridir; kurulu embedding SDK'sı veya yeni dil
servisi değildir. Proje/import keşfi ve CLI argümanları mevcut sahibinde kalır;
CLI'ın tamamının reentrant olduğu iddia edilmez.

## Backend seçimi

```sh
wio project run --backend native
wio project run --backend vm
wio project build --backend vm
```

Varsayılan native'dir. Debug/Release ayarı backend seçiminden bağımsızdır.
VM seçimi otomatik Debug seçmez veya C++ kütüphanesi kullanılamaz demek değildir.
Native seçimi de yalnızca Release çalıştırma zorunluluğu yaratmaz.

## VM derlemesi neden C++ çağırabilir?

Standart adapter'ın kapsadığı executable önceden derlenmiş producer'ı kullanıp
proje C++'ı olmadan bytecode üretebilir. Özel native bağlama ilk build'de veya
native sözleşmesi değişince adapter ister. Uyumlu sıcak adapter Wio-only gövde
düzenlemesinde korunmalıdır. Yeni preprocessing/toolchain sorguları bağımlılık
doğrulamasıdır; object derleme veya link değildir.

Shared/static VM çıktısı gömme wrapper'ı; C++ host normal compiler/linker ister.
Standart kapsamındaki library yolu ayrı proje adapter'ını atlar. Custom-native
shared/static build'ler de adapter cache ve eşleşen özel bytecode/producer cohort'u
kullanır. İçerik hash'iyle tutulan kalıcı girdiler sayesinde geçici cohort silinse
de değişmeyen wrapper yeniden derlenmez. Native header/kaynak değişikliği adapter'ı
geçersiz kılmaya devam eder. macOS toolchain bağımlılıkları tam
sınıflandırılana kadar güvenli native-cache bypass kullanır.

## Yürütme politikası

Normal uygulama yürütmesi küçük sabit toplam instruction bütçesiyle sınırlanmaz.
Açık sınırlı runner/host limitini ve aşılınca WVM1008 hatasını korur. Fonksiyon
numarası bütçenin bittiği yeri gösterir; fonksiyonun bozuk olduğunu kanıtlamaz.
İptal, çağrı derinliği ve diğer güvenlik limitleri instruction politikasından ayrıdır.

Davranışsal attribute hook'ları ve Proceed, çağrının VM instruction ve derinlik
bütçesini paylaşır. Hata cleanup'ı sınırlı ek yürütme payı alır; iç içe senkron
attribute host girişleri için ayrıca 64 giriş / 256 KiB aktif stack uzaklığı
güvenlik sınırı vardır.

## Performans ve eşitlik

Vaat edilmiş native/VM hız oranı yoktur. Native optimize makine yürütmesini;
VM hızlı geliştirme döngüsü ve denetimli runtime yürütmesini hedefler. Ağır
optimizasyon ve tam uygunluk `*` olarak sürer. Düşük FPS; sıfır delta, farklı
sayısal genişlik veya alias olmuş component kopyasına gerekçe olamaz.
