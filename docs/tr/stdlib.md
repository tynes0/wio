# Standart kütüphane rehberi

Std tarayıcısı hayali gelecek imzaları değil araç zincirinin mevcut kütüphanesini
anlatır. Realm, fonksiyon, object, component, interface, extension, constructor,
metot, alan, sabit, takma ad, enum/flagset üyesi ve attribute dahil tüm kaynak
bildirim kategorilerini kapsar. İç/private kayıtlar etiketlidir; önerilen genel API değildir.

## Import yolu ve tam sahip

`use std::buffer;` dosyayı yükler. Bildirimin realm'i tam adını belirler.
Bazı modüller doğrudan `std` altında, bazıları iç realm'de tür bildirir.
Dosya adından isim uydurmak yerine imzanın yanında gösterilen sahibi kullanın.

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

`std::span::Span` denetimli start/count aralık token'ıdır. View referansı alan
olarak saklanıp kaçamadığından ödünç dizi ayrıca geçirilir. C++ span adı altında
sarkık pointer saklamaz. Varsayılan hash FNV-1a; SHA-256 ayrı kriptografik API'dir.
Varsayılan random MT19937'dir; belirli PRNG güvenli rastgele byte kaynağı değildir.

## Standartlaşma geçişi *

Result-first erişim, Try/Raw/gereksiz alias kaldırma, marker flag, modül
birleştirme ve ortak kaynak stili planlıdır. Uygulandığında referans yeniden
üretilip gözden geçirilmelidir. Kaynakla eşleşen kayıtta bugünkü adı gelecekte
istenen adla değiştirmeyin. Genel API kaldırmak doküman satırını silmek değil,
tüketiciyi birlikte geçirmek ister.
