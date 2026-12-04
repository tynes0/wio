# Attribute işlemcisi ve birleşimi yazmak

Attribute metadata, mevcut sözleşmelerin birleşimi veya denetlenen davranış
işlemcisi olabilir. İşi yapan en küçük sözleşmeyi seçin. Aşağıdaki bütün
eklemeler köşeli parantez kullanır; `using cpp::header(...)` ayrı kapsamlı
import mekanizmasıdır. Politikalar için [attribute kurallarına](attributes.md) bakın.

## Yeniden kullanılabilir metadata birleştirmek

```wio
use std::reflect as reflect;

attribute Entity(name: string, version: i32 = 1)
    for component retain runtime;

attribute Audited() for component retain runtime;

attribute Model(name: string) for component
    compose [Entity(name), Audited];

[Model("users")]
component User {
    public id: u64;
}

fn Entry() -> i32 {
    let attributes = reflect::TypeAttributes<User>();
    return attributes.Count() == 2usize ? 0 : 1;
}
```

Model, Entity("users", 1) ve Audited olarak genişler. Varsayılan version etkin
metadata'ya katılır. Runtime retention genişleyen kayıtları reflection'a açar;
compile retention bunu gerektirmez. Birleşim Model adlı runtime object oluşturmaz
ve içerdiği attribute'ların hedef kısıtlarını aşmaz.

Requires/RequiresAny, Conflicts, OnlyWith, Exclusive ve Cardinality genişletilmiş
etkin kümeyi denetler. Örneğin Export gerektirmek, açık implication/composition
sağlamıyorsa Export oluşturmaz. Tekrar, birleşim ve sıralama döngüleri yine
hatadır. Mevcut sözleşmeler davranışı anlatıyorsa yeni işlemci yerine birleşim seçin.

## Senkron çağrıyı sarmalamak

```wio
use std::attribute as attr;
use std::console as console;

mut trace: string = "";

[From(attr::AroundProcessor)]
object Wrapper {
    public fn Around(proceed: fn()) {
        trace += "around>";
        proceed();
        trace += "exit";
    }
}

[From(attr::PreProcessor)]
object Before {
    public fn Before() {
        trace += "pre>";
    }
}

[From(attr::PostProcessor)]
object After {
    public fn After() {
        trace += "post>";
    }
}

[attribute::Processor(Wrapper), attribute::Processor(Before), attribute::Processor(After)]
attribute Traced() for fn;

[Traced]
fn Work() {
    trace += "body>";
}

fn Entry() -> i32 {
    Work();
    console::PrintLine!(trace);
    return trace == "around>pre>body>post>exit" ? 0 : 1;
}
```

İki backend'de de beklenen çıktı `around>pre>body>post>exit`, çıkış 0'dır.
VM çağrı yolundaki KI-030 hatası 0.20.22'de düzeltilmiştir;
[hata kaydı](../WIO_KNOWN_ISSUES.md) saklanan reproducer'ı ve kapsamı belirtir.

Around proceed çağrısını atlarsa içerideki Pre/Post/Finally pipeline'ı da atlanır.
Mevcut 0.20 sözleşmesinde false dönen Pre guard gövdeye girmeden çıkar;
Post/Finally çalışmaz. Processor nesneleri oluşturulmalarının ters sırasında,
tüketilmemiş sahipli parametreler ise ardından temizlenir.

Around pipeline'ı sarar ve desteklenen proceed yeteneğini en
fazla bir kez çağırabilir. Proceed'i atlamak gövdeyi bilerek değiştirir/atlar.
Proceed saklanamaz, döndürülemez, kaçan callable'a yakalanamaz veya iki kez
çağrılamaz. Sonuçlu Around hedefin desteklenen dönüş türünü döndürmelidir.
Async Around reddedilir; pre/post/finally çağıranı bekletmek yerine desteklenen
async çağrının yaşam süresi içinde çalışır.

Post başarılı tamamlanmayı gözler; Finally, hata dâhil desteklenen tamamlanma
yollarında bir kez çalışır. Çözümlenen giriş aşamaları ileri, çıkış aşamaları
ters sırada işler. Bağımlılıklar için Before/After politikalarını kullanın;
sırasız metadata kümesinden sıra çıkarmayın. Bool pre guard yalnızca uyumlu
unit dönüşlü hedefte geçerlidir; eksik i32 sonuç uyduramaz.

## Denetlenen üye türetmek

```wio
use std::attribute as attr;

interface Named {
    fn Name() -> string;
}

[From(attr::DeriveProcessor<Named>)]
object Description {
    [std::attribute::DeriveMember("Describe")]
    public fn Build(receiver: view Named, prefix: string) -> string {
        return prefix + receiver.Name();
    }
}

[attribute::Processor(Description)]
attribute Described() for object;

[From(Named), Described]
object User {
    public name: string;

    OnConstruct(name: string) {
        self.name = name;
    }

    public fn Name() -> string {
        return self.name;
    }
}

fn Entry() -> i32 {
    return User("Ada").Describe("user:") == "user:Ada" ? 0 : 1;
}
```

Gizli ilk parametre hedef receiver'dır; sunulan method yalnızca prefix alır.
Beklenen çıkış 0'dır. Hedef Named'i sağlamalı; işlemci constructor/imza
kısıtlarını karşılamalıdır. Bu denetlenen method üretir; alan, constructor,
keyfî AST değişimi veya derleme sırasında G/Ç üretmez. Çakışan üye isim/imzaları
kullanıcı kodunu sessizce değiştiremez.

## Derleme zamanı doğrulaması

`attr::Validator<T>` uygulayan object `Validate() -> bool`, isteğe bağlı
`Diagnostic() -> string` sağlar; attribute::Processor ile bağlanır. Doğrulama
derleme zamanında sabitlenebilmelidir; runtime global veya native OS girdisi
okumak geçerli validator değildir. False, her çağrıya runtime dal eklemek yerine
bildirimi verilen tanıyla reddeder. Türlü hedef validator'ın hedef sözleşmesini
sağlamalıdır. Doğrulamayı yan etkisiz tutun.

## Native canlılık guard'ları

Native engine wrapper'ında IsAlive interface'i ve Before(receiver: view Alive)
bool döndüren PreProcessor uygulayın. [Canlılık örneğindeki](attributes.md) gibi
uyumlu unit method'lara ekleyin. Yalnızca Wio handle'ın null olmamasını değil
native karşılığın gerçek geçerliliğini denetleyin. Managed wrapper hâlâ
sahiplenilirken native karşılık yok edilmiş olabilir. Guard eşzamanlı yok etmeyi
çözmez; o durum ayrıca senkronizasyon/sahiplik ister.
