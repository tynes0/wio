# Komut satırı referansı

[Tam seçenek tabloları](cli-options.md), komut biçimlerini ve doğrudan derleyici
anahtarlarını güncel açıklamalarıyla ayrı listeler.

Genel görünüm için `wio` veya `wio --help` çalıştırın. `wio help KOMUT ALTKOMUT`
ve komutun `--help` seçeneği kabul edilen ayarları gösterir. CLI kaynak analizi,
derleyici geliştirme, proje build'i ve dağıtım paketlemesini ayırır.

## Dosyalar

| Komut | Amaç |
| --- | --- |
| `wio file check FILE` | Kaynağı çalıştırmadan analiz etmek |
| `wio file run FILE -- ARGS` | Dosyayı derlemek/çalıştırmak, argüman geçirmek |
| `wio file tokens FILE` | Token'ları incelemek |
| `wio file ast FILE` | Ayrıştırılmış sözdizimini incelemek |
| `wio file typed-wir FILE` | Typed WIR üretmek/incelemek |
| `wio file lowered-wir FILE` | Lowered WIR üretmek/incelemek |
| `wio file bytecode FILE` | Bytecode üretmek |
| `wio file disassemble FILE` | Bytecode çıktısını incelemek |

Kütüphane dosyası Entry içermek zorunda değildir: bağımsız `file check`
varsayılan olarak kütüphane hedefi kullanır. Projeye ait dosyalar manifest'in
frontend yollarını devralır; `--target exe` açıkça Entry ister. Proje entry
kontrolünde manifest hedefi korunur. [Bulma ve yol kurallarına](projects.md#bulma-ve-açık-ayarlar) bakın.

## Projeler

<a id="project-check"></a>

| Komut | Amaç |
| --- | --- |
| `wio project new NAME` | Seçilen şablonu oluşturmak |
| `wio project describe` | Çözülmüş proje ayarlarını ve raporları görmek |
| `wio project check` | Manifest-aware yalnızca frontend analizi |
| `wio project build` | Gereken WIR/backend/native/host build'ini yapmak |
| `wio project run` | Executable veya ayarlı host'u derleyip çalıştırmak |
| `wio project test` | Projenin ayarlı testlerini çalıştırmak |
| `wio project package` | Dağıtılabilir proje çıktılarını hazırlamak |

Komutlar çalışma dizini veya üstlerinde `wio.makewio` arar. Açık dizin/manifest
için `--project PATH` kullanın. `--backend native|vm` yürütmeyi;
`--config Debug|Release` yapılandırmayı seçer. `--no-build` çalıştırılabilir mevcut
çıktı ister; düzenlenmiş kaynaklarla güncel olduğunu kanıtlamaz. `--rebuild` ilgili reuse'u
atlar. Check, build/run seçenekleri kabul etmez ve build çıktısı oluşturmaz/değiştirmez.

```sh
wio project check --project ./app
wio project run --project ./app --backend vm -- --verbose
wio project build --config Release --emit-cpp
```

## Araç zinciri ve katkı komutları

| Aile | Amaç |
| --- | --- |
| `wio build` | Wio araç zinciri kaynak deposunu configure/build etmek |
| `wio test` | Araç zinciri testlerini çalıştırmak/listelemek/filtrelemek |
| `wio bind new` | Binding manifest/çıktısı oluşturmak |
| `wio bind import` | Header'dan desteklenen bildirimleri almak |
| `wio env print` | Kabuğa özel ortam komutlarını yazdırmak |
| `wio env setup` / `remove` | İstenen ortam kurulumunu uygulamak/kaldırmak |
| `wio env status` / `doctor` | Araç zinciri keşif/kurulumunu tanılamak |
| `wio package` | Keyfi app değil araç zinciri dağıtımını paketlemek |
| `wio perf smoke` | Geliştirme performans smoke işini çalıştırmak |
| `wio migrate attributes` | Desteklenen attribute geçişini kontrol etmek/yazmak |
| `wio migrate applications` | Desteklenen application geçişini kontrol etmek/yazmak |

`wio build` (derleyici deposu) ile `wio project build` (uygulamanız) ayrımını
koruyun. İlk `--` program argümanlarını ayırır. Tırnaklama kabuğa aittir;
editör/build sisteminden başlatırken birleştirilmiş shell string'i yerine argüman listesi kullanın.

## Tanılar ve çıkış durumu

Wio tanı ve ilerleme mesajlarını stderr'e; yardım, JSON açıklama, kaynak/IR
dökümü ve uygulama çıktısını stdout'a yazar. Başarı 0, CLI kullanım hatası 2,
işlemsel hata 1 döndürür. Başlatılan uygulamanın çıkış kodu aynen korunur.
Analysis-only başarı
C++ template veya link girdisini doğrulamaz. Frontend hatası, native build
hatası ve VM çalışma zamanı hatasını ayırmak için `project describe` ve
[sorun giderme](troubleshooting.md) bölümünü kullanın.

Komuttan önceki `--quiet`/`-q`, `--verbose`, `--color auto|always|never` CLI
sunumunu ayarlar; proje komutları bunları kendi seçenekleri arasında da kabul
eder. Baştaki `--no-color`, `--color never` eşdeğeridir. Quiet ve verbose
birlikte kullanılamaz. Otomatik renk `NO_COLOR` ve yönlendirilmiş stderr'i
dikkate alır; açık always bu otomatik politikayı geçersiz kılar. Quiet yalnızca
bilinen Wio ilerlemesini bastırır; tanıları, sınıflandırılamayan harici araç
çıktısını veya uygulama I/O'sunu silmez. Verbose, hassas olabilecek argüman
değerleri yerine araç yolu, argüman sayısı ve çalışma dizinini gösterir.
Ham compiler/file-run alt süreçleri stream'leri devralır: CLI renk/quiet
politikası bunların dökümlerini veya uygulama çıktısını yakalayıp değiştirmez.

CMake proje adaptörü ve `scripts/Invoke-WioProject.ps1`, hazır/kurulu CLI ister.
Hiçbiri derleyiciyi örtülü olarak yeniden derlemez/bootstrap etmez.

## Run argümanları ve çıktı inceleme

`wio run`, `wio project run` kısaltmasıdır. Run argümanları manifest `run.args`,
tekrarlanan `--arg VALUE`, ardından `--` sonrası argümanlardan oluşturulur.
`--no-manifest-args` ilk grubu çıkarır; `--cwd DIR` çalışma dizinini değiştirir;
`--print-command` çözülen başlatmayı gösterir. Program çıkış kodu aynen döner.

`project build --emit-cpp` üretilen C++'ı saklar ve C++/host derlemeden durur.
`--emit-typed-wir` ve `--emit-lowered-wir` ilgili IR evresinde durur;
`--ir-output FILE` yol seçer. Tek emission modu seçilir. Bunlar açık build
tanılarıdır; analysis-only check'in yan etkileri değildir.

`project test --list` testleri listeler; `--filter REGEX` proje-relative test
yollarını seçer. Her test manifest native/import ayarlarıyla ayrı executable'dır.
`project package --output-dir DIR` dağıtım hazırlar; `--clean` verilmezse mevcut
paket korunur. Ayrılmış çıktı dizini kullanın.

## VM politika seçenekleri

Executable projelerde varsayılan sınırsız instruction yürütmedir. `--backend vm`
ile `--vm-instruction-limit N` veya `[vm] instructionLimit = N` kullanılır. N,
ondalık unsigned 64-bit değerdir; sıfır kotayı açıkça kapatır. Politika paketlenmiş
image ile taşınır. `--no-build` politika uyuşmazlığında eski image'i sessizce
çalıştırmaz, reddeder. Library'de politika host'a aittir. Doğrudan embedding
`MachineOptions` sınırlı varsayılanını korur.

```sh
wio project run --backend vm --vm-instruction-limit 50000000
wio-vm app.wiob --instruction-limit 50000000 -- --application-argument
```

Kota aynı yürütme durumunda çağrı ve coroutine resume boyunca sürer. WVM1008
kota tükenmesidir; derleme hatası veya duvar saati/native çağrı timeout'u değildir.

## Ortam ve kaynak geçişleri

`env print --wio-root PATH --shell powershell --add-path` komutları önizler;
`env setup --set-user --add-path` istenen kullanıcı ayarlarını değiştirir.
Status/doctor tanısaldır. Kalıcı ortam değişiminden sonra yeni terminal açın.
`env remove --set-user --remove-path` istenen Wio kaydını kaldırır.

`migrate attributes PATH --check` eski ekleri bildirir, bulursa 1 döner.
`--write` string ve yorumları koruyarak desteklenen kaynak-duyarlı dönüşümü yapar.
Diff'i inceleyin: postfix yapılar ve schedule/resource dönüşümleri bağlam isteyebilir.
`migrate applications` eşdeğer ifade edemediği schedule'ları bilerek bırakır.
Başarılı geçiş build testi değildir.

Compiler profilleme için doğrudan derlemede `--profile-compiler FILE` vardır.
Chrome/Perfetto trace biçiminde isteğe bağlı evre süreleri kaydeder; normal build
profil dosyası oluşturmaz. `--show-backend-info --dry-run` çözülen native toolchain
girdilerini backend'i çalıştırmadan gösterir.
