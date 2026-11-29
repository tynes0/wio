# Attribute ve işlemciler

Attribute, bildirime tür denetimli metadata veya denetimli derleme zamanı
davranışı ekler. Kanonik ekleme `[Attribute]` biçimidir; gruplu veya üst üste
yazılabilir. `[Native]`/`[native]` ve `CppName`/`cpp::name` gibi yerleşik takma
adlar belgelenmiş sözleşmeye gider; kullanıcı isimleri harf duyarsız hâle gelmez.

```wio
using cpp::header("engine.h");

[Native, CppName("engine::FrameCount")]
fn FrameCount() -> u64;
```

## Attribute bildirmek

Attribute bildirimi parametre, hedef ve retention belirtir. Politikalar tekrar,
kalıtım, gereksinim, çakışma, özel grup, birlikte kullanılabilirlik ve işlemci
sırasını sınırlar. Native/export dahil derleyicinin tanıdığı tüm mevcut bildirimler
`std::attribute` içindedir. İşlemci interface'i uygulanan sözleşmedir; derleyici
içine keyfi müdahale izni değildir.

## Davranış aşamaları

Pre işlemci hedef gövdeden önce çalışır ve desteklenen korumayı yapabilir. Post
işlemci desteklenen sonucu gözler veya dönüştürür. Finally işlemci çağrının
tamamlanma yolunu kapsar. Around işlemci kısıtlı senkron proceed işlemini sarar.
Proceed dışarı kaçamaz veya keyfi sayıda çağrılamaz. Async around bilerek
reddedilir; async pre/post/finally desteklenen askıya alma/temizlik sözleşmesini izler.

Canlılık koruması, payload döndürmeyen callback öncesi native eşi denetleyebilir:

```wio
use std::attribute as attr;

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
