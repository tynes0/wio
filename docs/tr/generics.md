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

```wio
fn TwiceInteger<T>(value: T) -> T where T: std::traits::IsInteger {
    return value + value;
}
```

`where T: TraitA + TraitB`, T için iki koşulu da ister. `[Apply(...)]` satırının
sabit konumları birlikte sağlanmalıdır; birden fazla Apply satırı alternatiflerdir.
Kısıt denetiminden önce çıkarım/varsayılan aday bağlamayı tamamlar. Reddedilen
aday overload sıralamasına katılmaz. Bilinmeyen veya tekrarlanan generic parametre
adı hatadır. Generic argümanlar değişmezdir: Derived'ın Base olması
`Container<Derived>` türünü `Container<Base>` yapmaz.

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

## Varsayılanlar, const parametreler ve pack

Sabit tür parametreleri `<T = i32, U = T>` gibi varsayılan alabilir. Varsayılan
önceki parametreye başvurabilir, sonrakine başvuramaz. Açık argümanlar soldan
bağlanır; imzadan çıkarım yapılabilenler doldurulur; kalanlar varsayılanla
tamamlanır. İlk varsayılanlı sabit parametreden sonraki sabit parametreler de
varsayılan ister. Sondaki pack varsayılan alamaz.

```wio
component FixedBuffer<T, const N: usize = 4> {
    public values: [T; N];
}

fn Label<const Value: string = "unnamed">() -> string {
    return Value;
}

fn Count<Args...>(args: Args...) -> usize {
    return args.size;
}

type First<Ts...> = Ts[0usize];

component Values<Args...> {
    public pack data: Args...;
}
```

Integer, string ve text const parametreler uyumlu derleme zamanı değeri alır.
Kimlik, yer değiştirme, varsayılan ve özelleştirmeye katılırlar. Yalnızca integer
array boyutu olabilir. String/text const kimliği değişmezdir; runtime metin
dönüşümü örneklemeleri birleştirmez. Native string/text const-template aktarımı
taşınabilir ABI tanımlanana kadar reddedilir.

Bildirimde en fazla bir ve en sonda tür pack'i bulunur. Fonksiyonun değer pack'i
de sondadır. `callee(args...)` son argüman konumunda genişletir. Sabit indeksleme,
`.array`, `.size` ve `ToStaticArray<T>()` sözleşmeleri [yerleşik üyeler](builtins.md)
bölümündedir. Saklanan pack alanları desteklenen indeksli yazmalara izin verir;
ham değer pack'i salt okunurdur, `Push` metotlu array değildir. Sabit indeks
sınır dışındaysa derleme hatasıdır. Pack fonksiyonları `when`/`else` kabul etmez.
Daha zengin derleme zamanı pack dönüşümleri gelecek çalışmadır.

Desteklenen kısıtlar için ana generic üzerinde `[Apply(...)]` kullanılır. Native
ve export pack fonksiyonları sonlu ABI üretimi için somut `[Instantiate(...)]`
satırları kullanır; export pack'te en az biri zorunludur. Generic object metotları
desteklenir; generic interface generic interface-metot desteği demek değildir.

## Özelleştirme sırası

Tam özelleştirme kısmi olandan üstündür. Yapısal olarak daha özel kısmi örüntü
kazanır; eşit veya karşılaştırılamayan eşleşmeler kaynak sırasına göre seçilmez,
belirsizlik hatasıdır. Ana bildirim aynı birleşik kapsamda önceden görünmelidir.
Özelleştirme kendi alan ve constructor'larını tanımlayabilir; native component
için uyumsuz yeni C++ alias-template yerleşimi üretmez. Wio'da genel static
object/component metot çağrı yüzeyi yoktur: C++'tan
`ArgumentConverter<T>::Convert(...)` kopyalamak yerine örnek veya serbest fonksiyon kullanın.

## Özelleştirmeyi adım adım okumak

Ana `ArgumentConverter<T>` normal alan/constructor/method'larına sahiptir.
Aynı birleşik kapsamda ana bildirimden sonra `[Specialize(i32)] object
ArgumentConverter` yazarak i32 örneklemesinin uygulamasını değiştirin.
`ArgumentConverter<i32>(value)` oluşturup instance method'unu çağırın.
Özelleştirme sabitlenmiş T'yi tekrar bildirmez; farklı bildirilen alan yerleşimi
olabilir. Diğer T değerleri ana bildirimi kullanır. Bildirilmeyen ana tür,
tekrarlı tam özelleştirme veya karşılaştırılamayan kısmi eşleşmeler hatadır.

| Generic özellik | Çağrı yerinde denetlenecek kural |
| --- | --- |
| Beklenen türle kurulum | Eksik argüman gerçek beklenen somut türden çıkarılabilmeli |
| Varsayılan tür parametresi | Açık argüman ve desteklenen çıkarımdan sonra bildirim sırasıyla uygulanır |
| Const parametre | Kimliğe katılır; her instance'a sessizce saklanan runtime alan değildir |
| String/text const | Ayrı türlerdir; runtime dönüşümü kimliklerini birleştirmez |
| Type pack | Sonda bir pack; derleme zamanı size/index veya sonda expansion kullanılır |
| Kullanıcı trait'i | Açık nominal iddia/uygulama; şekil tahmini değil |
| Apply satırları | Bir satırın koşulları birlikte; birden çok satır alternatif |
| where A + B | İki koşul da gerekir; overload tercihi değildir |
| Native/export instantiate | Somut ABI üretimi; sınırsız dynamic template çalıştırma değildir |

Parametre ve dönüşler için [trait/reflection kullanımına](reflection.md) ve
kaynakla eşleşen meta/traits/tuple API kayıtlarına bakın. Generic tanısı somut
özelleştirme ve başarısız koşulu göstermelidir; ilgisiz runtime değeri istenen
kaynak adına cast ederek düzeltmeye çalışmayın.
