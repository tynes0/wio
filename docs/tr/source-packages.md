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

## Destek sınırı

[Tam kullanıcı manifesti](../reference/projects/source-packages/app/wio.makewio)
ve yanındaki Geometry paketi referans kaynaklarına dahildir. Wio kaynak kökünde
`wio project run --project docs/reference/projects/source-packages/app --backend vm`
komutu `package-reference:42` yazdırır.

Pakete ait native girdi/cache bileşimi 0.20.34 için
`*` durumundadır; boş olmayan native girdi bildirimleri sessizce devralınmaz.

Git/registry restore, lock/dağıtım politikaları ve tam binary/SDK paket
sözleşmeleri sonraki entegrasyon ailesinde `*` olarak sürer. Otomatik indirme
yapılmaz. Paket olmayan sıradan projeler mevcut `usePaths` davranışını korur.

Çevre sözleşmeler için [import ve realm](modules.md), [projeler](projects.md)
ve [native entegrasyonu](native.md) bölümlerine bakın.
