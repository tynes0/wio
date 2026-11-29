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
