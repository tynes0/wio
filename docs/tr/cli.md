# Komut satırı referansı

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

Kütüphane dosyası Entry içermek zorunda değildir. Kontrolde kütüphane hedefi/
bağlamı seçin; her `.wio` dosyasını executable saymayın. Import/native include
yolları manifest'ten geliyorsa proje kontrolünü tercih edin.

## Projeler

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

Sıfır olmayan çıkış istenen işlemin başarısız olduğunu belirtir. Araçlarda
compiler/backend stderr'ini ve kaynak konumlarını koruyun. Analysis-only başarı
C++ template veya link girdisini doğrulamaz. Frontend hatası, native build
hatası ve VM çalışma zamanı hatasını ayırmak için `project describe` ve
[sorun giderme](troubleshooting.md) bölümünü kullanın.
