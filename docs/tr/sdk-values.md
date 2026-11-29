# SDK değerleri, sahiplik ve session

Bu bölüm `sdk/include/wio_native_sdk.h` içindeki mevcut canonical C++ wrapper'ını
anlatır. Eski `wio::sdk::Module` yüzeyi ayrıdır; iki wrapper'ın örneklerini
karıştırmayın. C++ kütüphanesi ile Wio-export modülünün descriptor'ları da
farklıdır. Önce [SDK ile gömme](sdk.md) bölümünü okuyun.

## NativeValue, düz wire kopyası değil sahip nesnedir

`NativeValue` yalnızca taşınabilir. Destructor/reset, wire'ın sahip kaynaklarını
ve kod pin'ini bırakır. `clone()` desteklenen sahip durumu açıkça retain eder;
ham `WioNativeAbiValue` bitlerini kopyalamak eşdeğer bir sahip kopya değildir.

| Factory/accessor | Sınır gösterimi |
| --- | --- |
| integer / asInteger | İşaretli i64 ABI etiketi; keyfî C++ int yerleşimi değil |
| unsignedInteger | İşaretsiz u64 ABI etiketi |
| boolean / asBoolean | Boolean etiketi |
| string / asString | Açık uzunluklu bayt dilimi; gömülü NUL veridir |
| text / asText | UTF-32 wire saklamasında Unicode skaler dizisi |
| borrow(mutableAccess) | Mevcut canlı NativeValue hücresine borrow |
| raw | Wire incelemesi; tek başına sahiplik aktarmaz |

Accessor'lar etiketlerini doğrular. asInteger; unsigned, float veya object wire'dan
genel dönüşüm değildir. text, surrogate kod noktalarını ve U+10FFFF üzerini
reddederek skalerleri doğrular. Wire'ın bayt sayısı grapheme sayısı değildir;
buradaki UTF-32 gösterimi Wio text'in genel semantiğini yeniden tanımlamaz.

```cpp
#include <wio_native_sdk.h>
#include <utility>

void valueExample()
{
    auto original = wio::sdk::NativeValue::string(std::string("A\0B", 3));
    auto retained = original.clone();
    auto moved = std::move(original);
    moved.reset();
    if (retained.asString().size() != 3)
        throw std::runtime_error("byte slice lost its length");
}
```

Retained değer moved reset edildikten sonra geçerlidir. Bu örnek yalnızca
host'un sahip olduğu bayt saklamasını sınar; modülden dönen bütün karmaşık
değerleri doğrulamaz.

## Ödünç argümanlar ve geri yazma

borrow() yalnızca lvalue'da çağrılır: kaynak hücre çağrı boyunca aynı adreste
canlı kalmalıdır. Onu taşımayın, onu tutan koleksiyonu yeniden boyutlandırmayın,
sahibini unload etmeyin veya geçici değere borrow'u kaçan async argüman yapmayın.
Mutable borrow desteklenen native geri yazmaya izin verir; salt okunur borrow
vermez. Alias argümanların alias ilişkisi korunmalıdır. Başarısız native çağrı,
önceki bütün değişimleri geri alan veritabanı transaction'ı değildir.

Dönen sahip değerleri tüketicileri bitene kadar canlı tutun. Düşük düzey output
hücrelerini yeniden kullanmadan önce bırakın. NativeValue'ın RAII wrapper'ı
release'i kolaylaştırır; keyfî yabancı pointer'ı geçerli yapmaz veya eksik
callback yaşam süresi sözleşmesini çıkaramaz.

## Açma, başlatma ve kapatma

`NativeModule::open(path)`, shared modülün canonical descriptor'ını ve mevcut
sidecar'larını doğrular. Varsa desteklenen session API'sini tercih eder. Static
host, anlaşılmış contract/session API'sini açık bir sahip ile attach eder;
`.lib` dosyasını DLL gibi adıyla yüklemez.

Session modülünde sıra open, start, invoke/update, stop, wrapper'ları bırakma ve
ertelenmiş session'ları sahip thread'de toplamadır. Tekrarlı start idempotent'tir.
Aynı modül wrapper'ının kopyaları durumu paylaşır; iki bağımsız open ayrı session
oluşturabilir. Paylaşılan session'ı durdurmak alias'larını sonraki çağrılarda
kullanılamaz yapar. `close()` o wrapper'ın durum referansını bırakır; bütün
alias'ları zorla durdurmakla aynı işlem değildir.

Mevcut stop/update/save/restore işlemleri session destekleyen modül ister.
Bunları keyfî eski descriptor için vaat etmeyin. Start/stop sahip thread'i
denetler; ertelenmiş toplama sahip thread'de çalışmalıdır. Dönen sahip değerler,
session kapandıktan sonra üretici kodu canlı tutabilir. Bu güvenlik pin'idir;
durdurulmuş session method'larını çağırma izni değildir.

## Task ve reflection

taskReady, cancelTask, readTask, pumpMain ve desteklenen completion callback'lerini
yalnızca modül ilgili task API'lerini sağlıyorsa kullanın. Pending, geçici sonuç
değeri içermez. readTask yabancı modülün task'ını bu modülün task'ına dönüştürmez.
Host güdümlü main continuation'ları, onları çalıştıracak thread'i bloklamadan
düzenli pompalamak gerekir.

types()/attributes(), mevcut reflection sidecar'larını sunar. type, construct,
getField, setField ve callMethod; C++ object'indeki tahmini offset'lerle değil
denetlenen descriptor/thunk'larla çalışır. Kolaylık constructor/method seçimi,
aynı isim/arity'ye birden çok descriptor uyarsa belirsiz olabilir; çalışma
zamanında C++ overload çözümü beklemek yerine descriptor'ı açık seçin. Reflection
sidecar'ının yokluğu, türün kaynakta hiç üyesi olmadığının iddiası değildir.

## Durum aktarımı ve reload *

saveState/restoreState açık modül hook'ları ve uyumlu şema kullanır. Eski instance'ı
durdurmadan kaydedin; snapshot sahiplerini geçerli tutun; yeniyi restore edip
yayımlamadan önce doğrulayın. Unload edilmiş koda ham descriptor, thunk veya
callback bırakmayın. Başarısız değişim yarım yayımlanmış artifact çifti yerine
geçerli eski nesli kullanılabilir bırakmalıdır.

Tam v1 SDK özellik eşitliği ve her tür için eksiksiz host eğitimi sürüyor.
Belgelenen mevcut işlemler bütün native, VM, generic, callback ve hot-reload
kombinasyonlarının doğrulandığı sözünü vermez. Bu rehberler tamamlanana kadar
[native ABI](../WIO_NATIVE_ABI.md) ve paketlenen header'lar ayrıntılı sınır
referansıdır.
