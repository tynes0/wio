# Fonksiyonlar ve çağrılabilir değerler

Fonksiyon `fn`, türü yazılmış parametreler ve isteğe bağlı dönüş oku ile bildirilir.
Okun bulunmaması rastgele tür çıkarımı değil, dönüş payload'ı bulunmaması demektir.
Argüman ve dönüş ifadeleri bildirilen sözleşmeyi sağlamalıdır.

Global/realm fonksiyonlarının ve metotların imzaları ile alan türleri, aynı
birleştirilmiş import kümesinde daha sonra bildirilen nominal türleri kullanabilir.
Frontend önce sabit isimleri toplar; tür başlıklarını, alias/default'ları ve
çağrı imzalarını çözümler, ardından yerleşim/sözleşme ve gövdeleri denetler. Bu,
yerel değişkenleri bildirim öncesinde görünür yapmaz; açık generic özelleştirme
için ana bildirimin daha önce bulunması kuralını da kaldırmaz.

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

```wio
let add = (left: i32, right: i32) -> i32 => left + right;
let twice: fn(i32) -> i32 = (value) => value * 2;
```

Beklenen fonksiyon türü lambda parametre türünü sağlayabilir; yoksa açık yazın.
Capture varsayılanı oluşturma anındaki değerlerdir: primitive/component anlık
kopyası, paylaşılan object handle ve sahip olmayan ref/view borrow. Capture
kopyaları lambda içinde değişebilir. Self kullanan metot lambda'sı object'i
tutar; yanında yakalanan keyfi stack borrow'larını sahiplenmez.

Lambda/fonksiyon değerleri çağrı imzası taşır. Object'e sahip capture kimliği
korur; ödünç capture hedefinden uzun yaşayamaz. Kaçan callback açık sahiplik ve
lifetime sözleşmesi ister. Stack referansı yakalayıp callback'i native kodda
saklamak, function-pointer dönüşümüyle güvenli hâle gelmez. Desteklenmeyen
capture/ABI birleşimi açıkça reddedilmelidir.

Yerel borrow taşıdığı bilinen callback, sahibinin fonksiyonundan döndürülemez
ve global/dış sözcüksel kapsamda saklanamaz. Tanı yerel sahibin adını verir;
sahipli değer yakalamayı veya callback'i sahibinin kapsamında çağırmayı önerir.
Callback alias'ları ve koşullu atamalar bilinen borrow'u gizlemez. Sahipli
capture döndürmek, ref capture döndürmekten farklıdır:

```wio
fn MakeReader() -> fn() -> string {
    let value = "owned snapshot";
    return () => value;
}

fn Entry() -> i32 {
    return MakeReader()() == "owned snapshot" ? 0 : 1;
}
```

Kaçış denetimi fonksiyon içidir; genel bir borrow checker değildir. Callback'i
keyfi/native koda geçirmek o kodun callback'i saklamayacağını kanıtlamaz.
Çağıranın borrow ettiği storage canlı kalmalıdır; gizli heap/container alias'ları
ve tam lifetime çıkarımı `*` kapsamındadır. [Sahiplik](memory.md) bölümüne bakın.
Hiçbir capture ödünç yerel değerin ömrünü uzatmaz.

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

## Entry ve dönüş kapsamı

Executable, Wio gövdeli tek bir üst düzey `Entry` kullanır. Dönüş `i32` veya
atlanmış/void olabilir; isteğe bağlı tek parametre `args: string[]` biçimindedir.
Entry varsayılan parametre alamaz. Async Entry kaynakta aynı dönüş sözleşmesini
korur; executable sınırı tamamlanmayı bekler. Library hedefi Entry istemez.
Void olmayan fonksiyon her erişilebilir yolda uyumlu değer döndürmelidir.

```wio
fn Entry(args: string[]) -> i32 {
    return args.Count() >= 0usize ? 0 : 1;
}
```

## Nesneye bağlı metotlar

Bir örnek metodu, alıcısını tekrar vermeden callable olarak saklanabilir.
Callable nesneyi hayatta tutar, kimliğini ve dispatch slot'unu korur; ilk yerel
handle'dan daha uzun yaşayabilir. Bildirilen callable türü overload seçimini
belirler; generic owner metotlarında somut argüman/dönüş türleri korunur.
Callable kopyaları, son sahip callable bırakılana kadar aynı alıcıyı tutar.

```wio
object Counter {
    public value: i32;
    public fn Read() -> i32 { return self.value; }
}

fn Entry() -> i32 {
    let counter = Counter();
    counter.value = 42;
    let read: fn() -> i32 = counter.Read;
    return read() == 42 ? 0 : 1;
}
```

## Varsayılanlar ve guard

Varsayılanlar sabit parametre listesinin sonundadır. Wio gövdeleri, constructor
ve native bildirimler destekler; sabit önekten sonra pack gelebilir fakat pack
varsayılan alamaz. Varsayılanlar belirsiz overload argüman sayısı üretemez.
Seçim tam primitive eşleşmesi, uyumlu sayısal dönüşüm ve güvenli referans
uyumluluğunu ayırır.

```wio
fn BoundedAdd(left: i32, right: i32 = 1) -> i32
    when (left < 100) else 100 {
    return left + right;
}
```

Guard gövdeden önce çalışır; başarısızsa fallback döner. Void olmayan guard'lı
fonksiyon uyumlu `else` ifadesi ister. Void fonksiyon fallback olmadan erken
dönebilir. Generic pack fonksiyonları bu guard'ları reddeder.

Desteklenen operator overload'ları metinsel dönüşüm değil türlü bildirimdir.
Dönüş/değişiklik kurallarını sağlamalıdır. Conversion operator, constructor ve
normal metot farklıdır; C++ örtük dönüşümlerini varsaymayın.
