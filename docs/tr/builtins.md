# Yerleşik üyeler

Bu kayıtlar derleyicinin sağladığı mevcut üyelerdir; std kaynak dosyalarında metot gövdesi bulunmayabilir. İmzadaki parametre adı açıklayıcı etikettir, named-argument desteği iddiası değildir. T/K/V eleman/anahtar/değer; A/D tam alıcı; E/F somut enum/flagset; U alttaki tamsayı türüdür. Void payload dönüşü yok demektir. Ref/view başka üye kümesi yaratmaz; nullable alıcı önce daraltılır.

Result-first standart erişim geçişi `*` olarak sürer. Aşağıdaki gerçek Option ve doğrudan dönüşleri hayali Result imzalarıyla değiştirmeyin. Get/At/GetOr farklı hata davranışlarına sahiptir. Option/async bildirimleri gereken işlemlerde ilgili std modülünü yükleyin.

## Byte string

Count ve indisler byte birimindedir. Slice başlangıç/sayı alır; başlangıç/bitiş değildir ve mevcut içeriğe sınırlar. Byte ters çevirme/bölme UTF-8 yapısını bozabilir. Get mevcut Option sözleşmesini döndürür; At/First/Last değer ister. Tamsayı ayrıştırma varsayılan taban 10 ile doğrudan değer döndürür; geçersiz girdi/aralık runtime hatasıdır, Result değildir. String yerleşik Reserve/Capacity sağlamaz.

### Okuma ve arama — mut alıcı gerekmez

| İmza | Davranış ve dönüş |
| --- | --- |
| `Count() -> usize` | Byte sayısı.  |
| `Empty() -> bool` | String'in boş olup olmadığı.  |
| `Contains(value: string) -> bool` | Alt string bulunup bulunmadığı.  |
| `Contains(value: char) -> bool` | Byte/char bulunup bulunmadığı.  |
| `ContainsChar(value: char) -> bool` | Açık adlandırılmış char araması.  |
| `StartsWith(prefix: string) -> bool` | Önek denetimi.  |
| `EndsWith(suffix: string) -> bool` | Sonek denetimi.  |
| `IndexOf(value: string) -> isize` | İlk eşleşmenin byte indisi; yoksa `-1`.  |
| `IndexOf(value: char) -> isize` | İlk char eşleşmesinin indisi; yoksa `-1`.  |
| `LastIndexOf(value: string) -> isize` | Son eşleşmenin byte indisi; yoksa `-1`.  |
| `LastIndexOf(value: char) -> isize` | Son char eşleşmesinin indisi; yoksa `-1`.  |
| `IndexOfChar(value: char) -> isize` | İlk char indisi; yoksa `-1`.  |
| `LastIndexOfChar(value: char) -> isize` | Son char indisi; yoksa `-1`.  |
| `First() -> char` | İlk byte; boş string hatadır.  |
| `Last() -> char` | Son byte; boş string hatadır.  |
| `Get(index: usize) -> std::Option<char>` | Geçerli indiste `Some`; aksi durumda `None`.  |
| `At(index: usize) -> char` | Doğrudan byte erişimi; geçersiz indis hatadır.  |
| `GetOr(index: usize, fallback: char) -> char` | Geçersiz indiste kullanılan yedek char.  |
### Yeni değer üreten işlemler — mut alıcı gerekmez

| İmza | Davranış ve dönüş |
| --- | --- |
| `Slice(start: usize) -> string` | Başlangıç indisinden sona kadar.  |
| `Slice(start: usize, count: usize) -> string` | En çok `count` byte; ikinci argüman bitiş indisi değildir.  |
| `SliceFrom(start: usize) -> string` | Başlangıç indisinden sona kadar.  |
| `Take(count: usize) -> string` | Baştan en çok `count` byte.  |
| `Skip(count: usize) -> string` | Baştaki byte'ları atlar.  |
| `Left(count: usize) -> string` | Soldan en çok `count` byte.  |
| `Right(count: usize) -> string` | Sağdan en çok `count` byte.  |
| `Trim() -> string` | İki uçtaki boşluk karakterlerini kaldırır.  |
| `TrimStart() -> string` | Baştaki boşluk karakterlerini kaldırır.  |
| `TrimEnd() -> string` | Sondaki boşluk karakterlerini kaldırır.  |
| `ToLower() -> string` | Byte temelli küçük harf dönüşümü; tam Unicode case folding değildir.  |
| `ToUpper() -> string` | Byte temelli büyük harf dönüşümü.  |
| `Replace(oldValue: string, newValue: string) -> string` | Eşleşen alt string'leri değiştirir.  |
| `ReplaceFirst(oldValue: string, newValue: string) -> string` | İlk eşleşmeyi değiştirir.  |
| `Repeat(count: usize) -> string` | Tekrarlanmış string.  |
| `Split(separator: string) -> string[]` | Ayırıcıya göre böler.  |
| `Lines() -> string[]` | Satırlara böler.  |
| `PadLeft(width: usize) -> string` | İstenen byte genişliğine ulaşana kadar sola boşluk ekler.  |
| `PadLeft(width: usize, fill: char) -> string` | Verilen char ile sola dolgu ekler.  |
| `PadRight(width: usize) -> string` | Sağa boşluk ekler.  |
| `PadRight(width: usize, fill: char) -> string` | Verilen char ile sağa dolgu ekler.  |
| `Reversed() -> string` | Byte sırası ters yeni string.  |
### Tür dönüşümleri — mut alıcı gerekmez

| İmza | Davranış ve dönüş |
| --- | --- |
| `ToI8() -> i8` | `ToI8(base: i32) -> i8`  |
| `ToI16() -> i16` | `ToI16(base: i32) -> i16`  |
| `ToI32() -> i32` | `ToI32(base: i32) -> i32`  |
| `ToI64() -> i64` | `ToI64(base: i32) -> i64`  |
| `ToU8() -> u8` | `ToU8(base: i32) -> u8`  |
| `ToU16() -> u16` | `ToU16(base: i32) -> u16`  |
| `ToU32() -> u32` | `ToU32(base: i32) -> u32`  |
| `ToU64() -> u64` | `ToU64(base: i32) -> u64`  |
| `ToISize() -> isize` | `ToISize(base: i32) -> isize`  |
| `ToUSize() -> usize` | `ToUSize(base: i32) -> usize`  |
| `ToF32() -> f32` | Kayan noktalı sayı ayrıştırma.  |
| `ToF64() -> f64` | Kayan noktalı sayı ayrıştırma.  |
| `ToBool() -> bool` | Boolean ayrıştırma.  |
### Yerinde değiştirme — mut alıcı gerekir

| İmza | Davranış ve dönüş |
| --- | --- |
| `Append(value: string) -> void` | String ekler.  |
| `Push(value: char) -> void` | Bir byte ekler.  |
| `Insert(index: usize, value: string) -> void` | Verilen konuma ekler.  |
| `Erase(start: usize, count: usize) -> void` | Verilen aralığı kaldırır.  |
| `Clear() -> void` | String'i boşaltır.  |
| `Reverse() -> void` | Byte sırasını yerinde ters çevirir.  |
| `ReplaceInPlace(oldValue: string, newValue: string) -> void` | Eşleşmeleri yerinde değiştirir.  |
| `TrimInPlace() -> void` | İki uçtaki boşlukları yerinde kaldırır.  |
| `ToLowerInPlace() -> void` | Yerinde küçük harf dönüşümü.  |
| `ToUpperInPlace() -> void` | Yerinde büyük harf dönüşümü.  |

## Unicode text

Count/Slice Unicode code point kullanır; ByteCount açıkça UTF-8 boyutudur. İndisleme char/u32 değil salt okunur tek code-point text döndürür. Sayısal skaler için CodePoints kullanın; grapheme ve görüntü sütunu farklı birimlerdir. Listelenen işlemler mut alıcı istemez. Text, string Get/At/Append/Trim/ToLower üyelerini otomatik devralmaz.

| İmza | Davranış ve dönüş |
| --- | --- |
| `Count() -> usize` | Unicode code-point sayısı.  |
| `ByteCount() -> usize` | UTF-8 depolama boyutu.  |
| `Empty() -> bool` | Text'in boş olup olmadığı.  |
| `Slice(start: usize) -> text` | Code-point indisinden sona kadar.  |
| `Slice(start: usize, count: usize) -> text` | Code-point indisi ve sayısıyla dilim.  |
| `ToString() -> string` | UTF-8 byte string üretir.  |
| `Utf8() -> string` | `ToString` ile aynı yerleşik dönüşüm.  |
| `Contains(value: text) -> bool` | Alt text araması.  |
| `StartsWith(prefix: text) -> bool` | Önek denetimi.  |
| `EndsWith(suffix: text) -> bool` | Sonek denetimi.  |
| `GraphemeCount() -> usize` | Grapheme kümesi sayısı.  |
| `SliceGraphemes(start: usize, count: usize) -> text` | Grapheme indisi ve sayısıyla dilim.  |
| `DisplayWidth() -> usize` | Unicode genişlik kurallarıyla görüntü sütunu hesabı; font piksel genişliği değildir.  |
| `CaseFold() -> text` | Unicode case folding.  |
| `CodePoints() -> u32[]` | Sayısal code-point değerleri.  |
| `Graphemes() -> text[]` | Grapheme parçaları.  |

## Diziler

A tam alıcı türüdür: Clone/Sorted/Reversed sabit boyutu korur; Slice/Take/Skip ödünç span değil dinamik dizi döndürür. Concat diğer dizide aynı tam türü ister. Yalnızca dinamik dizi boyut değiştirir. Eşitlik/sıralama yerleşiklerinin kendi tür kısıtları vardır; kullanıcı comparison overload tanımladı diye her component/object kabul edilmez. Sort yerleşik comparator overload sağlamaz.

### İki dizi türünde ortak — mut alıcı gerekmez

| İmza | Davranış ve dönüş |
| --- | --- |
| `Count() -> usize` | Eleman sayısı.  |
| `Empty() -> bool` | Dizinin boş olup olmadığı.  |
| `Capacity() -> usize` | Dinamik kapasite; sabit dizide `N`.  |
| `Contains(value: T) -> bool` | `T` için yerleşik eşitlik desteği ister.  |
| `IndexOf(value: T) -> isize` | Eşitlik desteği ister; ilk indis veya `-1`.  |
| `LastIndexOf(value: T) -> isize` | Eşitlik desteği ister; son indis veya `-1`.  |
| `First() -> T` | İlk eleman; boş dizi hatadır.  |
| `Last() -> T` | Son eleman; boş dizi hatadır.  |
| `Get(index: usize) -> std::Option<T>` | Geçerli indiste `Some`; boş dizi dahil diğer durumlarda `None`. Dönen component/diziler değer kopyasıdır; object payload'ları kimliğini korur. `At` katı sınır denetimi yapar; aynı yokluk sözleşmesi değildir. * Object döndüren çağrıdan zincirleme üye erişiminde ayrı VM cleanup açığı KI-031 sürüyor; önce payload'ı bir değişkene bağlayın.  |
| `At(index: usize) -> T` | Geçersiz indis hatadır.  |
| `GetOr(index: usize, fallback: T) -> T` | Geçersiz indiste kullanılan yedek değer.  |
| `Clone() -> A` | Dizi değerini kopyalar; elemanları otomatik derin kopyalamaz.  |
| `Slice(start: usize) -> T[]` | Başlangıç indisinden sona dinamik dizi.  |
| `Slice(start: usize, count: usize) -> T[]` | En çok `count` eleman.  |
| `Take(count: usize) -> T[]` | Baştaki elemanlar.  |
| `Skip(count: usize) -> T[]` | Baştaki elemanları atlar.  |
| `Concat(other: A) -> T[]` | Birleştirilmiş dinamik dizi.  |
| `Reversed() -> A` | Sırası ters yeni dizi.  |
| `Join(separator: string) -> string` | Yalnızca `T = string` için.  |
| `Sorted() -> A` | Yerleşik sıralama desteği ister; sıralanmış kopya.  |
### İki dizi türünde ortak — mut alıcı gerekir

| İmza | Davranış ve dönüş |
| --- | --- |
| `Fill(value: T) -> void` | Mevcut elemanların değerlerini değiştirir.  |
| `Reverse() -> void` | Yerinde ters çevirir.  |
| `Sort() -> void` | Yerleşik sıralama desteği ister; yerinde sıralar.  |
### Yalnızca dinamik T[] — mut alıcı gerekir

| İmza | Davranış ve dönüş |
| --- | --- |
| `Push(value: T) -> void` | Sona eleman ekler.  |
| `PushFront(value: T) -> void` | Başa eleman ekler.  |
| `Pop() -> T` | Son elemanı kaldırıp döndürür; boş dizi hatadır.  |
| `PopFront() -> T` | İlk elemanı kaldırıp döndürür; boş dizi hatadır.  |
| `Insert(index: usize, value: T) -> void` | Konuma eleman ekler.  |
| `RemoveAt(index: usize) -> void` | Konumdaki elemanı kaldırır.  |
| `Remove(value: T) -> bool` | Eşitlik desteği ister; ilk eşleşmeyi kaldırır ve kaldırma olup olmadığını bildirir.  |
| `Clear() -> void` | Diziyi boşaltır.  |
| `Extend(other: T[]) -> void` | Diğer dizinin elemanlarını sona ekler.  |
| `Reserve(capacity: usize) -> void` | Eleman sayısını değiştirmeden kapasite ayırır.  |
| `ShrinkToFit() -> void` | Fazla kapasitenin azaltılmasını ister.  |

## Sözlükler

Dict dolaşımı sırasızdır; Tree anahtar sırasını izler. D tam alıcı sözlük türüdür. TryGet sözlüğü değiştirmez; ref çıktıyı yalnızca bulunca yazar. Merge/Extend aynı sözlük türünü alır; aynı anahtarda diğer değer kazanır. Sözlük kopyasında değer olarak saklanan object handle aynı kimliği paylaşır.

### Ortak — mut alıcı gerekmez

| İmza | Davranış ve dönüş |
| --- | --- |
| `Count() -> usize` | Kayıt sayısı.  |
| `Empty() -> bool` | Sözlüğün boş olup olmadığı.  |
| `ContainsKey(key: K) -> bool` | Anahtarın var olup olmadığı.  |
| `ContainsValue(value: V) -> bool` | `V` için yerleşik eşitlik desteği ister.  |
| `Get(key: K) -> std::Option<V>` | Anahtar varsa `Some`; aksi durumda `None`.  |
| `At(key: K) -> V` | Eksik anahtar hatadır.  |
| `GetOr(key: K, fallback: V) -> V` | Eksik anahtarda kullanılan yedek değer.  |
| `TryGet(key: K, outValue: ref V) -> bool` | Bulunursa çıktı parametresine yazar ve `true` döndürür; yoksa çıktıyı değiştirmez.  |
| `Keys() -> K[]` | Anahtarların dinamik dizisi.  |
| `Values() -> V[]` | Değerlerin dinamik dizisi.  |
| `Clone() -> D` | Sözlük kopyası; değer olarak saklanan object handle'ları derin kopyalamaz.  |
| `Merge(other: D) -> D` | Birleşmiş kopya; aynı anahtarda `other` kazanır.  |
### Ortak — mut alıcı gerekir

| İmza | Davranış ve dönüş |
| --- | --- |
| `Set(key: K, value: V) -> void` | Değer ekler veya değiştirir.  |
| `GetOrAdd(key: K, fallback: V) -> V` | Mevcut değeri döndürür; yoksa yedeği ekleyip döndürür.  |
| `Extend(other: D) -> void` | Yerinde birleştirir; aynı anahtarda diğer değer kazanır.  |
| `Clear() -> void` | Tüm kayıtları kaldırır.  |
| `Remove(key: K) -> bool` | Anahtarı kaldırır ve kaldırma olup olmadığını bildirir.  |
### Yalnızca Tree<K, V> — mut alıcı gerekmez

| İmza | Davranış ve dönüş |
| --- | --- |
| `FirstKey() -> K` | En küçük anahtar; boş Tree hatadır.  |
| `FirstValue() -> V` | En küçük anahtarın değeri; boş Tree hatadır.  |
| `LastKey() -> K` | En büyük anahtar; boş Tree hatadır.  |
| `LastValue() -> V` | En büyük anahtarın değeri; boş Tree hatadır.  |
| `FloorKeyOr(key: K, fallback: K) -> K` | Verilen anahtara eşit/küçük en büyük anahtar; yoksa yedek.  |
| `CeilKeyOr(key: K, fallback: K) -> K` | Verilen anahtara eşit/büyük en küçük anahtar; yoksa yedek.  |

## Enum değerleri

U bildirilen alttaki tamsayı türüdür; her zaman i32 değildir. Bunlar örnek metotlarıdır. Tür düzeyi enum reflection ayrı std API'sidir.

| İmza | Davranış ve dönüş |
| --- | --- |
| `Name() -> string` | Enum değerinin adı.  |
| `Value() -> U` | Enum'un alttaki tamsayı türünde değeri.  |
| `IsValid() -> bool` | Bildirilen enum değerlerinden biri olup olmadığı.  |

## Flagset değerleri

F somut flagset türüdür. İşlemler mut istemeden değer veya gözlem döndürür. Clear yerinde değiştirmez; değişkeni değiştirmek için dönen F'yi geri atayın. Enum Value/IsValid otomatik flagset üyesi değildir.

| İmza | Davranış ve dönüş |
| --- | --- |
| `Name() -> string` | Flagset'in ad gösterimi.  |
| `Has(flags: F) -> bool` | Verilen bitlerin tümünün bulunup bulunmadığı.  |
| `HasAny(flags: F) -> bool` | Verilen bitlerden en az birinin bulunup bulunmadığı.  |
| `With(flags: F) -> F` | Bitler eklenmiş yeni değer.  |
| `Without(flags: F) -> F` | Bitler kaldırılmış yeni değer.  |
| `Toggle(flags: F) -> F` | Verilen bitler terslenmiş yeni değer.  |
| `Clear() -> F` | Tüm bitler temizlenmiş yeni değer.  |

## Coroutine üyeleri

Timeout argümanı milisaniyedir. Mut gerekmemesi saflık demek değildir; handle'lar task durumunu paylaşır. WaitFor/Block çağıran thread'i bekletir; Poll beklemez. Within task döndürür; değer sonucunda Option kullanır ve timeout'ta kaynağa iptal ister. Hata/iptal başarılı None değildir. Poll/Within std::async bildirimlerini, değer Within ayrıca Option ister. Coroutine<void> belirtilen dönüşleri değiştirir; diğer üyeler değer task'ıyla aynıdır.

| İmza | Davranış ve dönüş |
| --- | --- |
| `Start() -> coroutine<T>` | Task'ı başlatır ve task handle döndürür.  |
| `Cancel() -> void` | İptal ister; thread'i zorla sonlandırmaz.  |
| `IsReady() -> bool` | Task'ın tamamlanıp tamamlanmadığı.  |
| `IsCancelled() -> bool` | İptal durumu.  |
| `IsFaulted() -> bool` | Task'ın hatayla tamamlanıp tamamlanmadığı.  |
| `WaitFor(milliseconds: u64) -> bool` | Çağıran thread'de süreli bekler; hazırsa `true`.  |
| `Block() -> T` | Sonuç gelene kadar çağıran thread'i bloklar.  |
| `Poll() -> std::async::TaskPoll<T>` | Beklemeden durum, isteğe bağlı sonuç ve hata bilgisini alır.  |
| `Within(milliseconds: u64) -> coroutine<std::Option<T>>` | Başarıda `Some`, timeout'ta `None` üreten async işlem.  |
| `CancelAfter(milliseconds: u64) -> coroutine<void>` | Task hâlâ tamamlanmadıysa süre sonunda iptal isteyen async işlem.  |
| `Detach() -> void` | Task'ı detached olarak çalışır bırakır.  |
| `Start() -> coroutine<void>` | Void task'ı başlatır.  |
| `Block() -> void` | Değer üretmeden tamamlanana kadar bloklar.  |
| `Poll() -> std::async::VoidTaskPoll` | Sonuç değeri olmadan durum ve hata bilgisi.  |
| `Within(milliseconds: u64) -> coroutine<bool>` | Süre içinde tamamlanırsa `true`; aksi durumda `false`.  |

## Pack üyeleri

args.size ve args.array özellik olarak kullanılır; çağrı değildir. Farklı türde pack görünümü otomatik T[] olmaz. ToStaticArray<T> tam bir generic tür argümanı alır, runtime argümanı almaz; N pack sayısıdır. Type-pack'ten runtime diziye dönüşüm desteklenmez; değerler seçilen eleman türüne uymalıdır.

| İmza | Davranış ve dönüş |
| --- | --- |
| `size` | Argüman yok; `usize`. Generic/value/type pack ve pack depolaması. |
| `array` | Argüman yok; value-pack veya type-pack görünümü. Value pack için değer görünümü, type pack için tür görünümü. |
| `ToStaticArray<T>() -> [T; N]` | Bir açık generic eleman türü; runtime argümanı yok. Value pack/görünüm/depolama; `N` pack eleman sayısıdır. |

## Örnek

```wio
fn Entry() -> i32 {
    mut values: i32[] = [3, 1, 2];
    values.Sort();
    let first = values.At(0usize);
    mut title = "  Wio  ";
    title.TrimInPlace();
    let unicode: text = u"Merhaba 🌍";
    return first == 1 and title == "Wio" and unicode.Count() == 9usize ? 0 : 1;
}
```

[Metin rehberi](text.md) · [Koleksiyonlar](containers.md) · [Asenkron](async.md)
