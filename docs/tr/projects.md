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

## Manifest sözdizimi ve doğrulama

makewio sınırlı bir TOML-benzeri sözdizimi kullanır; tam TOML değildir. String,
boolean, işaretsiz onluk tamsayı alanları ve string dizileri, proje çözümlemesi
ve build başlamadan önce türleriyle doğrulanır. Bilinmeyen alan/bölüm, tekrarlı
anahtar/bölüm, yanlış tür, sayı taşması ve eksik dependency yolu
`dosya:satır:sütun` konumlu hatadır. Yanlış yazılmış boolean sessizce false olmaz.

İki tırnak türü de desteklenir. Çift tırnakta `\"`, `\\`, `\n`, `\r`, `\t`,
`\b`, `\f`, `\uXXXX` ve `\UXXXXXXXX` çözülür; tek tırnak Windows yollarını
olduğu gibi korur. Tırnak dışında `#` ve uyumluluk için `//` yorumları, değer
sonrasında da kullanılabilir. Tırnak içindeki virgül/eşittir/yorum işareti veridir.

```toml
[run]
args = [
    "bir, iki", # iki değil, tek argüman
    'C:\Users\wio',
    "\u00E7\U0001F680",
    "", # boş argümanlar korunur
]
```

Diziler çok satırlı olabilir ve son virgül kabul edilir; elemanlar tırnaklı
string olmalıdır. Eski basit tırnaksız string sözcükleri ile boolean için
`1/0`, `yes/no`, `on/off` korunur. Yeni dosyalarda tırnaklı string ve
`true`/`false` önerilir. UTF-8 BOM ve LF/CRLF/CR kabul edilir; sütunlar byte sayar.
Sınırlar 8 MiB kaynak, 65.536 anahtar ve her dizide 65.536 elemandır.
Tırnaklı anahtar, çok satırlı string, inline tablo, iç içe dizi, tablo dizisi,
tarih/saat literali ve otomatik ortam değişkeni genişletmesi desteklenmez.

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

Bazı platform cache sınıflandırmaları ve tam ürün kabulü sürmektedir.
Custom-native shared/static build'ler özel cohort'u temizlemeden önce eşleşen
girdileri hash ile doğrulayıp saklar; Wio-only değişiklik native adapter'ı yeniden
kullanabilirken yeni bytecode gerekli gömme wrapper'ını yeniden derletir.
Etkilenen GNU Windows wrapper
build'lerinde Unicode toolchain işleme düzelene kadar ASCII build/runtime/output
yolu kullanın. Derin staging temizlik hatasında kaynak/bağımlılık silmek yerine
yeni paket çıktı dizini seçin.

## Bulma ve açık ayarlar

Seçici verilmezse çalışma dizininden başlayıp `wio.makewio` veya `makewio`
içeren en yakın üst dizine doğru aranır. Açıkça seçilen dizin kesindir: üst
dizinden manifest ödünç alınmaz. Aynı dizinde birden fazla tanınan manifest
varsa `--project DOSYA` ile tam dosyayı seçin. Eski `wio.project.json` algılanır
ama dönüştürme önerisiyle reddedilir; okunmaz veya sessizce atlanmaz.
PROJECT ile `--project` birlikte verilmez.

`wio.entry` açıkça yazılmalıdır (uyumluluk varsayılanı `wio/module.wio`).
Klasördeki her dosya değil, bu entry ve import kapanımı derlenir. Yapılandırma
önceliği CLI `--config`, `build.config`, `toolchain.config`, ardından `Debug`
şeklindedir. Proje seçicileri çağıranın çalışma dizinine; `--build-dir` ve
`--cwd` dahil projeye ait yollar seçilen proje köküne göredir.

`file check DOSYA`, yalnızca sahip manifest'in entry dosyası veya tanımlı
kaynak köklerindeki dosyalar için frontend yollarını devralır. Diğer dosyalar
varsayılan olarak bağımsız kütüphanedir; `--target exe` açıkça Entry ister.
DOSYA atlanırsa önce bulunan manifest'in entry'si; proje dışında yalnızca
mevcut dizindeki geleneksel giriş yolları denenir. Derleyici deposunun
playground dosyasına sessizce geçilmez.

`cmake/WioProject.cmake` hazır bir CLI kullanır (`WIO_EXECUTABLE` ile seçilebilir).
Configure/describe ve `_check`, `_build`, `_run` hedefleri Wio'yu bootstrap
etmez ve PowerShell gerektirmez. `_run` bir kez build edip `--no-build` kullanır.
`project describe`, çözülmüş runtime/static-library ve SDK include yollarını sunar.

| Ayar | Varsayılan veya rol |
| --- | --- |
| `wio.sourceRoots` | `wio`, `src`, entry dizini; `usePaths`/`moduleDirs` uyumluluk takma adları |
| `wio.includeDirs` | C/C++ header'ları için `native/include` |
| `wio.nativeSources` | `native/src` altında C/C++ kaynak bulma |
| `wio.linkDirs` | `native/lib`; kütüphaneler yine açık seçilir |
| `wio.linkLibraries` | Linker adı, kütüphane yolu veya desteklenen ham linker bayrağı |
| `host.enabled` | Ayrı derlenen C/C++ host'u etkinleştirir |
| `host.sources`, `host.sourceRoots` | Açık kaynaklar veya host köklerinde bulma |
| `host.includeDirs`, `host.linkDirs`, `host.linkLibraries`, `host.compilerArgs` | Wio native girdisinden ayrı host derleyici sözleşmesi |
| `outputs.wioName`, `outputs.hostName` | Türetilen çıktı adlarını değiştirir |
| `run.passLibraryPath` | Yapılan modül yolunu host'a verir |
| `run.args`, `run.workingDirectory` | Project-run argümanları ve çalışma dizini |
| `test.files`, `test.sourceRoots`, `test.workingDirectory` | Tam test listesi veya bulma kökleri, çalışma dizini |
| `package.assets`, `package.files` | Asset'ler assets/ altına; diğer dosyalar proje-relative yerleşimi korur |

Atlamak ile `[]` farklıdır: açık boş array o alandaki otomatik bulmayı kapatır.
Host SDK include dizinini alır; `native/lib` içindeki her kütüphane otomatik bağlanmaz.

## VM manifest sözleşmesi

```ini
[vm]
instructionLimit = 0
bytecodeOutput = ".wio-build/interop/app.wiob"
bridgeOutput = ".wio-build/interop/app.vm-native.dll"
executableOutput = ".wio-build/interop/vm/app.exe"
nativeLibraries = []
runtimeLibraries = []
```

Örnekteki uzantılar Windows içindir. `nativeLibraries`, `WioGetNativeAbiRegistry`
açan registry producer'lardır; `runtimeLibraries` açık private bağımlılıklardır,
registry değildir. Geçişli bağımlılıklar otomatik bulunmaz. Seçilen producer ve
bağımlılıklar doğrulanan içerik-adresli cohort'ta birlikte taşınır. Kaynak, native
ve VM çıktıları, compiler ve runner yolları çakışmamalıdır.

Shared/static VM library ayrıca `vm.moduleOutput`, `vm.hostOutput`, `vm.getter`,
`vm.runtimePrefix` ve CMake ayarları `vm.cmake`, `vm.generator`,
`vm.generatorPlatform`, `vm.cxxCompiler` kullanır. Uyumlu kurulu runtime paketi
gerekir; çıplak static archive hayalî entrypoint kazanmaz. Korunan
[teknik artifact sözleşmesine](https://github.com/tynes0/wio/blob/main/docs/WIO_VM_ARTIFACTS.md) bakın.

Paketleme hedefi değiştirmeden etkin nesli doğrular. `--clean` açıktır;
kaynak/toolchain/artifact üst dizinleri güvenli paket hedefleri değildir.
Bağımsız launcher çağıranın argümanlarını aktarır; `project run` aksine manifest
`run.args` değerlerini örtük olarak başa eklemez.
