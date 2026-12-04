# C++ kütüphanesi ve Wio SDK host'u geliştirmek

Bu tam proje Wio'dan C++ çağırır, sonra export edilen Wio fonksiyonunu C++
host'tan çağırır. Native POD component, okuma/yazma extension'ları, shared modül
ve canonical SDK değerleri kullanır. Üçüncü taraf kütüphane gerektirmez.

Kopyalanabilir proje [Interop Lab](../reference/projects/interop-lab/wio.makewio)
altındadır. Yalnızca module.wio'yu değil bütün klasörü kopyalayın. İçeriği:

```text
interop-lab/
  wio.makewio
  native/include/lab.h
  native/src/lab.cpp
  wio/module.wio
  host/main.cpp
```

## Yabancı yerleşimi tanımlamak

```cpp
#pragma once
#include <cstdint>

namespace lab
{
    struct Reading
    {
        std::int32_t value;
    };

    void Add(Reading& reading, std::int32_t amount);
    std::int32_t Read(const Reading& reading);
}
```

lab.cpp sırasıyla value'ya ekleme yapar ve onu döndürür. Wio bildirimi bu somut
native yerleşimle eşleşmelidir. Benzer alanlı sıradan component kendiliğinden
lab::Reading değildir. [Native sınırı](native.md) incelemeden bunu nontrivial
C++ sınıfıyla değiştirmeyin.

## Component ve serbest fonksiyonları bağlamak

Aşağıdaki kod projenin modülüdür; bağımsız executable değildir. Native header ve
kaynak ayarları wio.makewio'dan gelir; bilerek Entry içermez.

```wio
using cpp::header("lab.h");

[Native, CppName(lab::Reading)]
component Reading {
    public value: i32;
}

extension ReadingOperations for Reading {
    [Native, CppName(lab::Add)]
    public ref fn Add(amount: i32);

    [Native, CppName(lab::Read)]
    public view fn Read() -> i32;
}

[Export]
fn Compute(input: i32) -> i32 {
    mut reading = Reading(input);
    reading.Add(2);
    return reading.Read();
}

[Export]
fn Greeting() -> string {
    return "C++ -> Wio -> SDK -> C++";
}
```

Ref receiver Reading& ile eşleşir ve aynı reading'i değiştirir. View receiver
const Reading& ile eşleşir. Object kimliği veya vtable eklenmez. Export, Wio
fonksiyonunu modül sözleşmesinden sunar; C++ fonksiyonunu tek başına Wio SDK
export'una dönüştürmez.

## İki derleyici sınırını yapılandırmak

Manifest `wio.target = "shared"`, `wio.includeDirs = ["native/include"]` ve
`wio.nativeSources = ["native/src/lab.cpp"]` ayarlar. Host'u
`host.sources = ["host/main.cpp"]` ile açar. `run.passLibraryPath = true`,
derlenen modül yolunu host'un ilk argümanına verir. Proje komutu SDK include
dizinini sağlar; host C++20 kullanır.

Include dizini bildirimleri bulur; nativeSources tanımları derler;
linkLibraries önceden derlenmiş kütüphaneleri seçer. Yalnızca include dizini
ayarlamak çözülemeyen linker sembollerini sağlamaz. Host derleyici ayarlarıyla
Wio native ayarları ayrıdır. Kurulu Wio araç zinciriyle uyumlu derleyici kullanın;
Windows MSVC .lib ile MinGW .a dosyaları ad değiştirerek birbirinin yerine geçmez.

## Host'tan çağırmak

```cpp
auto module = wio::sdk::NativeModule::open(modulePath);
module.start();
std::array arguments{wio::sdk::NativeValue::integer(40)};
auto answer = module.invoke("Compute", arguments);
auto greeting = module.invoke("Greeting");
```

Tam host wio_native_sdk.h, array ve iostream içerir; std::exception yakalar.
Tamsayı sonucunu doğrular ve hatada sıfır dışında çıkar. NativeValue dönen wire'a
sahiptir; verisini incelerken canlı tutun. Managed Wio string'i std::string'e
memcpy etmeyin veya tahmini mangled C++ sembolünü çağırmayın. Borrow ve kod pin'i
için [SDK sahipliğini](sdk-values.md) okuyun.

## Denetlemek, derlemek ve çalıştırmak

Kopyalanan dizinden:

```sh
wio project describe
wio project check
wio project run --backend native
```

Beklenen uygulama çıktısı `C++ -> Wio -> SDK -> C++`, ardından `42`; çıkış 0'dır.
Derleme ilerleme mesajları uygulamanın çıktı sözleşmesi değildir. Check, Wio
bildirimlerini/bağlamını doğrular; C++ header gövdesini derlemez veya host'u
linklemez. Run bu adımları yapar. Manifest terminal ve editörde aynı doğruluk
kaynağıdır.

## VM ve dağıtım sınırları

VM, Wio'yu bytecode olarak çalıştırır; bu yabancı çağrılar için yine derlenmiş
producer gerekir. Yalnızca Wio değişimi uyumlu native adapter'ları kullanmalıdır;
lab.h/lab.cpp, native yerleşim veya flag değişimi cache'i geçersizleştirir.
Shared/static VM host için kurulu uyumlu WioVmRuntime CMake desteği de gerekir.
Native başarı tek başına VM host doğrulaması değildir.

Paketlenen modülle tam eşleşen producer/runtime bağımlılıklarını tutun; CWD
varsayımı yerine verilen yoldan yükleyin. Sıradan native kaynak wrapper'larında
acquire/release ve callback kayıt/kaldırma çiftlerini açık kurun. Windows DLL
loader-time global'larında yabancı C++ koduyla thread başlatıp beklemeyin.
Full shared producer'daki Wio global'leri güncel SDK'nın post-load lease'ini
kullanır. Başlatma/kapatma, session/static/task ve reload için
[SDK host](sdk-hosting.md) sözleşmelerine bakın.
