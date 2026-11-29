# Interface ve çağrı yönlendirme

Interface çağrılabilir davranışı tarif eder. Object bu ilişkiyi `[From(...)]`
ile bildirir; metot adlarının benzemesi nominal interface uygulaması yaratmaz.
Interface üzerinden çağrı nesnenin uygulamasına yönlendirilir.

```wio
interface Reader {
    fn Read() -> i32;
}

[From(Reader)]
object FixedReader {
    public fn Read() -> i32 {
        return 42;
    }
}

fn Entry() -> i32 {
    let concrete = FixedReader();
    let reader: Reader = concrete fit Reader;
    return reader.Read() == 42 ? 0 : 1;
}
```

## İmza uyumu

Parametre, dönüş, generic ve async sözleşmesi bildirilen davranışla uyuşmalıdır.
Aynı adlı fakat farklı imzalı overload yerine geçmez. Generic interface,
çağrı kimlikleri üretilmeden somut argümanlarla özelleştirilir. Async metot,
tamamlanması serbest async fonksiyonla aynı sahiplik ve hata kurallarını izleyen iş döndürür.

## Kimlik ve yaşam süresi

Interface handle aynı yönetilen nesneyi gösterir. Yalnızca interface metotlarının
ve alanlarının kesilmiş kopyası değildir. Somut nesneye geri dönüş izin verilen
dinamik dönüşüm ister; geçersiz dönüşüm ilgisiz yeni örnek yaratamaz. Ödünç
interface görünümleri yaşam süresi ve salt okunurluk kısıtlarına tabidir.

## Native sınır

Backend C++ diye Wio interface bir C++ sanal tablo ABI'si değildir. Native köprü
veya SDK açık bir gösterim ve adapter sağlar. Desteklenmeyen interface export/
callback biçimi reddedilmelidir. Kitin tam kapsamı `*` olarak sürer; genel DLL
API'sine interface koymadan somut desteklenen tür envanterini kontrol edin.
