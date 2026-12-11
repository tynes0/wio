# Yerel kaynak paketleri

Doğrudan ve düzenlenebilir yerel paketler **0.20.31** ile desteklenir. Paketin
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
```

Bağımlılığın adı bu yamada hedef `package.name` ile aynı olmalıdır. Path doğrudan
manifest dosyasını veya tek bir `wio.makewio` ya da `makewio` içeren dizini
seçebilir. Terminalin çalışma dizinine değil, kullanıcı manifestine göredir.
Eksik veya belirsiz bağımlılık manifesti için üst projelerde tahmin yapılmaz.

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

## Destek sınırı

[Tam kullanıcı manifesti](../reference/projects/source-packages/app/wio.makewio)
ve yanındaki Geometry paketi referans kaynaklarına dahildir. Wio kaynak kökünde
`wio project run --project docs/reference/projects/source-packages/app --backend vm`
komutu `package-reference:42` yazdırır.

Bu yama dışarıdan yalnızca **facade** import'unu destekler. Dışa açılan alt
modüller ve tam public/internal sembol yalıtımı 0.20.32 için `*` durumundadır.
Facade yüklemek, önceden yüklenen tüm semboller için henüz tam gizlilik sınırı
sağlandığı anlamına gelmez. Transitif bağımlılıklar, döngü/çatışma ve diamond
grafı 0.20.33 için `*` durumundadır; bağımlılık bildiren bağımlılık paketleri
şimdilik açıkça reddedilir. Pakete ait native girdi/cache bileşimi 0.20.34 için
`*` durumundadır; boş olmayan native girdi bildirimleri sessizce devralınmaz.

Git/registry restore, lock/dağıtım politikaları ve tam binary/SDK paket
sözleşmeleri sonraki entegrasyon ailesinde `*` olarak sürer. Otomatik indirme
yapılmaz. Paket olmayan sıradan projeler mevcut `usePaths` davranışını korur.

Çevre sözleşmeler için [import ve realm](modules.md), [projeler](projects.md)
ve [native entegrasyonu](native.md) bölümlerine bakın.
