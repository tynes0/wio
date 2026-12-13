# Standart kütüphane rehberi

Std tarayıcısı hayali gelecek imzaları değil araç zincirinin mevcut kütüphanesini
anlatır. Realm, fonksiyon, object, component, interface, extension, constructor,
metot, alan, sabit, takma ad, enum/flagset üyesi ve attribute dahil tüm kaynak
bildirim kategorilerini kapsar. İç/private kayıtlar etiketlidir; önerilen genel API değildir.

## Import yolu ve tam sahip

`use Std::Buffer;`, `std/Buffer.wio` dosyasını yükler; standart import yazımı
her platformda büyük/küçük harfe duyarlıdır. Genel türler `Std::ByteBuffer`,
`Std::StringBuilder`, `Std::Vector2` ve `Std::Span` gibi kısa adlarla sunulur.
Şeffaf alias alttaki nominal türü ve sahipliği korur. Fonksiyon aileleri realm
olarak kalır; `use Std::Span as Windows;` gibi açık alias, yeni bir tür değil
`Std::Spans` işlemlerini seçer. Dosya adıyla fonksiyon realm'i aynı olmak
zorunda değildir. İmzanın yanında gösterilen tam sahibi kullanın.
Bakımı yapılan std/tool Wio dosyalarının adları PascalCase'dir.

## Bir kaydı okumak

Her bildirim kaynak kimliği, görünürlük, imza ve varsa native eşlemeyi kaydeder.
Callable açıklaması parametre, dönüş sözleşmesi, alıcının değişimi, hata davranışı
ve örnekleri ayırır. Overload'lar ayrı kalır; farklı argüman farklı davranış
seçebilir. Türler alan/constructor/ilgili üyelerini; enum'lar durum ve değerlerini sunar.

Örnekler köşeli attribute kullanır fakat mevcut API türlerini korur. Result,
çağıran sözleşmesine göre normal/`!`/`?` işleme izin verir; Option, doküman
geleneğiyle bu sözdizimini kazanmaz. Boolean dönüş status veya veri olabilir;
işlemin sözleşmesini okuyun.

## Aile seçmek

- Çekirdek: result, option, traits, meta, attribute, reflect, resource.
- Metin/biçim: strings, chars, unicode, convert, builders, encoding, JSON, CSV,
  config, serialization, localization, MIME, regex.
- Değer/bellek: collections, algorithms, sort, iterator, range, vector, span,
  tuple, queue, sets, buffer, heap, binary.
- Sayı/yardımcı: math, numeric, bigint, geometry, hash, random, statistics,
  semantic version, UUID.
- Sistem: console, I/O, filesystem, path, OS, environment, platform, process,
  stream, compression, log, assert, benchmark.
- Zaman/eşzamanlılık: time, async, concurrency, event, net.

## Dikkat edilmesi gereken mevcut sözleşmeler

`Std::Span` generic olmayan denetimli start/count aralık token'ıdır. View referansı alan
olarak saklanıp kaçamadığından ödünç dizi ayrıca geçirilir. C++ span adı altında
sarkık pointer saklamaz. Varsayılan hash FNV-1a; SHA-256 ayrı kriptografik API'dir.
Varsayılan random MT19937'dir; belirli PRNG güvenli rastgele byte kaynağı değildir.

## Standartlaşma geçişi *

Result-first erişim, Try/Raw/gereksiz alias kaldırma, marker flag, modül
birleştirme ve ortak kaynak stili planlıdır. Uygulandığında referans yeniden
üretilip gözden geçirilmelidir. Kaynakla eşleşen kayıtta bugünkü adı gelecekte
istenen adla değiştirmeyin. Genel API kaldırmak doküman satırını silmek değil,
tüketiciyi birlikte geçirmek ister.

## Tam API kaydını okumak

Modül, ardından tür seçin. Alan, constructor, method, enum/flagset üyesi ve
extension işlemleri sahibinin içinde kalır; üye araması sahibi görünür tutar.
Private bildirimler uygulama ayrıntısıdır; önerilen public bağımlılık değildir.
Yalnızca public API için görünürlük filtresini kullanın.

Her callable gerçek imza, generic slot, parametre türü/varsayılanı, receiver
değişimi, dönüş sözleşmesi, native kimlik, kullanım örüntüsü ve kaynak taşır.
Modülde tam kaynak örneği ile aile düzeyinde davranış/hata sınırı vardır.
Overload'ları ayrı açın: farklı parametre/dönüşlü benzer isim aynı işlem değildir.
Attribute kayıtları hedef/retention/politika bildirimlerini içerir; enum değerleri
ilgisiz global API kartı olmak yerine enum'un altında durur.

## Hata, birim ve maliyet kontrol listesi

Result döndüren işlem yapısal hatayı korur. Option yokluğu anlatır; strict/doğrudan
API iki koleksiyonu da döndürmeden hata verebilir. Raw/Try/Or uyumluluk adları
eşdeğer değildir. Fallback eksik veriyi gizleyebilir; yalnızca uygulama politikasıysa
kullanın. Milisaniye/saniye, bayt/text skaler, konum/sayı ve ödünç view/sahip
kopya ayrımını denetleyin.

Reserve/append kapasiteyi kullanabilir; sıfır allocation sözü değildir. Koleksiyon
döndüren Map/filter/Sorted tahsis/kopya yapabilir. Hash dolaşımı kararlı sıra
değildir; SHA-256 varsayılan arama hash'i değildir. Regex runtime/recursion
sınırları keyfî girdi için karmaşıklık garantisi değildir. Native işlemlerin OS
hata ve kapanış sözleşmesini inceleyin. Sayısal/case-folding/normalizasyon
yardımcılarının hassasiyet/kodlama alanı vardır; genel eşanlamlı değillerdir.
Method adı ölçülmemiş karmaşıklık veya hız oranı vaat etmez.

Sıradan dil davranışında [yerleşik üyelerden](builtins.md), yabancı kütüphanede
[native projeden](native-project.md) başlayın. Gerçek standartlaşma geçişine kadar
mevcut std örneği ve kaynağı korunur; belge olmayan gelecek API adları öğretmez.
