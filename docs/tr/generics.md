# Generic türler ve özelleştirme

Generic bildirim, somut tür veya fonksiyon ailesini tarif eder. Tür parametresi
çalışma zamanı `any` değeri değildir; derleyici işlemleri somut örneklemede çözer.
Const-generic argümanlar tür kimliğinin parçasıdır.

```wio
component Slot<T> {
    public value: T;
}

fn Identity<T>(value: T) -> T {
    return value;
}

fn Entry() -> i32 {
    let item = Slot<i32>(Identity<i32>(42));
    return item.value == 42 ? 0 : 1;
}
```

## Çıkarım ve varsayılanlar

Bildirim destekliyorsa argüman türleri generic parametreleri belirleyebilir.
Çözülemeyen parametrelerde açık argüman belirsizliği kaldırır. Varsayılan tür
argümanı, argüman yazılmadığında kullanılır; tüm somut örneklemeleri aynı tür
yapmaz. Dizi boyutları ve diğer const parametreler çalışma zamanı değişkeni
değil, geçerli derleme zamanı değeri olmalıdır.

## Açık özelleştirme

`[Specialize(...)]` somut özelleştirmeyi seçer. Backend'e yapıştırılan C++ metni
değildir; ilgisiz varsayılan gövde sessizce onun yerine üretilemez. Böyle
bildirilmişse özelleştirmenin kendi üyeleri ve bellek yerleşimi vardır. Mevcut
testler `ArgumentConverter<T>` ana bildirimi ile i32 özelleştirmesini kapsar.
Varsayımsal static çağrı yerine somut türün constructor ve metotlarını kullanın.

## Constraint ve trait

Constraint, generic'in istediği işlem ve tür ilişkilerini anlatır. Kullanıcı
tanımlı trait özelleştirmesi ile i32 genişliği gibi derleyici bilgileri farklıdır.
[Reflection ve trait](reflection.md) bölümüne bakın. Constraint yerine çalışma
zamanında tür adı string'lerini karşılaştırmayın.

## Native template ve export

Native generic component, desteklenen somut C++ template yerleşimini bağlar;
açık template genel bir çalışma zamanı ABI'si değildir. Köprüden geçen her
somut örnekleme uyumlu metadata ve adapter ister. Desteklenmeyen biçim açıkça
reddedilir. Generic SDK export kapsamının ve uyumluluk doğrulamasının tamamlanması
`*` olarak sürer; Wio generic desteği her C++ template'in DLL sınırını geçtiği anlamına gelmez.
