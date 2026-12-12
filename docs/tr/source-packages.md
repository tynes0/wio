# Yerel kaynak paketleri

Doğrudan ve transitif düzenlenebilir yerel paketler desteklenir. Paketin
manifest kimliği, sürümü, kaynak kökü ve giriş facade dosyası vardır. Kaynak
modülü bunun içindeki bir dosyadır; realm ise bildirimleri adlandırır. Paketi
yüklemek kendiliğinden realm oluşturmaz veya pencere, renderer, ses başlatmaz.

## Paket manifesti

```toml
name = "Geometry"

[package]
name = "Geometry"
version = "0.1.0"
sourceRoot = "wio"
entry = "Geometry.wio"
```

`[package]` altındaki `name`, görünen başlık değil ASCII identifier'dır. `std`,
`Std`, `cpp` ve `Cpp` ayrılmıştır. `version` zorunlu SemVer'dir; prerelease ve
build ekleri kullanılabilir. `sourceRoot` varsayılan olarak `wio` olur ve bu
manifestin dizinine göredir. Zorunlu `entry`, `sourceRoot` dizinine göredir.

Facade, kanonik kaynak kökünün içindeki mevcut bir `.wio` dosyası olmalıdır.
`..` veya symlink ile kök dışına çıkmak reddedilir. Yinelenen key'ler, eksik kaynak
kimliği ve path içermeyen bağımlılık bildirimleri hatadır. Eski `[package]`
assets/files dağıtım ayarları kimlik olmadan da geçerlidir; boş eski paketleme
bölümü kaynak paketi bildirmez. Kimlik ve dağıtım ayarları birlikte bulunabilir.
Bağımlılığın dağıtım ayarları kullanıcıya otomatik devralınmaz veya kopyalanmaz. Paketin kendi
projesinde facade varsayılan `wio.entry` olur; açıkça yazılan `wio.entry` de aynı
kaynak kökünde olmalıdır. Build target ayarı paket kimliğinden bağımsız kalır.

## Kullanıcı manifesti

```toml
name = "DrawingApp"

[wio]
entry = "wio/main.wio"
target = "exe"

[dependencies.Geometry]
path = "../geometry"
# İsteğe bağlı tam sürüm koşulu; kaynağı yine yerel path seçer.
version = "0.1.0"
```

Bağımlılığın adı bu yamada hedef `package.name` ile aynı olmalıdır. Path doğrudan
manifest dosyasını veya tek bir `wio.makewio` ya da `makewio` içeren dizini
seçebilir. Terminalin çalışma dizinine değil, kullanıcı manifestine göredir.
Eksik veya belirsiz bağımlılık manifesti için üst projelerde tahmin yapılmaz.
İsteğe bağlı bağımlılık `version` değeri prerelease/build ekleri dahil tam
SemVer metnidir ve seçilen paketin sürümüyle eşleşmelidir. `^0.1.0` gibi
aralıklar, wildcard veya registry üzerinden sürüm seçimi desteklenmez.

```wio-project
use Geometry;

fn Entry() -> i32
{
    return Geometry::Answer() - 42;
}
```

`use Geometry;` tanımlanan facade dosyasını yükler. İç içe
`Geometry/Geometry.wio` dizini aramaz ve bildirimleri otomatik bir realm içine
koymaz. Örnek, kütüphanenin açıkça `realm Geometry` bildirdiğini varsayar.

## Paket yazarının import'ları

Paket içinde `use Core;` veya `use Internal::Math;` yazılabilir. Önce import'u
yapan dosyanın dizini, sonra o paketin kaynak kökü aranır. Kullanıcının
`Core.wio` dosyasına, başka bağımlılığa veya global `--module-dir` köklerine
düşülmez. İç içe import'lar da aynı paket bağlamını korur. Yerel import'lar
paketin kendi adıyla da nitelendirilebilir.

`project check`, build/run/test ve emit komutları aynı bağlamı paylaşır. File
komutları, kaynak keşfedilen projeye aitse bu bilgileri devralır. Check yalnızca
analiz yapar; build/restore cache'i oluşturmaz. `project describe` çıktısında
`sourcePackages` metadata'sı bulunur. Düzenlenebilir bağımlılık kaynakları ve
manifestleri native/VM invalidation'a katılır; değiştirilme zamanı korunsa bile
paket içeriği hash ile denetlenir.

## Public alt modüller ve internal semboller

Facade public'tir. Diğer kaynak dosyaları, paket kaynak köküne göre modül
adlarıyla açıkça listelenmedikçe internal kalır:

```toml
[package]
name = "Geometry"
version = "0.1.0"
sourceRoot = "wio"
entry = "Geometry.wio"
exports = ["Input", "Math::Vector"]
```

Kullanıcı `use Geometry::Input;` ve `use Geometry::Math::Vector as vectors;`
yazabilir. Dışa açılan adlar kökün içindeki mevcut `.wio` dosyalarını göstermelidir;
örtük alt dizin açılımı veya wildcard yoktur. Paket yazarı internal dosyalarında
kısa import kullanmayı sürdürür. `exports` realm oluşturmaz; özellikle kütüphane
adları çakıştığında yazar kendi realm adlarını seçer.

Facade üzerinden internal dosya yüklemek onun bildirimlerini dışa açmaz. Public
facade private yardımcılarını çağırabilir; ama kullanıcı sırf önceden yüklendiler
diye bunları çağıramaz, internal tür/sabitleri adlandıramaz veya fonksiyonlarını
capture edemez. API'yi facade ya da dışa açılmış kaynak modülünde bildirin.
Mevcut object üyesi public/private kuralları devam eder. Binary `[Export]`
attribute'u ile manifest kaynak modülü `exports` bildirimi farklı sözleşmelerdir.

Kısa, öz paket adıyla nitelendirilmiş ve alias import'ları tek kanonik dosyayı
seçer. Alias bildirimlerin görünümüdür; tekrar tanım veya initialization yaratmaz.
Realm içermeyen aynı modülün birden fazla alias'ı da bunu korur. Paketler, aynı
adlı nitelendirilmemiş global bildirimleri kendiliğinden yalıtmaz; açık realm kullanın.
Typed ve Lowered WIR paket sahipliği, köke göre kanonik kimlik, fiziksel kaynak
ve public/internal durumunu kaynak modülü tablosunda taşır. Alias ve checkout yolu
kanonik kimliği değiştirmez. Bu frontend/IR bilgisidir; yeni runtime SDK/paket ABI'ı değildir.

## Transitif bağımlılık grafı

Her paket kendi `[dependencies.AD]` girdilerini bildirebilir. Her path, en derin
bağımlılıklarda bile onu bildiren manifestin dizinine göredir. Göreli yolları
koruyarak bütün graph taşınabilir; terminalin çalışma dizini sonucu değiştirmez.

Örneğin uygulama `Left` ve `Right` paketlerini; bu iki paket de aynı yerel
`Shared` paketini kullanabilir. Kanonik manifest bir kez parse edilir. Shared,
her dal için ayrı kopya değil tek bildirim ve initialization üretir.
`project describe`, deterministik closure içinde her paketin `direct` bilgisini
ve adlı `dependencies` edge'lerini gösterir. Typed/Lowered WIR da ortak kaynak
dosyası için tek kanonik kaynak-modülü kimliğini korur.

Bağımlılık erişimi **her sahip için doğrudandır**, graph'ın tamamına global
erişim vermez. Left bildirdiği için Shared'i import edebilir. Uygulamanın Shared'i
import etmesi veya Shared'in sembollerini ve ona ait üyeleri doğrudan kullanması
için kendi bağımlılığını bildirmesi gerekir; Left üzerinden yüklenmesi re-export
değildir. Left'te bildirilen public wrapper'lar normal kullanılabilir. Public alt
modül/internal sembol kuralları her edge'de sürer. İlgisiz transitif paket, yazarın
aynı adlı yerel kısa import'unu ele geçiremez.

Döngü, eksik/belirsiz manifest ve ad uyuşmazlıkları build çıktısı değişmeden önce
bağımlılık zinciriyle raporlanır. Her paket adı için tek kanonik kaynak ve tek
sürüm gerekir. Aynı ad/sürümlü farklı checkout'lar, arama sırasıyla seçilen bir
kazanan değil kaynak kimliği çatışmasıdır. Farklı sürümler sürüm çatışmasıdır.
Diamond düğümü önceden çözülmüş olsa da gelen her tam sürüm koşulu denetlenir.

Çözümleme iteratiftir; proje dahil 1.024 düğüm ve 65.536 edge sınırı vardır.
Check/describe restore cache'i yazmaz. Paket olmayan kullanıcı manifesti dahil
bütün closure manifest/kaynak ağaçları native/VM içerik invalidation'ına katılır;
değiştirilme zamanını koruyan düzenlemeler de buna dahildir.

## Pakete ait native girdiler

Kaynak paket native girdilerini açıkça bildirir. Yollar kullanıcının çalışma
dizinine değil, bildirimi yapan manifest dosyasına aittir:

```toml
[wio]
includeDirs = ["native/include"]
nativeSources = ["native/bridge.cpp"]
linkDirs = ["native/lib"]
linkLibraries = ["example", "native/lib/support.a"]
backendArgs = ["-DEXAMPLE_FEATURE=1"]

[native]
platforms = ["windows"]
architectures = ["x64"]
toolchains = ["gcc"]
targets = ["x86_64-w64-mingw32"]
configurations = ["Debug", "Release"]
backends = ["native", "vm"]
```

Bu diziler koşuldur; platform seçmez veya cross-compile başlatmaz. Eksik/boş
koşul dizisi kısıtlama getirmez. Değerler tam eşleşir, büyük/küçük harfe duyarlıdır.
Platform adları `windows`, `linux`, `macos`; mimariler arasında `x86`, `x64`,
`arm32`, `arm64`; toolchain aileleri `gcc`, `clang` bulunur. `targets`, gerçekten
seçilen C++ derleyicisinin `-dumpmachine` üçlüsüyle eşleşir.
`wio --native-toolchain-info` salt okunur sorgusu seçilen derleyiciyi, target'ı,
platformu, mimariyi ve aileyi sürümlü JSON olarak verir. Wio analizi veya çıktı
oluşturma yapmaz. Bilinmeyen hedef, belirli bir koşulu sağlamış sayılmaz.

Bütün paketler **tek native üreticiyi** paylaşır; her kaynak paket ayrı DLL
değildir. Diamond içindeki native kaynak bir kez eklenir. Statik kütüphaneler
isim sırasına göre değil bağımlılık edge'lerine göre, kullananlarından sonra
linklenir. Sembolik adlar birleşen link dizinlerinde aranır; açık kütüphane
dosyaları manifest-relative kanonik yollardır. Kaynak/include/library yolları
çıktı oluşturmadan kontrol edilir. Tüketicinin entry/target/configuration/host/run
ayarları kendisinde kalır; bağımlılıktan devralınmaz. Paket kaynak kökleri global
import yollarına dönüştürülmez.

Paket `backendArgs` değerleri ortak üreticinin kendi içinde tam koşullarıdır:
`-D`, `-U`, `-O`, `-g`, `-W` (linker parçaları hariç), yol içermeyen `-f`
anahtarları, `-std=` ve `-pthread`. Dosya/dizin/kütüphane için ilgili alanları
kullanın. Göreli `-I...`, response dosyaları, shell parçaları ve çıktı/target
override'ları reddedilir. Çatışan macro tanım/undefine işlemleri sıra ile son
değeri seçmez; hata verir. Çatışan C++ standardı, optimizasyon seviyesi ve
pozitif/negatif feature koşulları da hatadır. Desteklenen `-f` kümesi PIC/pic,
PIE/pie, exceptions/no-exceptions, rtti/no-rtti,
omit-frame-pointer/no-omit-frame-pointer, fast-math/no-fast-math, wrapv,
strict-aliasing/no-strict-aliasing, function-sections ve data-sections içerir;
keyfî profile/plugin/yol alan `-f` seçenekleri kabul edilmez.
Dosyaya özel seçenekler veya karışık ABI üreticileri
eklenmez. Paketli tüketicide `-m32`, `--target`, `-arch`, sysroot gibi hedef
değiştiren argümanlar desteklenmez. Native statik kütüphane projesinin bağımlı
link girdileri, etkin C++ host'a da generated arşiv/runtime'dan sonra aktarılır.

`vm.nativeLibraries` ve `vm.runtimeLibraries` de sahibine göre çözülür. Mevcut
kayıtlı üretici/runtime-library anlamlarını korurlar; yalnız VM backend seçilince
birleşirler ve o sırada var olmalıdırlar. Rastgele bir C++ DLL'ini kendiliğinden
Wio VM import sağlayıcısına dönüştürmezler.

`project describe`, seçilen backend'i ve etkin `nativeInputs` alanlarını gösterir.
Check/describe çıktı değiştirmez. Native hedef koşulları salt okunur derleyici
kimliği sorgusu yapabilir; C++ derlemesi veya link çalıştırmaz. Build/emit kendi
durma sınırlarını korur. Çıktılar paket native girdilerinin üzerine veya onların
include/library dizinlerine yazılamaz.

Native invalidation, paket header'larını (`.h` olmayan include'lar dahil),
kaynaklarını, link dizini içeriğini ve açık kütüphane dosyalarını kapsar; mtime
korunsa da içerik denetlenir. VM adapter cache'i gerçek binding yüzeyi, toolchain,
flag ve native bağımlılıkları doğrulamaya devam eder. Yalnız Wio gövdesi değişirse
aynı native C++/binary yeniden kullanılabilir; native değişiklik cache miss üretir.
macOS'un belgelenmiş güvenli bypass'ı sürer; cache parity sağlandı denmez.
Başarısız native build önceki çalışan executable/cohort'u değiştirmez. Import,
pencere/graphics/audio runtime'ını kendiliğinden başlatmaz.

## Destek sınırı

[Tam kullanıcı manifesti](../reference/projects/source-packages/app/wio.makewio)
ve yanındaki Geometry paketi referans kaynaklarına dahildir. Wio kaynak kökünde
`wio project run --project docs/reference/projects/source-packages/app --backend vm`
komutu `package-reference:42` yazdırır.

Opsiyonel WioWindow/WioGraphics depoları gerçek kaynak paket tüketicileridir.
Native hedef sınırları kendi sözleşmeleridir: Window'un sağlanan GLFW arşivi
Windows x64 MinGW içindir; Linux/macOS veya MSVC binary'si değildir. Üçüncü parti
kurulum açıktır; paket çözümlemesi kendiliğinden indirme yapmaz.

Git/registry restore, lock/dağıtım politikaları ve tam binary/SDK paket
sözleşmeleri sonraki entegrasyon ailesinde `*` olarak sürer. Otomatik indirme
yapılmaz. Paket olmayan sıradan projeler mevcut `usePaths` davranışını korur.

Çevre sözleşmeler için [import ve realm](modules.md), [projeler](projects.md)
ve [native entegrasyonu](native.md) bölümlerine bakın.
