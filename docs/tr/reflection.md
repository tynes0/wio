# Reflection ve tür özellikleri

Reflection tür ve bildirimleri betimler. Trait derleme zamanı bilgisini veya
kısıtını ifade eder. İkisi de çalışma zamanında string ile çağrı yönlendirme
veya görünürlük/lifetime kurallarını atlama izni değildir.

```wio
use std::reflect;

component Position {
    public x: f64;
    public y: f64;
}

fn Entry() -> i32 {
    let name = std::reflect::TypeName<Position>();
    let fields = std::reflect::FieldCount<Position>();
    return fields == 2usize ? 0 : 1;
}
```

## Tür betimleyicileri

Mevcut reflect modülü tür adı/kategorisi, boyut/hizalama, alan ve metot
açıklamaları, tabanlar, generic parametre/argümanlar ve attribute verisi sunar.
Alan/metot betimleyicileri erişim bilgisini korur. Private alanı listeleyen
betimleyici kendiliğinden ona yazılabilir referans değildir. Davranış hattı
metadata'sı seçilmiş işlemci/aşama/hook'u anlatır; keyfi compile-time işlemciyi
runtime'da çalıştırma çağrısı değildir.

## Enum ve flagset

Reflection bildirilen durum adlarını, indislerini, değerlerini ve alttaki
tamsayı türünü sunar. Enum'un tamsayı karşılığı gerektiğinde gerçek dönüşüm
API'sini kullanın; bildirim sırası ile sayısal değer farklı olabilir. Flagset
bitler taşır; Has/With/Without/Toggle gibi işlemler kendi tür sözleşmesini izler.
Bilinmeyen değer ve boş/birleşik bayraklarda tahminî dizi indisi değil, ilgili
kurallar kullanılır.

## Kullanıcı trait'leri

Mevcut model; boş generic interface'i kullanıcı trait'i, somut türe uygulamasını
ve kısıtlanan bildirime `[Apply(...)]` ekini destekler. Yerleşik tamsayı/sayısal/
tür-kategori trait'leri ayrıca derleyicinin gerçeklerini kullanır. Kullanıcının
trait iddiası primitive boyutunu veya gösterimini değiştiremez. Somut bildirimler
ve parametreler için `traits`, `meta`, `attribute` envanterlerine bakın.

## Export edilen metadata *

Modüller arası sabit betimleyici kimliği, tam SDK erişicileri ve iç içe generic/
export/reflection birleşimleri SDK/ürün kapanışının parçasıdır. Capability
denetimi desteklenmeyen erişimi reddetmelidir; ürün sürümünden tahmin edilemez,
unload/reload sonrasında eski descriptor kullanılamaz.
