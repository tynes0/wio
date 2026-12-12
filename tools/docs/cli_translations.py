"""Reviewed Turkish explanations for actual current CLI option descriptions."""
TURKISH = dict(line.split('|', 1) for line in '''
Binds NAME=SOURCE_ROOT in an explicit source-package import context.|Açık kaynak-paket import bağlamında NAME=SOURCE_ROOT eşlemesini tanımlar.
Binds NAME=FACADE_FILE for a source package; normally supplied by the project CLI.|Kaynak paketi için NAME=FACADE_FILE eşlemesini tanımlar; normalde proje CLI sağlar.
Identifies the registered source package owning the current project.|Geçerli projenin sahibi olan kayıtlı kaynak paketini belirtir.
Adds a runtime argument when --run launches the output executable.|--run çıktıyı başlatırken bir uygulama argümanı ekler.
Adds an extra Wio module search directory for user imports.|Kullanıcı importları için Wio modül arama dizini ekler.
Adds an extra include directory for the backend C++ compiler.|Backend C++ derleyicisine include dizini ekler.
Adds an extra library or library file for the backend C++ linker.|Backend C++ linker'ına kütüphane veya kütüphane dosyası ekler.
Adds an extra library search directory for the backend C++ compiler.|Backend C++ derleyicisine kütüphane arama dizini ekler.
Also remove the Wio bin directory from PATH.|Wio bin dizinini PATH'ten de kaldırır.
Append one application argument.|Bir uygulama argümanı ekler.
Append one native C++ compiler argument (repeatable).|Bir native C++ derleyici argümanı ekler; tekrarlanabilir.
Build configuration used for the package.|Paket için kullanılan derleme yapılandırması.
Build or test configuration.|Derleme veya test yapılandırması.
Build the Windows visual installer .exe when supported.|Destekleniyorsa görsel Windows kurulum .exe dosyasını üretir.
Builds the AST but does not execute the program.|AST oluşturur; programı çalıştırmaz.
Bypasses native adapter lookup and refreshes a valid cache entry after rebuilding.|Native adapter aramasını atlar; yeniden derlemeden sonra geçerli cache kaydını yeniler.
CMake build directory for the Wio repository.|Wio reposunun CMake derleme dizini.
Compile and run a tiny Wio backend probe.|Küçük Wio backend denemesini derleyip çalıştırır.
Compiles and then runs the output executable.|Derler, sonra çıktı executable'ını çalıştırır.
Directory where the versioned package folder will be written.|Sürümlü paket klasörünün yazılacağı dizin.
Do not ask interactive questions.|Etkileşimli soru sormaz.
Do not merge built-in Wio modules during analysis.|Analizde yerleşik Wio modüllerini birleştirmez.
Do not merge built-in Wio modules into the inspected program.|İncelenen programa yerleşik Wio modüllerini birleştirmez.
Do not prepend manifest arguments.|Manifest argümanlarını başa eklemez.
Emit a verified portable .wiob module.|Doğrulanmış taşınabilir .wiob modülü üretir.
Emit analyzed Typed WIR and stop before lowering.|Analiz edilmiş Typed WIR üretir; lowering öncesi durur.
Emit canonical Lowered WIR and stop before backend code generation.|Canonical Lowered WIR üretir; backend kod üretiminden önce durur.
Emits a verified .wiob module beside a native thunk library from the same Lowered WIR.|Aynı Lowered WIR'dan native thunk kütüphanesi yanında doğrulanmış .wiob üretir.
Emits only native bridge dependencies; requires --bytecode-sidecar.|Yalnızca native bridge bağımlılıklarını üretir; --bytecode-sidecar gerektirir.
Enables validated project-local native adapter reuse with a private build cohort.|Özel derleme grubu ile doğrulanmış proje-yerel native adapter kullanımını açar.
Force recompilation.|Yeniden derlemeyi zorlar.
Fresh private directory for the paired producer/bytecode and request receipt.|Eşlenmiş producer/bytecode ve istek kaydı için yeni özel dizin.
Generate into an existing directory.|Mevcut dizine üretir.
Generated project parent directory.|Üretilecek projenin üst dizini.
Generates <file>.wio.cpp, keeps it on disk, and stops before native backend compilation.|<file>.wio.cpp üretip diskte tutar; native backend derlemesinden önce durur.
Generates a verified portable .wiob module and stops before native compilation.|Doğrulanmış taşınabilir .wiob üretir; native derlemeden önce durur.
Generates analyzed Typed WIR and stops before backend lowering.|Analiz edilmiş Typed WIR üretir; backend lowering öncesi durur.
Generates canonical Lowered WIR and stops before backend code generation.|Canonical Lowered WIR üretir; backend kod üretiminden önce durur.
Header path string to place inside using cpp::header(...). Defaults to the header file name.|using cpp::header(...) içine yazılacak header yolu; varsayılan dosya adıdır.
How many times each scenario should be measured.|Her senaryonun kaç kez ölçüleceği.
Imports are ignored (Built-in imports are not). It is treated as a single file.|Kullanıcı importlarını yok sayar; yerleşik importları korur. Tek dosya olarak ele alır.
Include the Wio bin directory in PATH.|Wio bin dizinini PATH'e ekler.
Keep generated C++ and stop before backend compilation.|Üretilen C++'ı tutar; backend derlemesinden önce durur.
Keep the scratch directory after success.|Başarıdan sonra geçici çalışma dizinini tutar.
List matching tests without executing them.|Eşleşen testleri çalıştırmadan listeler.
List matching tests without running them.|Eşleşen testleri çalıştırmadan listeler.
Optional CMake generator override.|İsteğe bağlı CMake generator seçimi.
Optional explicit Wio toolchain root.|İsteğe bağlı açık Wio araç zinciri kökü.
Optional output .wio file override.|İsteğe bağlı çıktı .wio dosyası seçimi.
Optional path to ISCC.exe used for the Windows visual installer.|Görsel Windows kurulumu için isteğe bağlı ISCC.exe yolu.
Optional project build configuration override.|İsteğe bağlı proje derleme yapılandırması seçimi.
Optional project build directory override.|İsteğe bağlı proje derleme dizini seçimi.
Optional suffix appended to the package name.|Paket adına eklenen isteğe bağlı sonek.
Override the VM runner used for executable packaging.|Executable paketlemede kullanılan VM runner'ı seçer.
Override the emitted .wiob output path.|Üretilen .wiob çıktı yolunu değiştirir.
Override the emitted WIR output path.|Üretilen WIR çıktı yolunu değiştirir.
Override the run working directory.|Çalıştırma çalışma dizinini değiştirir.
Overrides the .wiob output path used by --emit-bytecode.|--emit-bytecode tarafından kullanılan .wiob çıktı yolunu değiştirir.
Overrides the backend output path.|Backend çıktı yolunu değiştirir.
Overrides the directory used for non-emitted generated backend intermediates.|Saklanması istenmemiş backend ara çıktılarının dizinini değiştirir.
Overrides the output path used by --emit-typed-wir or --emit-lowered-wir.|--emit-typed-wir veya --emit-lowered-wir çıktı yolunu değiştirir.
Package existing project outputs.|Mevcut proje çıktılarını paketler.
Package parent directory.|Paket üst dizini.
Passes an extra raw argument to the backend C++ compiler.|Backend C++ derleyicisine ek ham argüman aktarır.
Path to the C/C++ header to import.|İçe aktarılacak C/C++ header yolu.
Path to the JSON binding manifest.|JSON binding manifest yolu.
Persist the environment change for the current user.|Ortam değişimini mevcut kullanıcı için kalıcılaştırır.
Print the resolved invocation.|Çözümlenmiş çalıştırma komutunu yazdırır.
Prints the resolved backend toolchain, paths, and normalized inputs.|Çözümlenmiş backend araç zincirini, yollarını ve normalize girdileri yazdırır.
Project directory or makewio manifest path.|Proje dizini veya makewio manifest yolu.
Project template.|Proje şablonu.
Records native bridge file/toolchain dependencies without enabling cache reuse.|Cache kullanımını açmadan native bridge dosya/araç zinciri bağımlılıklarını kaydeder.
Regex filter passed to ctest -R.|ctest -R'ye aktarılan regex filtresi.
Regex matched against project-relative test paths.|Projeye göreli test yollarıyla eşleşen regex.
Replace an existing package directory.|Mevcut paket dizinini değiştirir.
Replace previous package outputs.|Önceki paket çıktılarını değiştirir.
Repo build directory used to configure and stage the package.|Paketi yapılandırıp hazırlamakta kullanılan repo derleme dizini.
Run CMake configure first.|Önce CMake configure çalıştırır.
Run ctest after a successful build.|Başarılı derlemeden sonra ctest çalıştırır.
Run existing project outputs.|Mevcut proje çıktılarını çalıştırır.
Run existing test executables.|Mevcut test executable'larını çalıştırır.
Scratch directory for generated performance inputs.|Üretilen performans girdileri için geçici çalışma dizini.
Select C++ generation input: wir (default) or legacy compatibility.|C++ üretim girdisini seçer: varsayılan wir veya legacy uyumluluk yolu.
Select C++ generation input: legacy or wir (experimental).|C++ üretim girdisini seçer: legacy veya wir; eski yardımın uyumluluk/deneysel etiketidir.
Suppress Wio progress; retain diagnostics and program output.|Wio ilerleme mesajlarını bastırır; tanılar ve program çıktısı korunur.
Show Wio tool invocation details on stderr.|Wio araç çağrısının ayrıntılarını stderr üzerinde gösterir.
Diagnostic color policy: auto, always, or never.|Tanı renk politikası: auto, always veya never.
Select project execution backend: native or vm.|Proje çalıştırma backend'ini seçer: native veya vm.
Selects C++ generation input: wir (default) or legacy (compatibility).|C++ üretim girdisini seçer: varsayılan wir veya uyumluluk legacy.
Selects backend output kind: exe, static, or shared.|Backend çıktı türünü seçer: exe, static veya shared.
Selects the paired bytecode contract: program (default) or library.|Eşlenmiş bytecode sözleşmesini seçer: varsayılan program veya library.
Shell syntax to emit for preview mode: powershell, cmd, or sh.|Önizlemede üretilecek shell sözdizimi: powershell, cmd veya sh.
Shell syntax to emit: powershell, cmd, or sh.|Üretilecek shell sözdizimi: powershell, cmd veya sh.
Show the Wio version.|Wio sürümünü gösterir.
Show this help menu.|Bu yardım menüsünü gösterir.
Show version.|Sürümü gösterir.
Shows AST.|AST gösterir.
Shows tokens.|Token'ları gösterir.
Skip building the Windows visual installer .exe.|Görsel Windows kurulum .exe üretimini atlar.
Skip creating the .zip archive.|.zip arşivi üretimini atlar.
Target Wio realm name for the generated bindings.|Üretilen binding'ler için hedef Wio realm adı.
Treat all warnings as errors.|Bütün uyarıları hata kabul eder.
Treat imported enums as flagsets when possible.|Mümkünse içe aktarılan enum'ları flagset yapar.
VM executable instruction budget per invocation; 0 = unlimited (default).|Her VM executable çağrısının instruction bütçesi; 0 sınırsızdır ve varsayılandır.
Validates and prints a portable .wiob module instead of compiling source.|Kaynak derlemek yerine taşınabilir .wiob modülünü doğrulayıp yazdırır.
Wio built-in library imports are ignored.|Wio yerleşik kütüphane importlarını yok sayar.
Writes a Chrome/Perfetto compiler phase trace to the selected JSON file.|Seçili JSON dosyasına Chrome/Perfetto derleyici aşama izi yazar.
Writes a native bridge requirements identity report; this does not enable cache reuse.|Native bridge gereksinim kimliği raporu yazar; cache kullanımını açmaz.
Report legacy syntax without modifying source.|Kaynağı değiştirmeden eski sözdizimini raporlar.
Rewrite supported legacy syntax in place; review the diff.|Desteklenen eski sözdizimini yerinde dönüştürür; diff'i inceleyin.
Exports NAME=SUBMODULE from its package source root (slash-separated).|Paketin kaynak kökünden NAME=SUBMODULE alt modülünü dışa açar (yol ayıracı /).
Declares OWNER=DEPENDENCY in the source graph; OWNER '.' denotes the root consumer.|Kaynak grafında OWNER=DEPENDENCY bağımlılığını bildirir; OWNER '.' kök kullanıcıyı belirtir.
'''.strip().splitlines())
