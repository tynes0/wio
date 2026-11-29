# Testler ve performans ölçümü

Test belirtilen girdilerde belirli davranışı doğrular. Benchmark kaydedilmiş
ortamda tanımlı iş yükünü ölçer. Birinin geçmesi diğerinin yerine geçmez;
hızlı fakat yanlış sonuç optimizasyon değildir.

## Doğruluk testleri

Tür, sahiplik, hata, native layout ve yaşam döngüsü için kabul/red örnekleri
tutun. Tanı sözleşmenin parçasıysa çıkış koduyla birlikte tanıyı da denetleyin.
Frontend check runtime çıktısını test etmez; native programın çalışması VM'in
aynı davrandığını kanıtlamaz.

```sh
wio project test --list
wio project test --filter movement
wio test --filter vm_parity
```

Proje testi uygulamaya aittir; `wio test` derleyici deposunun test düzenini
çalıştırır. Uygun yerde Wio test programı ve taşınabilir Python orkestrasyonu
tercih edin. Platforma özel shell script'i platformlar arası sözleşmenin tek
ifadesi olmamalıdır.

## Backend karşılaştırma testleri

Aynı fixture'ı native ve VM'de çalıştırın, girdiyi denetleyip gözlemlenebilir
sonucu karşılaştırın. Delta/zaman, RNG başlangıcı ve dış olayları yeniden oynatın.
Tamsayı/gösterim sözleşmesini tam karşılaştırın; float epsilon yanlış f32 sınırını
gizleyemez. Hata, iptal ve temizlik de karşılaştırma gerektirir.

## wio-bench

`std::benchmark` process içi ölçüm/istatistik ve rapor yardımcılarını sağlar.
Wio ile yazılmış `wio-bench`, eşdeğer Wio native, VM, C++, C# işlerini
derleyip çalıştırır; Python ek karşılaştırma olabilir. Çalışma protokolü ve
manifest şeması için `tools/wio-bench/README.md` dosyasına bakın. Isınma, örnek,
iş/operasyon sayısı, checksum, toolchain ve flag'leri kaydedin.

Process peak RSS, CPU zamanı, C# managed allocation ve ölçümlenmiş C++ allocation
pencereleri farklı metriklerdir. Eksik bellek bilgisi sıfır değil kullanılamazdır.
Shipping ölçüm yolunda allocation diagnostic açıp onun ek maliyetini dilin doğal
runtime maliyeti saymayın.

## Release doğrulaması

Dar patch etkilenen/geçişli sözleşmeleri; geniş patch sınırlı ilgili regresyon
kümesini test eder. Minor geçiş kabul edilen politikayla tam suite çalıştırır.
Çalıştırılan ve atlanan kapsamı açık raporlayın. Commit bölmek geniş anlamsal
geçişi dar hâle getirmez.

## Tekrarlanabilir karşılaştırma çalıştırmak

Önce eşdeğer runtime girdisi ve bağımsız beklenen checksum hazırlayın.
[wio-bench protokolüyle](../../tools/wio-bench/README.md) benchmark manifesti
oluşturup doğrulayın; ardından yeni çıktı dizinleri kullanın:

```sh
wio-bench validate compute.bench.json
wio-bench run compute.bench.json --output results-before
wio-bench run compute.bench.json --output results-after
wio-bench compare results-before/results.json results-after/results.json
wio-bench report results-after/results.json
```

İkinci çalıştırma amaçlanan kaynak değişimi ve derlemeden sonra yapılır; hızlı
örnek seçilerek uydurulmuş kazanım değildir. Ham örnekleri, warmup'ı, kaynak/
runtime/araç zinciri hash'lerini ve bütün hataları koruyun. Doğru ama gürültülü
ölçüm doğrulanmamış olabilir; eksik sayaç sıfır değil kullanılamazdır. Native,
VM, derleyici zamanı ve process bellek metriklerini ayırın.

Hata raporuna en küçük Wio kaynağı, gerekiyorsa manifest/native fixture, tam
komutlar, beklenen ve iki backend'in gözlenen sonucunu ekleyin. Host hatasında
özel binary veya kimlik bilgisi değil ABI/yetenek ve modül neslini belirtin.
[Native proje](native-project.md) ve [session projesi](sdk-hosting.md) benchmark
baseline'ı değil tekrarlanabilir entegrasyon başlangıçlarıdır.
