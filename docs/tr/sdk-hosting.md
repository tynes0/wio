# Modül, session ve task host etmek

[Native proje eğitimi](native-project.md), tam shared modül host'u için en kısa
yoldur. Yaşam döngüsü, bağımsız instance'lar, static link, task veya reload host'a
aitse bu bölümü kullanın. Bunlar doğru isimli DLL bulmanın kendiliğinden sağladığı
şeyler değil açık sözleşmelerdir.

## Doğru API'yi seçmek

| Girdi | Host yüzeyi | Önemli ayrım |
| --- | --- | --- |
| Wio canonical modül | NativeModule / NativeValue | Denetlenen export, canonical wire ve anlaşılmış sidecar |
| Eski Wio modül API'si | Module ve eski descriptor'lar | Eski türlü wrapper'lar; NativeModule ile aynı method'lar değil |
| C/C++ kütüphanesi | Native binding / kayıtlı producer | Kendiliğinden SDK modülü değildir |
| VM .wiob | VM machine veya üretilen runtime wrapper | Bytecode işletim sistemi dynamic library'si değildir |
| Static Wio wrapper/archive | Linklenen getter ve attach/attachSession | Archive dosyası LoadLibrary/dlopen ile açılmaz |

Ürün sürümü, native ABI sürümü, bytecode biçimi ve kullanıcının ModuleApiVersion
değeri bağımsızdır. Örneğin ModuleApiVersion 1 değeri uygulama sözleşmesini
anlatır; SDK ABI'sinin 1 olduğunu söylemez. Ürün sürümünün her sidecar'ı sağladığını
varsaymak yerine yeteneği ve descriptor biçimini doğrulayın.

## Native shared library global başlatması

Wio global'leri içeren full native C++ shared producer, isteğe bağlı
`WioGetModuleGlobalsApi` sidecar'ını export eder. İşletim sistemi yüklemesi ve
descriptor sorgusu bu Wio başlatıcılarını çalıştırmaz. Güncel `Module::open`,
`NativeModule::open` ve VM native-library yükleyicisi sidecar'ı LoadLibrary/dlopen
döndükten **sonra** acquire eder. Bu işlem uygulamanın OnLoad/start hook'undan ayrıdır.

Bir native image, Wio global'lerini host handle'ları arasında paylaşır; yalıtılmış
VM session değildir. İlk başarılı acquire global'leri tanım sırasıyla başlatır.
Callback thread'leri tamamlanmış önceki global'leri okuyabilir. Henüz başlamamış
global'i okumak açıkça hata verir; global özyinelemeli başlatılmaz. Eşzamanlı
acquire çağrıları başlatmanın tamamlanmasını bekler. Aynı thread'de özyinelemeli
acquire reddedilir. Thread'ler arasında döngüsel modül-açma bağımlılığı kurmayın.

Son sahip lease, tamamlanan global'leri OS unload öncesinde ters sırayla yok eder.
Başlatma başarısızsa tamamlanan hücreler geri alınır, asıl başlatma hatası korunur
ve kısmen hazır modül kullanıma açılmaz. Başka bir raw OS handle image'ı tutuyorsa
sonlandırılmış image yeniden acquire edilemez. SDK sonuçları/kod pin'leri son
release'i erteleyebilir. Kapatmayı aktif çağrılar veya borrow'larla yarıştırmayın.

Raw/özel yükleyiciler isteğe bağlı sidecar'ı bulmalı, version/size ile fonksiyon
işaretçilerini doğrulamalı, başarılı acquire/release çağrılarını eşlemeli ve
FreeLibrary/dlclose öncesi release etmelidir. `wio_module_globals.h`, bu eşleme
için `ModuleGlobalLease` sağlar. Yalnızca metadata okuyan araç acquire etmemelidir.
Sidecar'sız eski modüller mevcut davranışlarını korur; yeni ertelenmiş-global
producer'ları doğru başlatmak için eski host'un yükleyicisi güncellenmelidir.

Bu sözleşme full native **shared** producer içindir. Native executable ve static
C++ archive başlangıcı değişmez. Yabancı DLL'in loader lock'u altında çalışan
keyfi C/C++ dependency constructor'larını güvenli hale getirmez. VM session
global'leri ve pruned bridge kaydı ayrı mekanizmalardır.

## Tam shared ve static session host'unu çalıştırmak

[SDK session projesi](../reference/projects/sdk-session/CMakeLists.txt) bir Wio
kütüphanesi, C++ host ve shared/static VM wrapper CMake hedefleri içerir.
Modülde load/update/unload/save/restore hook'ları ile Read/Bump export'ları vardır.
Load sayacı 10 yapar; Bump artırır; Update her host çağrısında bir artırır.
Application döngüsü başlatmaz.

Kurulu uyumlu runtime paketi ve C++20 derleyiciyle:

```sh
wio file bytecode wio/module.wio --target shared --bytecode-output session.wiob
cmake -S . -B build -DCMAKE_PREFIX_PATH=/absolute/Wio -DWIO_BYTECODE=/absolute/session.wiob
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Kurulu Wio kökünü ve üretilen bytecode'un gerçek mutlak yolunu verin. Runtime
paketiyle aynı derleyici ailesi/mimariyi seçin. CMake projesi
find_package(WioVmRuntime CONFIG REQUIRED), shared ve STATIC için
wio_add_vm_module kullanır; Wio::wio_sdk ile üretilen static hedefe linklenir.
Multi-config generator, yukarıdaki configuration argümanını gerektirir.

Host iki bağımsız shared instance açar, durum yalıtımını denetler; birini kaydedip
diğerine restore eder. Aynı testi linklenen static getter üzerinden iki
attachSession çağrısıyla tekrarlar. Beklenen çıktı
`Shared/static session state and restore: OK`, çıkış 0'dır. Uyumlu paket gerekir;
yalnızca SDK header'ları VM runtime kütüphanelerinin yerine geçmez.

## Yaşam döngüsünü açıkça yürütmek

```cpp
auto first = wio::sdk::NativeModule::open(modulePath);
auto second = wio::sdk::NativeModule::open(modulePath);
first.start();
second.start();
first.update(0.5);
auto snapshot = first.saveState();
second.restoreState(snapshot);
first.stop();
second.stop();
```

First'ün kopyası üçüncü bağımsız session değil alias'tır. Session durduktan sonra
alias'ından çağrı yapmayın. Sahip thread'de start/stop ve ertelenmiş toplama
kuralları geçerlidir. Açık stop session'ı kapatır; bir wrapper'ı bırakmak bütün
alias ve kod pin'lerini zorla yok etmez. NativeValue session bittikten sonra
kodu tutabilir; durdurulmuş session'ı diriltemez.

## Main pump'ı bloklamadan async iş host etmek

Task API'leri sağlayan modülde invoke, async export için sahip task wire döndürür.
Tipik GUI update'i sınırlı poll yapar ve pending ise olay döngüsüne döner:

```cpp
auto task = module.invoke("ReadScoreAsync");
// On subsequent host ticks, while task/module remain alive:
module.pumpMain();
if (module.taskReady(task))
{
    auto result = module.readTask(task);
    // Inspect the result's declared ABI tag here.
}
```

Bu parça gerçek uyumlu async export gerektirir; yalnızca sayaç içeren fixture'ın
parçası değildir. Başarısız/iptal tamamlanmayı da ele alın. cancelTask işbirlikli
istektir; thread sonlandırma değildir. Main'i pompalayan bekleme yardımcısı,
ilerleme olmadan OS thread'ini bloklamaktan farklıdır. Task wire'larını ilgisiz
session'lar arasında geçirmeyin; callback kodunu tamamlanma/release öncesi unload etmeyin.

## Reflection'ı descriptor ile okumak

Reflection sidecar varsa NativeModule types(), attributes(), attributesFor(target),
type(name), construct, getField, setField ve callMethod sunar. Cache için kararlı
descriptor kimliklerini kullanın; saklanan descriptor'ı kendi yüklenmiş nesline
bağlayın. Kolay method/constructor seçimi isim ve arity ile belirsiz olabilir;
gerektiğinde descriptor'ı açık seçin. Reflection private alanları açma veya object
offset'lerini tahmin etme izni değildir.

Generic export'ta sonlu somut public yüzey üretin. Açık T, native C++ template
veya kaynak isim string'i taşınabilir dynamic ABI değildir. Argüman/dönüş
biçimini export metadata'sıyla doğrulayın. Her generic/reflection/callable biçimi
için tam kit eşitliği `*` durumundadır; desteklenmeyen biçimler reddedilmelidir.

## Reload ve hata yönetimi

Eski iş kabulünü durdurun, sahip task'ları bitirin/iptal edin, şeması uyumlu
snapshot kaydedin; yeni nesli yükleyip doğrulayın, başlatıp restore edin; sonra
yeni instance'ı yayımlayın. Wire/callback/thunk ihtiyaç duyabildiği sürece eski
image'ı tutun. Snapshot dönüşüm hatası başarısız değişimdir; yarım başlatılmış
instance yayımlama izni değildir.

Save-state için ham process belleği kopyalamayın. Native kaynak pointer'ını
serileştirmek yerine kaynağı yeniden açmak gerekebilir. Context bırakılmadan
callback kaydını kaldırın; exception'ı ABI sınırında tutun. Başarısız native çağrı
çağıranın durumunu değiştirmiş olabilir; transaction değildir. Tam unload/iptal/
platform kabulü `*` durumundadır; [mevcut sınırlara](troubleshooting.md) bakın.
