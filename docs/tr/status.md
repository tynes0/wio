# V1 referansını okumak

Site, Wio v1 hedef sözleşmesini anlatır; v1'in yayımlandığını duyurmaz.
İndirme sayfasında gerçekten kullanılabilen araç zinciri gösterilir.

## Geliştirme işareti

`*`, geliştirmenin sürdüğünü belirtir. İşaretli sözleşme hiç uygulanmamış,
kısmen uygulanmış veya uyumluluk ve kabul çalışmaları bekliyor olabilir.
İşaret bulunduğu başlık, satır veya örnek için geçerlidir; aynı bölümdeki diğer
özellikleri kendiliğinden kapsamaz. İşaretli örnek mevcut derleyicide çalışma
sözü değil, hedef sözleşmenin örneğidir.

İşaret ancak uygulama, etkilenen native/VM testleri ve gerekli SDK/editör
tüketicileri aynı davranışta birleştiğinde kaldırılır. Sözdiziminin kabul edilmesi
tek başına tamamlanma değildir.

## Kesin yön ile açık kararların farkı

Köşeli parantezli attribute, Result-first denetimli std API'leri ve `while` yerine
`loop` kullanımı kabul edilmiş yönlerdir. Kalan geçişler ayrıca işaretlenir.
`fit`/`cast` dönüşüm matrisi, referans derinliği kolaylıkları, range üyelik
sözdizimi, duration değerinin sayıya çevrilirken birimi ve static üye kapsamı
ise hâlâ ayrıntılı karar gerektirir. İlgili bölümler açık noktayı belirtir;
kesinleşmemiş bir gramer uydurmaz.

## Bugünkü std ile v1 dil örnekleri

Std tarayıcısı mevcut kaynağı anlatır. Geçiş gerçekleşene kadar gerçek `Option`,
`Try...`, `Raw` ve Result dönüşlü imzalar korunur. Attribute ekleri köşeli
parantezle gösterilir; native kimliği veya API imzası değiştirilmez. V1 yönü
Result-first olsa bile mevcut bildirim başka tür döndürüyorsa onu esas alın.

## Backend eşitliği

Native ve VM aynı dili uygular. Aynı denetlenmiş girdilerde gözlemlenebilir durum
ve çıktı aynı olmalıdır. Performans farkı davranış farkına gerekçe değildir.
Saat okumaları, rastgele sayı başlangıçları, G/Ç ve zamanlama karşılaştırmalarda
denetlenmesi gereken girdilerdir. Tam uygunluk doğrulaması `*` olarak sürer;
belirli testlerin geçmesi tüm programların doğrulandığını göstermez.

## Uyumluluk ve iç planlar

İşaretsiz metin desteklenen modeli açıklar; sınırlamalar ilgili işlemin yanında
yer alır. Ürün sürümü, modül ABI revizyonu ve bytecode biçimi ayrı kimliklerdir.
İç planlar iş ve kanıt kaydı tutar; genel durum işaretlerini geçersiz kılmaz veya
bir özelliği kendiliğinden kullanılabilir yapmaz.
