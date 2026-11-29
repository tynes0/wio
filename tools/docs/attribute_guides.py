"""Reviewed meanings of every current compiler-known attribute declaration."""

def _rows(source):
    return {name: (english, turkish) for name, english, turkish in
            (line.split('|') for line in source.strip().splitlines())}


TEXT = _rows('''
Targets|Restrict legal declaration targets.|Geçerli bildirim hedeflerini sınırlar.
Source|Retain metadata in source only.|Metadata yalnız kaynakta kalır.
Compile|Retain metadata for compilation, not runtime reflection.|Metadata derlemede kalır; runtime reflection'a taşınmaz.
Runtime|Retain supported metadata for runtime reflection.|Desteklenen metadata runtime reflection için saklanır.
Repeatable|Allow repeated applications subject to cardinality/conflicts.|Tekrar uygulamayı cardinality ve çakışma kurallarıyla açar.
Inherited|Apply the supported attribute inheritance policy.|Desteklenen attribute kalıtım politikasını uygular.
Scoped|Allow lexical activation through using.|Using üzerinden sözcüksel etkinleştirmeye izin verir.
Requires|Require every named companion in the effective attribute set.|Etkin kümede her adlı eşlikçiyi zorunlu kılar.
RequiresAny|Require at least one named companion.|En az bir adlı eşlikçiyi zorunlu kılar.
Conflicts|Reject coexistence with named attributes.|Adlı attribute'larla birlikte kullanımı reddeder.
OnlyWith|Restrict compatible companions to this allow-list.|Uyumlu eşlikçileri bu izin listesiyle sınırlar.
Exclusive|Join an exclusive group; competing attributes cannot coexist.|Dışlayıcı gruba katılır; rakip attribute'lar birlikte bulunamaz.
Cardinality|Bound the effective application count by min and max.|Etkin uygulama sayısını min ve max ile sınırlar.
Before|Order a processor before named processors; cycles reject.|İşlemciyi adlı işlemcilerden önce sıralar; döngü reddedilir.
After|Order processors or application stages after declared dependencies.|İşlemci veya application aşamasını bildirilen bağımlılıklardan sonra sıralar.
Implies|Expand implied attributes before validation; cycles reject.|Doğrulamadan önce ima edilen attribute'ları genişletir; döngü reddedilir.
Processor|Bind a processor implementing a checked capability interface.|Denetimli capability interface uygulayan işlemciyi bağlar.
DeriveMember|Expose a checked generated method, hiding its first target receiver; layout is unchanged.|İlk hedef alıcıyı gizleyerek denetimli metot açar; yerleşim değişmez.
ReadOnly|Restrict external member writes, not all reachable object mutation.|Dış üye yazmasını sınırlar; erişilen tüm nesnelerde değişmezlik değildir.
Default|Select declaration-local default access under compiler structural rules.|Derleyicinin yapısal kurallarıyla bildirime özel varsayılan erişimi seçer.
NoDefaultCtor|Suppress implicit default constructor generation.|Örtük varsayılan constructor üretimini kapatır.
GenerateCtors|Generate missing supported standard constructor forms.|Eksik desteklenen standart constructor biçimlerini üretir.
From|Declare checked object/interface base relationships.|Denetimli object/interface taban ilişkilerini bildirir.
Trust|Grant explicitly declared trusted type access, not arbitrary memory reinterpretation.|Açık güvenilen tür erişimi verir; keyfi bellek yorumlama değildir.
Final|Prevent the supported inheritance or override operation.|Desteklenen kalıtım veya override işlemini engeller.
Type|Choose enum/flagset underlying integer representation.|Enum/flagset alt tamsayı gösterimini seçer.
Native|Bind a foreign implementation; conflicts with Export.|Yabancı uygulamayı bağlar; Export ile çakışır.
CppHeader|Add the C/C++ header to native compilation context.|C/C++ header'ını native derleme bağlamına ekler.
CppName|Map to the exact foreign/export symbol under the declared policy.|Bildirilen politikayla tam yabancı/export sembol adına eşler.
NativeCallback|Declare call/retained lifetime and caller/any thread affinity.|Call/retained ömrünü ve caller/any thread bağlılığını bildirir.
NativeConsume|Transfer one owning invocation claim; raw opaque, callback and ref/view are excluded.|Bir çağrı sahiplik hakkını aktarır; ham opaque, callback ve ref/view hariçtir.
Instantiate|Enumerate concrete bindings for finite native/export ABI generation.|Sonlu native/export ABI üretimi için somut bağlamaları listeler.
Specialize|Select an exact or partial generic object/component pattern.|Tam veya kısmi generic object/component örüntüsü seçer.
Apply|Constrain generic bindings using checked constraint rows.|Generic bağlamaları denetimli kısıt satırlarıyla sınırlar.
Export|Expose supported Wio declarations to a host; conflicts with Native.|Desteklenen Wio bildirimlerini host'a açar; Native ile çakışır.
Command|Register a command; requires Export and conflicts with Event.|Command kaydeder; Export ister ve Event ile çakışır.
Event|Register an event; requires Export and conflicts with Command.|Event kaydeder; Export ister ve Command ile çakışır.
ModuleApiVersion|Bind the checked module API version hook.|Denetimli modül API sürüm hook'unu bağlar.
ModuleLoad|Bind post-load startup; do not wait for threads under DLL loader lock.|Yükleme sonrası başlangıcı bağlar; DLL loader lock altında thread beklemeyin.
ModuleUpdate|Bind the module update hook with its checked signature.|Denetimli imzayla modül update hook'unu bağlar.
ModuleUnload|Bind module shutdown; live leases still govern code lifetime.|Modül kapanışını bağlar; kod ömrünü canlı lease'ler belirler.
ModuleSaveState|Bind explicit reload-state serialization.|Açık reload-durum serileştirmeyi bağlar.
ModuleRestoreState|Bind explicit state restoration, not arbitrary heap copying.|Açık durum geri yüklemeyi bağlar; keyfi heap kopyası değildir.
Start|Bind a synchronous unit startup handler.|Senkron unit başlangıç handler'ını bağlar.
Update|Bind a synchronous unit update handler with optional f64 delta.|İsteğe bağlı f64 delta alan senkron unit update handler'ını bağlar.
Close|Bind a synchronous unit shutdown handler.|Senkron unit kapanış handler'ını bağlar.
Fixed|Accumulate delta and execute fixed 1/hz steps; hz must be positive.|Delta biriktirip sabit 1/hz adımı yürütür; hz pozitif olmalıdır.
Main|Require main-thread-affine handler execution.|Handler'ın main thread üzerinde çalışmasını zorunlu kılar.
Worker|Reserved; current use rejects until cross-thread borrow scheduling exists.|Ayrılmıştır; thread arası borrow zamanlama uygulanana kadar kullanım reddedilir.
''')
