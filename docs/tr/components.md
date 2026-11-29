# Component ve değer semantiği

Component nominal bir değer türüdür. Object kimliği yerine alanlarını kendi
depolamasında taşır. Yerel component stack üzerinde; component alanı ise onu
içeren değerin/nesnenin içinde bulunabilir. Component olması her örneğin ayrı
bir stack tahsisi olduğu anlamına gelmez.

```wio
component Point {
    public x: f64;
    public y: f64;
}

fn Entry() -> i32 {
    let original = Point(2.0, 3.0);
    mut copy = original;
    copy.x = 9.0;
    return original.x == 2.0 ? 0 : 1;
}
```

## Component kopyalamak

Sahip olunan değer kopyasının component depolaması bağımsızdır. `copy.x`
değişince `original.x` değişmemelidir. İç içe component/koleksiyon değerleri kendi
değer sözleşmesini izler. Object alanı ise aynı nesneye yönetilen handle taşımaya
devam eder; nesnenin otomatik derin kopyası oluşturulmaz. Açık `ref` veya `view`
ödünç erişimdir ve kaynak depolamayı gösterebilir.

## Oluşturma ve temizlik

Alan varsayılanları ve constructor başlangıç durumunu kurar. Erken dönüş ve
başarısız oluşturma dahil gerekli temizlik değerin yaşam süresini izler. Native
kaynağa sahip component açık sahiplik sözleşmesi ister. Basit native POD ile
kaynak sahibi tür, ikisi de küçük yerleşimli diye eşdeğer değildir.

## Extension ile davranış

Component işlemlerini üye çağrısı gibi sunmak için [extension](extensions.md)
kullanın. `view` işlem alıcıyı okur; `ref` işlem değiştirebilir. Extension,
component'e object başlığı, heap kimliği veya sanal tablo eklemez. Açık alıcılı
haricî çağrılabilir işleve indirgenir.

Operatör/yaşam döngüsü bildirimleri özel üye sözleşmeleridir. Version gibi
mevcut std değerleri component içinde karşılaştırma operatörü bildirir. Buradan
her component'e keyfi object metodu veya virtual kimlik eklendiğini çıkarmayın.

## Native component

`[Native, CppName(...)]` desteklenen C++ POD benzeri yerleşimi bağlayabilir. Boyut,
hizalama, alan türleri ve somut generic argümanlar uyuşmalıdır. C++ referans
parametresi uyumlu native extension ile sunulabilir; adapter alias ve lifetime
kurallarını korumalıdır. Gizli değişmezleri olan C++ sınıfını component saymadan
[native entegrasyon](native.md) bölümünü okuyun.
