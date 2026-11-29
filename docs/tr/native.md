# C ve C++ entegrasyonu

Native bildirim var olan yabancı API'yi tarif eder; Wio gövdesi uygulamaz.
Header etkinleştirme derleme bağlamını, CppName yabancı bildirimin kimliğini,
Wio imzası denetlenen sınırı belirtir.

```wio
using cpp::header("metrics.h");

[Native, CppName("metrics::Add")]
fn Add(left: i32, right: i32) -> i32;
```

Proje header'ı ve sembolü tanımlayan kaynak/kütüphaneyi sağlamalıdır. Wio
analizinin geçmesi C++ template'in örneklendiğini veya linker'ın sembolü bulduğunu
kanıtlamaz. Bu hatalar açık build aşamasında görülür.

## Değerler ve native POD

Desteklenen POD benzeri struct, `[Native, CppName(...)] component` ve eşleşen
alanlarla bağlanır. Boyut, hizalama, alan konumları ve somut generic template
argümanları uyuşmalıdır. Gizli değişmez, karmaşık sahiplik veya virtual çağrı
taşıyan küçük C++ sınıfı kendiliğinden POD component olmaz. İçeriği değer olarak
kopyalanmaması gereken kaynakta opaque handle ve açık edinme/bırakma sözleşmesi kullanın.

## Referans ve extension

```wio
using cpp::header("record.h");

[Native, CppName("native::Record")]
component Record {
    public value: i32;
}

extension RecordOperations for Record {
    [Native, CppName("native::Inspect")]
    public view fn Inspect() -> i32;

    [Native, CppName("native::Reset")]
    public ref fn Reset();
}
```

C++ header uyumlu Record, Inspect ve Reset bildirimlerini sağlamalıdır.
Örtük ilk argüman alıcıdır: view önce `const T&`, sonra `const T*`; ref önce
`T&`, sonra `T*` dener. İkisi de geçerliyse referans biçimi kazanır. Alıcı değer
kopyası olarak geçirilmez. Doğrudan native extension, bildirim düzeyinde native
component ister; sıradan component Wio gövdeli adapter kullanır.

Yazılabilir C++ referansını uyumlu Wio ref; const referansı desteklendiğinde
salt okunur view ile eşleyin. Gerçek alias ilişkisi ve lifetime korunmalıdır.
POD referansı alan serbest C++ fonksiyon extension olabilir; C++ üyesi olması gerekmez.

## Callback ve exception

Native ayrıcalıklı süreç içi koddur; sandbox değildir. Kanonik wire değerleri
açık tag, sahiplik bayrağı, owner işlemi ve somut tür kimliği taşır. Çıktı slotunu
yeniden kullanmadan sahip sonucu bırakın. Nitelikli senkron dönüş borrow'ları
uyumlu canlı caller hücresine eşlenmelidir; opaque içine sığması keyfi pointer'ı
doğrulamaz. Async borrow kaçışı reddedilir. Yakalanmış hatada mutation copy-back
alias ilişkisini korur, transaction rollback değildir. Desteklenen biçimler
ayrıntılı [ABI sözleşmesindedir](../WIO_NATIVE_ABI.md).

Callback thunk, userdata, retained callable sahipliği ve thread giriş kuralları
isteyebilir. Çağrı sonrasında tutulup tutulmadığını ve hangi thread'in
çağırabileceğini bildirin. Exception uyumsuz C ABI sınırını aşamaz. Dönüşüm,
kayıt veya yürütme hata verse de kaynak/callback tam bir kez bırakılmalıdır.

## VM köprüsü

VM Wio gövdelerini bytecode olarak yürütür, native kodu kayıtlı adapter üzerinden
çağırır. Keyfi C++ adresini tahmin edilen imzayla yorumlamaz. Template örneklemeleri
ve layout metadata'sı native sözleşme değişince derleme ister. Cache köprü reuse'u
native bağımlılık, runtime/generator kimliği, hedef/toolchain ve flag'leri doğrular.

## V1 kapanışı *

Tam platform/SDK tür uyumluluğu, desteklenen tüm callback/kaynak sınırları ve
gerçek proje kabulü doğrulama işi olarak sürer. Desteklenmeyen biçim açıkça
reddedilmelidir; fallback sahipliği sessizce değiştiremez veya VM'de başka dil uygulayamaz.
