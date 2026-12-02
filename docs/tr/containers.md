# Diziler ve koleksiyonlar

Koleksiyonu yalnızca metot adlarına göre değil erişim ve sahiplik sözleşmesine
göre seçin. Dinamik dizi, sabit dizi, sıralı ağaç, hash sözlük, kuyruk ve span
farklı sorunlar çözer. Hatalar için mevcut std imzalarını inceleyin.

```wio
fn Entry() -> i32 {
    let values: i32[] = [2, 4, 6];
    let fixed: [i32; 3] = [2, 4, 6];
    return values[1] == fixed[1] ? 0 : 1;
}
```

## Dinamik ve sabit diziler

`T[]` çalışma zamanı uzunluğuna sahiptir. `[T; N]` tür kimliğine N'yi dahil eder.
Boyutu çıkarılan bildirimlerde derleyici N'yi geçerli başlangıç değerinden bulur;
desteklenen bağlamlarda çıkarılabilen boyutu her kullanımda elle tekrarlamak
gerekmez. Farklı uzunluklu iç diziler kendiliğinden düzgün sabit matrise dönüşmez.

Mevcut çıkarım placeholder'ı uygun dizi initializer'ıyla `[i32; _]` yazımıdır;
`[i32;]` reddedilir. Bu dizi boyut yazımıdır; match fallback'i değildir.
Zorunlu placeholder'ı kaldırma sadeleştirmesi `*` durumundadır; boş boyutun her
bağlamda şimdiden kabul edildiği söylenemez.

Boş dizi çıkarımı v1 incelemesi olarak sürer `*`: açık eleman türü, bağlamsal
beklenen tür, sıfır uzunluklu sabit dizi ve tür kanıtı olmayan `[]` ayrılmalıdır.
Çıkarılacak bilgi yoksa eleman türü uydurulmaz. İndisleme geçerli indis ister;
sınır dışı erişim denetimsiz pointer aritmetiği değildir.

## Sözlük, set ve kuyruk

Hash ve sıralı koleksiyonun dolaşım/sıra garantileri ile arama stratejisi farklıdır.
Unordered dolaşımı sabit serileştirme sırası olarak kullanmayın. Kuyruk FIFO
işlemlerini temsil eder; boşken dequeue sözleşmesine bakın. Tuple, tek türden
büyüyen dizi yerine farklı türlerde konumları gruplar.

Boş ve tek elemanlı tuple geçerlidir. Konumsal üye yalnızca konum mevcutsa
kullanılır: First/Last bir, Second iki eleman ister. Replace biçimlerinin eleman
sayısı sınırı aynıdır. Olmayan konumlar Option sonucu değil analiz hatasıdır.
Count, Empty ve Set boş tuple üzerinde de çalışır.

```wio
use std::tuple as tuples;

fn Entry() -> i32
{
    let empty = tuples::Make();
    let single = tuples::Make(7);
    single.ReplaceLast(9);
    return empty.Empty() and single.First() == 9 ? 0 : 1;
}
```

Bu kural yalnızca Tuple için değil, somut generic owner paketini indisleyen
imzalar için geçerlidir. Kullanılabilir method slotlarının kimliği korunur;
zorunlu interface sözleşmeleri, geçersiz field ve base türleri isteğe bağlı olmaz.
Normal method çağrısı ile `single.First` ifadesini callable değere bağlamak
farklıdır; ikinci durum [KI-033](../WIO_KNOWN_ISSUES.md) kapsamında açıktır.

## Span ve buffer

Span sınırlandırılmış bölgeyi bağımsız içerik sahibi olmadan görüntüler.
Arka depolama ve değiştirme kuralları geçerlidir. Byte buffer binary veri,
cursor ve kapasite işlemleri sağlar. Pool; owner/generation denetimiyle yeniden
kullanım ekler. Std referansı hangi işlemin alıcıyı değiştirdiğini, hangisinin
kopya döndürdüğünü gösterir.

## Denetimli erişim *

V1 denetimli erişimi Result-first hatalarda birleştirir. Bugünkü `Get`, `At`,
`First`, `TryGet` veya Option biçimleri aynı sözleşmeye sahip sayılmaz. Temizlik
uygulanana kadar somut bildirimi okuyun. Koleksiyona referans almak, değişiklik
sonrası eski indisi kullanma veya view'u depolamadan uzun yaşatma izni değildir.

## Sıra, değişim ve hataya göre seçmek

| İhtiyaç | Yüzey ve sınırı |
| --- | --- |
| Aynı türden indeksli veri | T[] veya [T; N]; değişimden sonra eski indeks/view tutmayın |
| Sıralı dolaşım gerekmeyen anahtarlı arama | Dict<K, V>; anahtar/değer türü kimliğe katılır |
| Sıralı anahtarlı dolaşım | Tree<K, V>; geçerli comparator/tür sözleşmesi ister |
| Tekillik | Ordered/unordered set; üyelik eşitliğiyle dolaşım sırası ayrıdır |
| FIFO iş | Queue; boş Peek/Dequeue sonucunu inceleyin |
| Farklı türde sabit konumlar | Tuple; konum türü somuttur, any değildir |
| Sınırlı ödünç bölge | Span aralığı ve geçerli arka depo |
| Binary çıktı/yeniden kullanım | Her byte'ı string yapmak yerine byte buffer/pool |

Boş dictionary literali beklenen anahtar/değer türü ister; farklı türden öğeler
kendiliğinden generic union koleksiyonu yaratmaz. Iterator sözleşmesi izin
vermedikçe dolaşırken yapısal değişim yapmayın. Sıralama tutarlı düzen ister;
çelişkili cevaplı comparator anlamlı kararlı sıra üretmez. StableSort eşdeğer
elemanların sırasını korur; sıradan sort kararlılık sözü değildir.

İmzalar değişen receiver ile dönen kopyayı ayırır. Clear/Clone/Sorted/With gibi
isimleri imzayla birlikte okuyun; isim benzerliği yetmez. Eksik arama, açıkça
saklanmış null, boş koleksiyon ve sınır dışı erişim farklıdır. Güncel doğrulama
sınırları ve kalan kısıtlar kendi API'lerinde ve [bilinen hatalarda](../WIO_KNOWN_ISSUES.md) bulunur.
