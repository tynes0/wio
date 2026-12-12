# Komut seçenekleri ve derleyici anahtarları

Bu tablolar kurulu CLI seçeneklerini listeler. Varsayılanlar, çakışmalar ve manifest çözümü için [CLI akışlarını](cli.md) ve [proje ayarlarını](projects.md) okuyun. Parser bir yazımı kabul etse bile komuta özel doğrulama kuralı kaldırılmaz.

Doğrudan derleyici anahtarları kaynak dosya adından sonra gelir. File komutları desteklenen derleyici argümanlarını aktarır; project komutları kendi tablolarını ve manifesti kullanır. Özellikle --single-file kullanıcı importlarını yok sayar; kütüphaneyi proje bağlamında denetlemenin yerine geçmez.

## wio project new

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--force` | Mevcut dizine üretir. | — |
| `--template <value>` | Proje şablonu. | — |
| `--output-dir <value>` | Üretilecek projenin üst dizini. | — |
| `--verbose` | Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir. | — |
| `--color <value>` | Tanı renk politikası: auto, always veya never. | — |
| `--quiet, -q` | Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur. | — |

## wio project describe

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--verbose` | Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir. | — |
| `--color <value>` | Tanı renk politikası: auto, always veya never. | — |
| `--quiet, -q` | Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur. | — |
| `--cpp-backend <value>` | C++ üretim girdisini seçer: varsayılan wir veya legacy uyumluluk yolu. | — |
| `--build-dir <value>` | İsteğe bağlı proje derleme dizini seçimi. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--vm-runner <value>` | Executable paketlemede kullanılan VM runner'ı seçer. | — |
| `--backend-arg <value>` | Bir native C++ derleyici argümanı ekler; tekrarlanabilir. | Evet |
| `--config <value>` | İsteğe bağlı proje derleme yapılandırması seçimi. | — |
| `--project <value>` | Proje dizini veya makewio manifest yolu. | — |

## wio project check

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--backend <value>` | Proje çalıştırma backend'ini seçer: native veya vm. | — |
| `--verbose` | Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir. | — |
| `--color <value>` | Tanı renk politikası: auto, always veya never. | — |
| `--quiet, -q` | Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur. | — |
| `--cpp-backend <value>` | C++ üretim girdisini seçer: varsayılan wir veya legacy uyumluluk yolu. | — |
| `--build-dir <value>` | İsteğe bağlı proje derleme dizini seçimi. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--vm-runner <value>` | Executable paketlemede kullanılan VM runner'ı seçer. | — |
| `--backend-arg <value>` | Bir native C++ derleyici argümanı ekler; tekrarlanabilir. | Evet |
| `--no-builtin, -B` | Analizde yerleşik Wio modüllerini birleştirmez. | — |
| `--config <value>` | İsteğe bağlı proje derleme yapılandırması seçimi. | — |
| `--project <value>` | Proje dizini veya makewio manifest yolu. | — |

## wio project build

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--bytecode-output <value>` | Üretilen .wiob çıktı yolunu değiştirir. | — |
| `--ir-output <value>` | Üretilen WIR çıktı yolunu değiştirir. | — |
| `--emit-bytecode` | Doğrulanmış taşınabilir .wiob modülü üretir. | — |
| `--vm-instruction-limit <value>` | Her VM executable çağrısının instruction bütçesi; 0 sınırsızdır ve varsayılandır. | — |
| `--no-builtin, -B` | İncelenen programa yerleşik Wio modüllerini birleştirmez. | — |
| `--backend-arg <value>` | Bir native C++ derleyici argümanı ekler; tekrarlanabilir. | Evet |
| `--vm-runner <value>` | Executable paketlemede kullanılan VM runner'ı seçer. | — |
| `--cpp-backend <value>` | C++ üretim girdisini seçer: varsayılan wir veya legacy uyumluluk yolu. | — |
| `--project <value>` | Proje dizini veya makewio manifest yolu. | — |
| `--rebuild, --configure` | Yeniden derlemeyi zorlar. | — |
| `--quiet, -q` | Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur. | — |
| `--emit-typed-wir` | Analiz edilmiş Typed WIR üretir; lowering öncesi durur. | — |
| `--color <value>` | Tanı renk politikası: auto, always veya never. | — |
| `--emit-lowered-wir` | Canonical Lowered WIR üretir; backend kod üretiminden önce durur. | — |
| `--emit-cpp` | Üretilen C++'ı tutar; backend derlemesinden önce durur. | — |
| `--verbose` | Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir. | — |
| `--config <value>` | İsteğe bağlı proje derleme yapılandırması seçimi. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--build-dir <value>` | İsteğe bağlı proje derleme dizini seçimi. | — |
| `--backend <value>` | Proje çalıştırma backend'ini seçer: native veya vm. | — |

## wio project run

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--arg <value>` | Bir uygulama argümanı ekler. | Evet |
| `--no-manifest-args` | Manifest argümanlarını başa eklemez. | — |
| `--cwd, --working-directory <value>` | Çalıştırma çalışma dizinini değiştirir. | — |
| `--no-build` | Mevcut proje çıktılarını çalıştırır. | — |
| `--vm-instruction-limit <value>` | Her VM executable çağrısının instruction bütçesi; 0 sınırsızdır ve varsayılandır. | — |
| `--backend-arg <value>` | Bir native C++ derleyici argümanı ekler; tekrarlanabilir. | Evet |
| `--vm-runner <value>` | Executable paketlemede kullanılan VM runner'ı seçer. | — |
| `--print-command` | Çözümlenmiş çalıştırma komutunu yazdırır. | — |
| `--cpp-backend <value>` | C++ üretim girdisini seçer: varsayılan wir veya legacy uyumluluk yolu. | — |
| `--project <value>` | Proje dizini veya makewio manifest yolu. | — |
| `--rebuild, --configure` | Yeniden derlemeyi zorlar. | — |
| `--quiet, -q` | Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur. | — |
| `--color <value>` | Tanı renk politikası: auto, always veya never. | — |
| `--verbose` | Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir. | — |
| `--config <value>` | İsteğe bağlı proje derleme yapılandırması seçimi. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--build-dir <value>` | İsteğe bağlı proje derleme dizini seçimi. | — |
| `--backend <value>` | Proje çalıştırma backend'ini seçer: native veya vm. | — |

## wio project test

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--no-build` | Mevcut test executable'larını çalıştırır. | — |
| `--vm-runner <value>` | Executable paketlemede kullanılan VM runner'ı seçer. | — |
| `--config <value>` | İsteğe bağlı proje derleme yapılandırması seçimi. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--build-dir <value>` | İsteğe bağlı proje derleme dizini seçimi. | — |
| `--cpp-backend <value>` | C++ üretim girdisini seçer: varsayılan wir veya legacy uyumluluk yolu. | — |
| `--project <value>` | Proje dizini veya makewio manifest yolu. | — |
| `--rebuild, --configure` | Yeniden derlemeyi zorlar. | — |
| `--quiet, -q` | Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur. | — |
| `--color <value>` | Tanı renk politikası: auto, always veya never. | — |
| `--list` | Eşleşen testleri çalıştırmadan listeler. | — |
| `--verbose` | Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir. | — |
| `--backend-arg <value>` | Bir native C++ derleyici argümanı ekler; tekrarlanabilir. | Evet |
| `--filter <value>` | Projeye göreli test yollarıyla eşleşen regex. | — |

## wio project package

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--no-build` | Mevcut proje çıktılarını paketler. | — |
| `--clean` | Mevcut paket dizinini değiştirir. | — |
| `--vm-instruction-limit <value>` | Her VM executable çağrısının instruction bütçesi; 0 sınırsızdır ve varsayılandır. | — |
| `--backend-arg <value>` | Bir native C++ derleyici argümanı ekler; tekrarlanabilir. | Evet |
| `--vm-runner <value>` | Executable paketlemede kullanılan VM runner'ı seçer. | — |
| `--cpp-backend <value>` | C++ üretim girdisini seçer: varsayılan wir veya legacy uyumluluk yolu. | — |
| `--project <value>` | Proje dizini veya makewio manifest yolu. | — |
| `--rebuild, --configure` | Yeniden derlemeyi zorlar. | — |
| `--quiet, -q` | Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur. | — |
| `--color <value>` | Tanı renk politikası: auto, always veya never. | — |
| `--verbose` | Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir. | — |
| `--output-dir <value>` | Paket üst dizini. | — |
| `--config <value>` | İsteğe bağlı proje derleme yapılandırması seçimi. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--build-dir <value>` | İsteğe bağlı proje derleme dizini seçimi. | — |
| `--backend <value>` | Proje çalıştırma backend'ini seçer: native veya vm. | — |

## wio build

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--test` | Başarılı derlemeden sonra ctest çalıştırır. | — |
| `--configure` | Önce CMake configure çalıştırır. | — |
| `--config <value>` | Derleme veya test yapılandırması. | — |
| `-v` | Wio sürümünü gösterir. | — |
| `--build-dir <value>` | Wio reposunun CMake derleme dizini. | — |

## wio test

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--list` | Eşleşen testleri çalıştırmadan listeler. | — |
| `--filter <value>` | ctest -R'ye aktarılan regex filtresi. | — |
| `--configure` | Önce CMake configure çalıştırır. | — |
| `--config <value>` | Derleme veya test yapılandırması. | — |
| `-v` | Wio sürümünü gösterir. | — |
| `--build-dir <value>` | Wio reposunun CMake derleme dizini. | — |

## wio bind new

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--output <value>` | İsteğe bağlı çıktı .wio dosyası seçimi. | — |
| `-v` | Wio sürümünü gösterir. | — |
| `--manifest <value>` | JSON binding manifest yolu. | — |

## wio bind import

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `-v` | Wio sürümünü gösterir. | — |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--prefer-flagset` | Mümkünse içe aktarılan enum'ları flagset yapar. | — |
| `--header-include <value>` | using cpp::header(...) içine yazılacak header yolu; varsayılan dosya adıdır. | — |
| `--output <value>` | İsteğe bağlı çıktı .wio dosyası seçimi. | — |
| `--realm <value>` | Üretilen binding'ler için hedef Wio realm adı. | — |
| `--header <value>` | İçe aktarılacak C/C++ header yolu. | — |

## wio env print

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `-v` | Wio sürümünü gösterir. | — |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--add-path` | Wio bin dizinini PATH'e ekler. | — |
| `--shell <value>` | Üretilecek shell sözdizimi: powershell, cmd veya sh. | — |
| `--wio-root <value>` | İsteğe bağlı açık Wio araç zinciri kökü. | — |

## wio env setup

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--no-prompt` | Etkileşimli soru sormaz. | — |
| `-v` | Wio sürümünü gösterir. | — |
| `--set-user` | Ortam değişimini mevcut kullanıcı için kalıcılaştırır. | — |
| `--add-path` | Wio bin dizinini PATH'e ekler. | — |
| `--wio-root <value>` | İsteğe bağlı açık Wio araç zinciri kökü. | — |

## wio env status

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `-v` | Wio sürümünü gösterir. | — |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--wio-root <value>` | İsteğe bağlı açık Wio araç zinciri kökü. | — |

## wio env remove

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--version` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--remove-path` | Wio bin dizinini PATH'ten de kaldırır. | — |
| `--no-prompt` | Etkileşimli soru sormaz. | — |
| `-v` | Wio sürümünü gösterir. | — |
| `--set-user` | Ortam değişimini mevcut kullanıcı için kalıcılaştırır. | — |
| `--shell <value>` | Önizlemede üretilecek shell sözdizimi: powershell, cmd veya sh. | — |
| `--wio-root <value>` | İsteğe bağlı açık Wio araç zinciri kökü. | — |

## wio env doctor

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `-v` | Wio sürümünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `--version` | Wio sürümünü gösterir. | — |
| `--backend-smoke` | Küçük Wio backend denemesini derleyip çalıştırır. | — |
| `--wio-root <value>` | İsteğe bağlı açık Wio araç zinciri kökü. | — |

## wio package

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `-v` | Wio sürümünü gösterir. | — |
| `--generator <value>` | İsteğe bağlı CMake generator seçimi. | — |
| `--visual-installer` | Destekleniyorsa görsel Windows kurulum .exe dosyasını üretir. | — |
| `--clean` | Önceki paket çıktılarını değiştirir. | — |
| `--inno-compiler <value>` | Görsel Windows kurulumu için isteğe bağlı ISCC.exe yolu. | — |
| `--no-visual-installer` | Görsel Windows kurulum .exe üretimini atlar. | — |
| `--no-zip` | .zip arşivi üretimini atlar. | — |
| `--build-dir <value>` | Paketi yapılandırıp hazırlamakta kullanılan repo derleme dizini. | — |
| `--config <value>` | Paket için kullanılan derleme yapılandırması. | — |
| `--output-dir <value>` | Sürümlü paket klasörünün yazılacağı dizin. | — |
| `--help` | Bu yardım menüsünü gösterir. | — |
| `-h` | Bu yardım menüsünü gösterir. | — |
| `--version-suffix <value>` | Paket adına eklenen isteğe bağlı sonek. | — |
| `--version` | Wio sürümünü gösterir. | — |

## wio perf smoke

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--version, -v` | Wio sürümünü gösterir. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--keep-scratch` | Başarıdan sonra geçici çalışma dizinini tutar. | — |
| `--scratch-dir <value>` | Üretilen performans girdileri için geçici çalışma dizini. | — |
| `--iterations <value>` | Her senaryonun kaç kez ölçüleceği. | — |

## wio migrate attributes

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--check` | Kaynağı değiştirmeden eski sözdizimini raporlar. | — |
| `--write` | Desteklenen eski sözdizimini yerinde dönüştürür; diff'i inceleyin. | — |

## wio migrate applications

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--check` | Kaynağı değiştirmeden eski sözdizimini raporlar. | — |
| `--write` | Desteklenen eski sözdizimini yerinde dönüştürür; diff'i inceleyin. | — |

## wio file run

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## wio file check

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## wio file tokens

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## wio file ast

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## wio file typed-wir

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## wio file lowered-wir

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## wio file bytecode

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## wio file disassemble

[File komut sözdizimini](cli.md) ve aşağıdaki desteklenen derleyici argümanlarını kullanır.

## Doğrudan derleyici seçenekleri

| Seçenek | Anlamı | Tekrarlanır |
| --- | --- | --- |
| `--backend-arg <value>` | Backend C++ derleyicisine ek ham argüman aktarır. | Evet |
| `--bytecode-output <value>` | --emit-bytecode tarafından kullanılan .wiob çıktı yolunu değiştirir. | — |
| `--bytecode-sidecar <value>` | Aynı Lowered WIR'dan native thunk kütüphanesi yanında doğrulanmış .wiob üretir. | — |
| `--bytecode-sidecar-kind <value>` | Eşlenmiş bytecode sözleşmesini seçer: varsayılan program veya library. | — |
| `--cpp-backend <value>` | C++ üretim girdisini seçer: varsayılan wir veya uyumluluk legacy. | — |
| `--disassemble-bytecode` | Kaynak derlemek yerine taşınabilir .wiob modülünü doğrulayıp yazdırır. | — |
| `-d, --dry-run` | AST oluşturur; programı çalıştırmaz. | — |
| `--emit-bytecode` | Doğrulanmış taşınabilir .wiob üretir; native derlemeden önce durur. | — |
| `--emit-cpp` | <file>.wio.cpp üretip diskte tutar; native backend derlemesinden önce durur. | — |
| `--emit-lowered-wir` | Canonical Lowered WIR üretir; backend kod üretiminden önce durur. | — |
| `--emit-typed-wir` | Analiz edilmiş Typed WIR üretir; backend lowering öncesi durur. | — |
| `--help, -h` | Bu yardım menüsünü gösterir. | — |
| `--include-dir <value>` | Backend C++ derleyicisine include dizini ekler. | Evet |
| `--intermediate-dir <value>` | Saklanması istenmemiş backend ara çıktılarının dizinini değiştirir. | — |
| `--ir-output <value>` | --emit-typed-wir veya --emit-lowered-wir çıktı yolunu değiştirir. | — |
| `--link-dir <value>` | Backend C++ derleyicisine kütüphane arama dizini ekler. | Evet |
| `--link-lib <value>` | Backend C++ linker'ına kütüphane veya kütüphane dosyası ekler. | Evet |
| `--module-dir <value>` | Kullanıcı importları için Wio modül arama dizini ekler. | Evet |
| `--native-adapter-cache <value>` | Özel derleme grubu ile doğrulanmış proje-yerel native adapter kullanımını açar. | — |
| `--native-adapter-rebuild` | Native adapter aramasını atlar; yeniden derlemeden sonra geçerli cache kaydını yeniler. | — |
| `--native-bridge-only` | Yalnızca native bridge bağımlılıklarını üretir; --bytecode-sidecar gerektirir. | — |
| `--native-cohort-output <value>` | Eşlenmiş producer/bytecode ve istek kaydı için yeni özel dizin. | — |
| `--native-dependencies-output <value>` | Cache kullanımını açmadan native bridge dosya/araç zinciri bağımlılıklarını kaydeder. | — |
| `--native-requirements-output <value>` | Native bridge gereksinim kimliği raporu yazar; cache kullanımını açmaz. | — |
| `-B, --no-builtin` | Wio yerleşik kütüphane importlarını yok sayar. | — |
| `-o <value>, --output <value>` | Backend çıktı yolunu değiştirir. | — |
| `--package-dependency <value>` | Kaynak grafında OWNER=DEPENDENCY bağımlılığını bildirir; OWNER '.' kök kullanıcıyı belirtir. | Evet |
| `--package-export <value>` | Paketin kaynak kökünden NAME=SUBMODULE alt modülünü dışa açar (yol ayıracı /). | Evet |
| `--package-facade <value>` | Kaynak paketi için NAME=FACADE_FILE eşlemesini tanımlar; normalde proje CLI sağlar. | Evet |
| `--package-project <value>` | Geçerli projenin sahibi olan kayıtlı kaynak paketini belirtir. | — |
| `--package-source <value>` | Açık kaynak-paket import bağlamında NAME=SOURCE_ROOT eşlemesini tanımlar. | Evet |
| `--profile-compiler <value>` | Seçili JSON dosyasına Chrome/Perfetto derleyici aşama izi yazar. | — |
| `-r, --run` | Derler, sonra çıktı executable'ını çalıştırır. | — |
| `--run-arg <value>` | --run çıktıyı başlatırken bir uygulama argümanı ekler. | Evet |
| `-a, --show-ast` | AST gösterir. | — |
| `--show-backend-info` | Çözümlenmiş backend araç zincirini, yollarını ve normalize girdileri yazdırır. | — |
| `-t, --show-tokens` | Token'ları gösterir. | — |
| `-S, --single-file` | Kullanıcı importlarını yok sayar; yerleşik importları korur. Tek dosya olarak ele alır. | — |
| `--target <value>` | Backend çıktı türünü seçer: exe, static veya shared. | — |
| `--version, -v` | Sürümü gösterir. | — |
| `-w, --warn-as-error` | Bütün uyarıları hata kabul eder. | — |

## Varsayılanlar ve doğrulama

Proje manifesti config, giriş, çıktı ve native bağımlılıkları sağlar. Açık override yalnızca komut kabul ediyorsa önceliklidir. Tek emission modu seçin; --run executable ister. --native-bridge-only eşlenmiş bytecode sidecar ve shared hedef ister. Tekrarlı backend/include/link argümanları shell komut stringleri değil ayrı argv öğeleridir. --dry-run inceleme/derleme modudur; yalnızca analiz sözleşmesi için file check/project check kullanın. Native adapter ayrıntıları ileri derleme kontrolleridir; keyfî eski DLL tekrar kullanılabilir vaadi değildir.
