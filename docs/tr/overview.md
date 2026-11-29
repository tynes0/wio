# Wio dokümantasyonu

Wio, üst düzey bir programlama modeliyle C ve C++ kütüphanelerine doğrudan erişimi
birleştiren, statik tür denetimli bir dildir. Component yapıları değer taşır;
object yapıları yönetilen kimlik taşır. `ref` ve `view` türleri ödünç erişimi açıkça
ifade eder. Aynı dil native kodu veya Wio VM'i hedefler.

Bu referans v1 sözleşmesini anlatır. `*` işaretli özellikler geliştirilmektedir;
indirilebilir araç zincirinde hiç bulunmayabilir veya kısmen sağlanabilir.
Önce [durum ve gösterim](status.md) sayfasını okuyun. [Std referansı](stdlib.md)
ise temizlenmesi planlanan uyumluluk API'leri dahil bugünkü kütüphaneyi gösterir.

## Dili öğrenmek

[Kurulum](getting-started.md) ile başlayın; ardından [sözdizimi](syntax.md),
[değişkenler](variables.md), [türler](types.md) ve [fonksiyonlar](functions.md)
konularına geçin. [Object](objects.md) konusundan önce [component](components.md)
konusunu öğrenin: değer kopyalamak ile bir nesneyi paylaşmak farklı işlemlerdir.

Ayrıntılı başvurular [literal yazımını](literals.md), [sayısal yükseltme ve
dönüşümü](numbers.md), [nullable akışı](nullable-flow.md), [lambda capture'ını](closures.md)
ve [pattern matching'i](patterns.md) ayrıca açıklar.

[Referanslar](references.md), [sahiplik](memory.md), [Result tabanlı hatalar](errors.md),
[generic yapılar](generics.md) ve [attribute](attributes.md) ile devam edin.
Sitenin dilini değiştirmek açıklamaları değiştirir; Wio kodundaki tanımlayıcıları
ve programın anlamını değiştirmez.

## Uygulama geliştirmek

Import, native bağımlılıklar ve dağıtım için [projeler](projects.md) bölümüne bakın.
[Application ve system](application.md) yaşam döngüsünü ve zamanlamayı açıklar.
[Asenkron işlemler](async.md) ile [thread](concurrency.md) bölümleri, askıya alınan
iş ile paralel yürütmenin farkını anlatır. [Backend](backends.md) sayfası her hedefin
hangi derleme adımlarına ihtiyaç duyduğunu açıklar.
Scope, iptal ve deadline için [async tariflerini](async-patterns.md) kullanın.

## Var olan kodu kullanmak

[Native bağlamalar](native.md) C/C++ bildirimlerini içe aktarır. [SDK](sdk.md)
ters yönü sağlar: ana uygulama bir Wio modülünü yükler veya bağlar. Native bir
C++ kütüphanesi kendiliğinden Wio SDK modülü değildir. İki ABI sözleşmesini ayırın.
[SDK sahiplik bölümü](sdk-values.md), değer hücrelerini, session'ları ve kod
yaşam süresini Wio kaynak düzeyindeki object sahipliğinden ayrı açıklar.
Tam [C++ → Wio → SDK projesini](native-project.md), sonra [shared/static session
host'unu](sdk-hosting.md) izleyin. Attribute davranışı için [işlemci ve birleşim
tariflerini](attribute-recipes.md) kullanın. [Seçenek tabloları](cli-options.md)
komuta özel anahtarları iş akışı açıklamalarından ayrı sunar.

## API bulmak

Std tarayıcısı modülleri, realm yapılarını, türleri, metotları, alanları, enum
üyelerini ve sabitleri içerir. Derleyicinin sağladığı [yerleşik üyeler](builtins.md)
ayrı açıklanır; bunlar bir std dosyasındaki bildirimlerden üretilmez.
Tamamlanmamış davranışa bağlı örnekler `*` taşır. Bir v1 hedef örneğinin tanıdık
görünmesi, mevcut indirmede çalışacağını göstermez.

## Referansın düzeni

Genel referans, özellikleri ekleyen sürümlere göre değil konulara göre düzenlenir.
İç release planları ve mühendislik ölçümleri ayrı tutulur. [V1 sonrasında](changes.md)
bölümü gelecekteki kullanıcıya yönelik değişiklik ve geçiş notları içindir.
