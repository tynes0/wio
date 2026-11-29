# SDK ile uygulamaya gömmek

SDK; C/C++ host'un Wio modülünü yüklemesini/bağlamasını, export davranışı
çağırmasını, session/task yönetmesini ve anlaşılmış metadata'yı incelemesini
sağlar. C++ kütüphanesini Wio'ya almak ters yöndür; [native bağlama](native.md)
bölümüne bakın.

## Modül sözleşmesi

Bildirilmiş export'larla shared veya static Wio hedefi derleyin. Modülün ABI,
capability ve canonical değer gösterimini kullanılan host API'siyle eşleyin.
Ürün sürümü, ABI descriptor ve isteğe bağlı sidecar yetenekleri ayrıdır.
Compiler güncellendi diye kurulu eski SDK header'ının her özelliği tanıdığını varsaymayın.

Canonical host sarmalı `wio_native_sdk.h` içindedir:

```cpp
#include <wio_native_sdk.h>
#include <array>

auto module = wio::sdk::NativeModule::open("game.dll");
module.start();
std::array args{wio::sdk::NativeValue::integer(20),
                wio::sdk::NativeValue::integer(22)};
auto answer = module.invoke("Add", args).asInteger();
```

Örnek Add export eden uyumlu modül varsayar. Dönen sahip wire değerlerini ve
kod sahibini SDK sözleşmesine göre canlı tutun. Eski `Module` yüzeyi ile
`NativeModule` birbirinin yerine kullanılan API'ler değildir.

## Session, task ve reload

Session modül durumu ve yaşam döngüsünü ayırır. Stop/collection için owner-thread
bağlılığı geçerlidir. Task poll, pending ile tamamlanmış değeri ayırır; timeout
iptal etmek zorunda değildir. Native callback ve dönen wire, session kapandıktan
sonra da kodu tutabilir. Reload canlı referansı geçersizleştiremez veya unload
edilen generation'ın descriptor'ını kullanamaz. Save/restore açık veri sözleşmesidir;
keyfi process belleğinin ham kopyası değildir.

## Değerler ve desteklenen biçimler *

V1 genel değer, generic, referans, callable, async, application ve reflection
sözleşmelerini kitte hizalamayı veya kapsam dışını açık derleme hatasıyla
reddetmeyi gerektirir. Tam kit eşitliği sürmektedir. Backend ABI desteği her
ergonomik kit adapter'ının bulunduğu anlamına gelmez. Karmaşık export öncesi
dağıtılan header ve capability anlaşmasını denetleyin.

## Host dağıtımı

VM kütüphanesi bytecode wrapper yanında uyumlu VM runtime/native producer ister.
Bağımlılığı tesadüfi çalışma dizinine göre değil dağıtılmış image'a göre çözün.
Sağlanan CMake entegrasyonu ve tam native generation kullanın. Windows `.lib`
ile GNU `.a` çıktıları/toolchain'leri körlemesine birbirinin yerine geçmez.

## Eski türlü wrapper ve geçiş

Mevcut host'lar wio_sdk.h içinden `wio::sdk::Module` kullanabilir. Yalnızca
taşınabilir; open başlatmadan yükler, load açıp başlatır; start/update/unload/
close eski lifecycle'ı yönetir. inspect/has_capability gerçek API'yi açıklar.
load_export<Signature>, load_command ve load_event_hook türlü fonksiyon seçer;
load_object/load_component export tür wrapper'ı döndürür. Bunların create,
field/get/set ve method işlemleri imza, erişim ve eski nesilleri denetler.

WioArray/WioStaticArray/WioDict/WioTree/WioFunction, WioEnum/WioFlagset ve
WioDynamicValue eski türlü/dynamic adapter'lardır; NativeValue wire etiketlerinin
takma adları değildir. C++ alias'ı istenen Wio türünü anlatamıyorsa açık ABI
tamsayı marker'ı kullanın. C++ wrapper yerleşimini canonical sınırdan memcpy
etmeyin. Export component değer wrapper'ıdır; object kimliğini korur. Alanın
listelenmesi yazılabilir olduğu anlamına gelmez.

HotReloadModule eski nesil-duyarlı binding'leri yönetir; nesil değişince eski
object, method ve field accessor kullanılamaz. Eski save_state/restore_state
türlü sözleşmesi NativeModule'ün sahip snapshot wire'ı değildir. Her defasında
tam bir host sınırını geçirin: modül descriptor'ı, değerler, fonksiyonlar, task,
reflection ve reload sahipliği anlaşmalıdır. Yeni canonical örnekler için
[SDK değerleri](sdk-values.md) ve [shared/static host](sdk-hosting.md) kullanın.
