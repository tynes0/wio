# Attribute ve işlemciler

Attribute, bildirime tür denetimli metadata veya denetimli derleme zamanı
davranışı ekler. Kanonik ekleme `[Attribute]` biçimidir; gruplu veya üst üste
yazılabilir. `[Native]`/`[native]` ve `CppName`/`cpp::name` gibi yerleşik takma
adlar belgelenmiş sözleşmeye gider; kullanıcı isimleri harf duyarsız hâle gelmez.

Standart kütüphane, proje şablonları ve iki binding üreticisi de köşeli
parantez kullanır. Attribute’ları bildirimin üstüne yazın. Kapsam içindeki
header’lar için `using cpp::header(...);` kullanmaya devam edin. Derleyici
eski projelerdeki `@Name` ve sonda kullanılan `with` biçimlerini hâlâ okur.
`use @CppHeader("engine.h");` yerine aşağıdaki header satırını kullanın.
`fn Count() -> u64 with native;` için `[Native]` ifadesini
`fn Count() -> u64;` satırının üstüne taşıyın. Gruplarken sırayı koruyun.

```wio
using cpp::header("engine.h");

[Native, CppName("engine::FrameCount")]
fn FrameCount() -> u64;
```

## Attribute bildirmek

Attribute bildirimi parametre, hedef ve retention belirtir. Politikalar tekrar,
kalıtım, gereksinim, çakışma, özel grup, birlikte kullanılabilirlik ve işlemci
sırasını sınırlar. Native/export dahil derleyicinin tanıdığı tüm mevcut bildirimler
`Std::Attribute` içindedir. İşlemci interface'i uygulanan sözleşmedir; derleyici
içine keyfi müdahale izni değildir.

## Davranış aşamaları

Pre işlemci hedef gövdeden önce çalışır ve desteklenen korumayı yapabilir. Post
işlemci desteklenen sonucu gözler veya dönüştürür. Finally işlemci çağrının
tamamlanma yolunu kapsar. Around işlemci kısıtlı senkron proceed işlemini sarar.
Proceed dışarı kaçamaz veya keyfi sayıda çağrılamaz. Async around bilerek
reddedilir; async pre/post/finally desteklenen askıya alma/temizlik sözleşmesini izler.

Canlılık koruması, payload döndürmeyen callback öncesi native eşi denetleyebilir:

```wio
use Std::Attribute as attr;

interface Alive {
    fn IsAlive() -> bool;
}

[From(attr::PreProcessor)]
object AliveGuard {
    public fn Before(receiver: view Alive) -> bool {
        return receiver.IsAlive();
    }
}

[attribute::Processor(AliveGuard)]
attribute CallbackMethod() for method;
```

`[CallbackMethod]`, Alive uygulayan nesnenin uyumlu metoduna eklenir. False
koruma desteklenen unit gövdeyi atlar; her türlü dönüş imzasına hayali değer
üretmez veya yok edilmiş native eşi canlı yapmaz.

## Birleştirme ve türetme

Birleştirme mevcut attribute sözleşmelerini hedef ve çakışma kuralları içinde
toplar. Native ve Export sırf ikisi de attribute diye serbestçe birleştirilemez.
Denetimli türetme sınırlı desteklenen üyeler üretir; keyfi token/AST yazımı
değildir. Retention, reflection'a hangi bilginin ulaştığını belirler; yalnızca
derleme zamanı davranışı kendiliğinden runtime metadata olmaz.

## V1 geçişi *

Eski `@...` ve postfix eklerin kaldırılması, tüm kaynakların geçişi ve son
işlemci/SDK uygunluğu sürmektedir. Yeni dokümanlar şimdiden köşeli parantez
kullanır. `using cpp::header(...)` desteklenmeye devam eder.

## Türlü bildirimler ve argümanlar

```wio
attribute Route(method: string, path: string = "/")
    for fn retain runtime repeatable;

[Route(path: "/health", method: "GET")]
fn Health() {
}
```

Konumsal argümanlar adlı argümanlardan önce gelebilir, sonra gelemez. Adlı
argümanlar bildirim sırasına normalleştirilir; atlanan son varsayılanlar etkin
metadata'ya girer. String ve Unicode text parametreleri ayrıdır. Desteklenen
sabitler katlanır; keyfi runtime çağrıları veya yapısal attribute içinde `1 + 2`
genel bir ifade dili olarak desteklenmez. Derleyicinin bildiği yapısal attribute'lar
belgelenen sembol/tür biçimlerini de alır. Std bildirimleri kamusal sözleşmedir;
normal kullanıcı-attribute ayrıştırıcısının bütün özel derleyici kurallarını
uyguladığı anlamına gelmez.

## Politika sözlüğü

| Sözleşme | Anlam |
| --- | --- |
| `Targets`, `for ...` | Geçerli bildirim türleri; yanlış hedef hatadır |
| `Source`, `Compile`, `Runtime`, `retain ...` | Saklama sınırı; çalıştırma evresi değildir |
| `Repeatable`, `repeatable` | Diğer kurallara bağlı olarak tekrar uygulama |
| `Inherited`, `Scoped` | Desteklenen yerde denetimli kalıtım veya sözcüksel etkinleştirme |
| `Requires`, `RequiresAny` | Tüm eşlikçileri veya en az birini zorunlu kılar |
| `Conflicts`, `OnlyWith` | Listelenen eşlikçileri yasaklar veya izin verilenleri sınırlar |
| `Exclusive`, `Cardinality` | Dışlayıcı grup ve en az/en fazla tekrar sayısı |
| `Before`, `After` | İşlemci sırası; döngü hatadır |
| `Implies` | Etkin attribute kümesini genişletir; birleşim döngüsü hatadır |
| `Processor`, `DeriveMember` | İşlemciyi bağlar veya denetimli üretilen metodu açar |

Doğrulama yalnızca doğrudan yazılanlara değil genişletilmiş etkin kümeye uygulanır.
Birleştirme Native/Export çakışmasını, hedef sınırını, zorunlu eşlikçiyi veya
tekrar kuralını atlayamaz.

## Derleyicinin desteklediği attribute'lar

| Attribute | Amaç ve önemli sınır |
| --- | --- |
| `ReadOnly` | Dışarıdan salt okunur üye; erişilen tüm nesnelerde derin değişmezlik değildir |
| `Default` | Bildirime özel varsayılan erişim; std'de açık erişim kullanılır |
| `GenerateCtors`, `NoDefaultCtor` | Eksik standart constructor'ları ister veya örtük üretimi kapatır |
| `From`, `Final` | Taban/interface ilişkileri ve final bildirim/metot kısıtları |
| `Trust` | Açık güvenilen tür erişimi; keyfi bellek güvenliği atlama yetkisi değildir |
| `Type` | Enum/flagset alt tamsayı gösterimi |
| `Native`, `CppHeader`, `CppName` | Native eşleme, header ve yabancı sembol kimliği |
| `NativeCallback` | Callback ömrü `call`/`retained`, thread bağlılığı `caller`/`any` |
| `NativeConsume` | Çağrıya ait sahiplik hakkını aktarır; ham opaque/ref/view/callback tüketimi değildir |
| `Instantiate`, `Specialize`, `Apply` | Somut ABI satırları, özelleştirme örüntüleri ve generic kısıtlar |
| `Export`, `Command`, `Event` | Host export ve command/event kaydı; Command/Event Export ister, birbirleriyle çakışır |
| `ModuleApiVersion`, `ModuleLoad`, `ModuleUpdate`, `ModuleUnload` | Denetimli imzalı modül sözleşmesi ve yaşam döngüsü |
| `ModuleSaveState`, `ModuleRestoreState` | Açık durum aktarımı; otomatik heap serileştirme değildir |
| `Start`, `Update`, `Close` | Birbiriyle denetlenen application yaşam döngüsü rolleri |
| `Fixed`, `Main`, `Worker` | Sabit adım frekansı ve handler bağlılığı; Main/Worker çakışır |

[Std referansı](stdlib.md), `Std::Attribute` içindeki her bildirim, parametre,
varsayılan, hedef ve politikayı içerir. Belgelenen built-in takma adlar kabul
edilir; kullanıcı adları normal büyük/küçük harf duyarlı kimliğini korur.

## İşlemci çalıştırma sınırları

`Validator<T>.Validate() -> bool` derleme zamanında hesaplanmalıdır; isteğe bağlı
`Diagnostic() -> string` sabit ret mesajı verir. Pre hook `any` veya uyumlu
`view T` alıcı alabilir. Boolean pre guard yalnızca unit döndüren hedefi atlar.
Post başarılı sonucu tam türüyle gözlemler; finally `succeeded: bool` alabilir
ve tamamlanma yollarında bir kez çalışır. Giriş evreleri çözülmüş sırayı izler;
çıkış evreleri ters sırada çözülür.

Denetimli derive yalnız metot üretir: ilk işlemci parametresi gizli hedef
alıcıdır; kalanlar ve dönüş, açılan metodun imzasıdır. Alan ekleyemez, yerleşimi
değiştiremez, constructor enjekte edemez, I/O yapamaz veya keyfi AST yazamaz.
Her çağrının kendi işlemci örneği vardır. Around proceed yetkisi çağrıya bağlıdır,
kaçamaz ve en fazla bir kez çağrılır. Async pre/post/finally coroutine içinde
kendi executor'ında çalışır; çağıran thread'i örtük bekletmez.
