# Projeler ve dağıtım

Önerilen manifest `wio.makewio` dosyasıdır. Entry/import yolları, hedef, native
include/library girdileri, build çıktıları ve isteğe bağlı C++ host için tek
doğru kaynak sağlar. Seçenek aksini belirtmedikçe yollar projeye göredir.
Her kaynak dosyasına kurulu SDK'nın sabit yolunu yazmayın.

## Manifest yapısı

```toml
schemaVersion = 1
name = "Hello"
template = "wio-app"

[wio]
entry = "wio/main.wio"
target = "exe"
sourceRoots = ["wio"]
includeDirs = []
linkDirs = []
linkLibraries = []
nativeSources = []
backendArgs = []

[build]
buildDir = ".wio-build"
config = "Release"

[outputs]
directory = ".wio-build/interop"
baseName = "hello"

[run]
args = []
workingDirectory = "."
```

Daha kapsamlı host/library/test ayarı için `project new` şablonlarını;
çözülmüş değerleri görmek için `project describe` kullanın. Import kökü ile
C++ include dizini farklı çözümleyicilere gider. Native kaynak/link ayarları,
editörün tekrarlayamadığı geçici terminal komutunda değil manifest'te bulunmalıdır.

## Check, build ve run

Check entry'nin import kapanışını izler; Wio sözdizimini/türlerini ve bildirilen
header keşfini doğrular. İlgisiz her dosyayı veya C++ header gövdelerini analiz
etmez. Build sonraki WIR/backend/native/host aşamalarını çalıştırır. Run uygulamayı
veya etkin host'u başlatır. Çıplak shared/static kütüphane executable Entry olmadan
derlenir; host olmadan kendiliğinden çalışamaz.

## Hybrid projeler

Hybrid modül Wio hedefini ve ayarlı C/C++ host'u derler. Host compiler/runtime'ını
SDK/native çıktılarıyla uyumlu tutun. VM library yine gömme wrapper/runtime ister.
Adapter reuse, değişen bytecode wrapper veya static host'un hiçbir zaman yeniden
derlenmeyeceği/bağlanmayacağı anlamına gelmez.

## Dağıtım ve taşınabilir yerleşim

Runtime, tam native producer ve gerekli bağımlılıkları desteklenen yardımcılarla
son image yanında paketleyin. Yükleme kaynak deposuna veya başlatma CWD'sine
bağlı olmamalıdır. Başarısız build önceki geçerli çıktıyı korumalıdır; yarım
yazılmış producer/bytecode çifti yeniden kullanılamaz. Private native cohort
eşleşen çıktıları birlikte tutar.

## Kalan kapanış *

Custom-native shared/static adapter cache/cohort, bazı platform cache
sınıflandırmaları ve tam ürün kabulü sürmektedir. Etkilenen GNU Windows wrapper
build'lerinde Unicode toolchain işleme düzelene kadar ASCII build/runtime/output
yolu kullanın. Derin staging temizlik hatasında kaynak/bağımlılık silmek yerine
yeni paket çıktı dizini seçin.
