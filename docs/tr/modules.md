# Import ve realm yapıları

Import kaynağı bulur; realm bildirimleri adlandırır. Bunlar ilişkili fakat farklı
işlerdir. Bir dosya iç içe realm bildirebilir; modül dosyasının adı tüm genel
isimlerin aynı adlı realm altında olmasını gerektirmez.

```wio
use std::console as console;
use std::result;

realm example {
    fn Answer() -> i32 {
        return 42;
    }
}

fn Entry() -> i32 {
    console::PrintLine!(example::Answer());
    return 0;
}
```

## Projede çözümleme

Doğrudan düzenlenebilir [kaynak paketleri](source-packages.md), 0.20.31 ile
manifestin belirlediği facade ve import köklerini kullanır. Realm adlandırması
ve sonraki binary/SDK dağıtımı ayrı konulardır; mevcut sınırlar paket rehberindedir.

Proje import'ları manifest ve modül kökü ayarlarını kullanır. Tek dosya kontrolü
açık import/include kökleri isteyebilir; içe aktarılan kütüphane kaynağı
yürütülebilir entry olmak zorunda değildir. Her kütüphane dosyasına geçici Entry
uydurmak yerine proje için manifest-aware kontrol kullanın.

Tekrarlanan import, global başlatmayı veya native kaynak edinimini tekrarlama
izni değildir. Global değerlerin yan etkisi varsa modül başlatma sırası gözlemlenir;
bildirimleri dosyalar arasında taşımak her zaman yalnızca biçimsel değişiklik değildir.

## Kapsamlı native etkinleştirme

`using cpp::header("binding.h");` sözcüksel kapsamındaki bildirimler için header
etkinleştirir. Tüm C++ bildirimlerini Wio'ya aktarmaz. Her bağlama yine Wio türü,
imzası ve native kimliğini bildirir. Kapsamlı header etkinleştirme her bildirime
aynı attribute'u tekrar yazmayı önler.

## Export ve dağıtım

Export edilen Wio API'sinin modül metadata'sı, ABI/capability gereksinimleri ve
lifetime kuralları vardır. Düz C++ sembolü kendiliğinden Wio modül export'u
olmaz. Shared ve static paketleme aynı Wio anlamını farklı wrapper/link girdileriyle
sunabilir. Tam SDK/modül uyumluluğu ve reload kabulü `*` olarak sürer;
[SDK](sdk.md) ve [projeler](projects.md) bölümlerine bakın.
