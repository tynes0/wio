# Sorun giderme

Önce tam komut, çalışma dizini, `wio --version`, seçilmiş executable yolu,
manifest ve backend/config bilgisini kaydedin. Kaynak deposu, kurulu compiler
ve PATH'teki eski SDK farklı araç zincirlerini gösterebilir.

## Run çalışırken proje kontrolü hata veriyor

Manifest ayarları eksik tek dosya kontrolü yerine `wio project check --project
PATH` kullanın. Entry/import/include köklerini `project describe` ile inceleyin.
Yalnızca entry'nin import kapanışı kontrol edilir. Import edilen library dosyası
kendi Entry'sini istemez; executable hedefi ister. Eksik native sembol ve bozuk
C++ template için açık build gerekir; frontend check C++ derlemez.

## VM C++ derliyor

Native iş raporunda kaynak üretimi, preprocessing, toolchain sorgusu, object
derleme ve link'i ayırın. Cold custom-native proje adapter ister; standart
kapsamındaki executable istemeyebilir. Shared/static VM modülü gömme wrapper'ı
ister. Her native araç çağrısını bytecode compiler regresyonu saymadan
[backend](backends.md) bölümünü okuyun.

## VM instruction limit exceeded

WVM1008 seçili sonlu instruction bütçesinin bittiğini gösterir. Fonksiyon ID
konumdur; zorunlu olarak sebep değildir. Normal uygulama sınırsız application
politikasını kullanır; sınırlı host/test bilerek limit tutabilir. CLI/manifest/
embedding politikasını denetleyin; kalıcı yürütme ayarı değişince executable
zarfını yeniden derleyin. Sandbox bütçesini körlemesine yükselterek sonsuz döngüyü gizlemeyin.

## Hareket veya float sonucu farklı

Önce denetlenmiş input ve delta karşılaştırın. Düşük FPS tek başına hareketsizliği
açıklamaz. Araç zinciri güncellendiğinde üretilmiş entry kodu yenilensin diye
eski application bytecode'unu yeniden derleyin. Component kopyası/ref alias ve
f32-f64 genişlemesini ayrı küçültün. Karşılaştırma örneğinde programı değiştirmeyin;
backend'e özel workaround hatayı gizleyebilir.

## DLL yükleme, yollar ve temizlik

Runtime/producer'ı checkout'a değil son image'a göre dağıtın. Windows DLL global
başlatmada thread açıp beklemeyin; post-load başlatma kullanın. Etkilenen GNU
Windows wrapper/host build'leri ASCII build/runtime/output yolu isteyebilir.
Derin Windows staging temizliği takılabilir; geniş dizinleri recursive silmek
yerine yeni staging çıktısı seçin.

## Güvenlik ve bildirimler

Mevcut installer imzasızdır. Resmi indirme kaynağı ve SHA-256'yı doğrulayın;
kurmak için sistem genelindeki korumaları kapatmayın. Kod imzalama planlanan
dağıtım iyileştirmesidir; mevcut dosyanın imzalı olduğu iddiası değildir.
Bildirimde kaynak konumu, hata kodu, en küçük örnek ve native/VM sonucunu verin.
Secret veya özel anahtar paylaşmayın.
