# Fonksiyonlar ve çağrılabilir değerler

Fonksiyon `fn`, türü yazılmış parametreler ve isteğe bağlı dönüş oku ile bildirilir.
Okun bulunmaması rastgele tür çıkarımı değil, dönüş payload'ı bulunmaması demektir.
Argüman ve dönüş ifadeleri bildirilen sözleşmeyi sağlamalıdır.

```wio
fn Twice(value: i32) -> i32 {
    return value * 2;
}

fn Apply(value: i32, transform: fn(i32) -> i32) -> i32 {
    return transform(value);
}

fn Entry() -> i32 {
    let answer = Apply(21, Twice);
    return answer == 42 ? 0 : 1;
}
```

## Overload ve varsayılan parametreler

Overload seçimi argüman türleri, generic argümanlar ve beklenen çağrı sözleşmesiyle
yapılır. Varsayılan parametre eksik argümanı sağlar; belirsiz overload'a izin
vermez. Anlamsal analiz seçilen çağrılabilir değeri ve özelleştirmeyi WIR backend'e
ulaşmadan sabitler. Backend, üretilen C++ ayrıntılarına bakıp farklı overload seçemez.

## Metot ve extension

Object metodunun object alıcısı vardır. Component davranışı salt okunur veya
değiştirilebilir alıcısı açıkça belirtilen [extension](extensions.md) ile sağlanır.
`self`, genel değişken değil etkin alıcıdır. Ödünç alıcıyı döndürmek uyumlu yaşam
süresi ister; component değeri döndürmek sessizce referans sızdırmak değil, değeri
döndürmektir.

## Lambda ve capture

Lambda/fonksiyon değerleri çağrı imzası taşır. Object'e sahip capture kimliği
korur; ödünç capture hedefinden uzun yaşayamaz. Kaçan callback açık sahiplik ve
lifetime sözleşmesi ister. Stack referansı yakalayıp callback'i native kodda
saklamak, function-pointer dönüşümüyle güvenli hâle gelmez. Desteklenmeyen
capture/ABI birleşimi açıkça reddedilmelidir.

## Native callback

C uyumlu callback ABI'si yönetilen callable değerinden farklı olabilir. Native
köprü thunk ve API destekliyorsa bağlam için userdata gerektirir. Callback'in
çağrılabileceği süre boyunca callable'ı canlı tutun; bırakmadan kaydı kaldırın
ve yabancı thread giriş kurallarına uyun. İki yön [native entegrasyon](native.md)
ve [SDK](sdk.md) bölümlerinde açıklanır. Kitin tam kapsamı `*` olarak sürer.

## Hatalar ve asenkron işlemler

`Function!(...)` ve `Function?(...)`, overload adı değil denetimli çağrı
belirteçleridir. `async fn` asenkron iş üretir; sonucunu tüketmek ile başlatmak
ayrı işlemlerdir. Her çağrının blokladığını veya payload'ı otomatik açtığını
varsaymak yerine [hatalar](errors.md) ve [asenkron](async.md) bölümlerini okuyun.
