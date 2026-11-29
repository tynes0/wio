# Referanslar ve salt okunur görünümler

`ref T`, kaynak izin veriyorsa yazılabilir ödünç erişimi; `view T` salt okunur
ödünç erişimi ifade eder. Borrow, sahip object handle değildir; keyfi stack
depolamasını canlı tutamaz.

```wio
component Score {
    public value: i32;
}

fn Add(score: ref Score, amount: i32) {
    score.value += amount;
}

fn Read(score: view Score) -> i32 {
    return score.value;
}

fn Entry() -> i32 {
    mut score = Score(1);
    Add(ref score, 2);
    return Read(ref score) == 3 ? 0 : 1;
}
```

## Adreslenebilirlik ve değiştirilebilirlik

İfade konumundaki `ref`; değişken, alan veya desteklenen indisli eleman gibi
adreslenebilir depolama ister. `ref (1 + 2)` geçici aritmetik sonucu ödünç alamaz.
Salt okunur kaynak, tür bildirimiyle yazılabilir hâle getirilemez. `view` tür
konumunda kullanılır; `ref ifade` karşılığı olarak `view ifade` uydurmayın.

## Kopya ile alias farkı

Component'i sahip olunan değer olarak okumak bağımsız anlık kopya oluşturur.
Referansını geçirmek kaynağı bilinçli olarak paylaşır. `deref` gösterilen değere
ulaşır; çevresindeki işlemin kopya mı yazma mı yaptığı bellek konumu/değer
bağlamıyla belirlenir. Object değerinin iç yönetilen handle'ı kullanıcının
ayrıca deref etmesi gereken kaynak düzeyinde referans katmanı değildir.

## Referans derinliği incelemesi *

İç içe `ref`/`view` biçimlerinde okuma, yazma, üye erişimi, indisleme, metot
alıcısı ve argüman bağlama için açık v1 kuralı gerekir. Kabul edilmiş inceleme,
özyinelemeli auto-deref yerine her katman için bir açık `deref` değerlendirir.
Korunacak kolaylıklar ve geçiş kesinleşmedi; mevcut derleyicinin eski her örtük
dereference kullanımını şimdiden reddettiğini varsaymayın.

## Kaçış ve askıya alma

Dönen borrow yok edilmiş yereli gösteremez. Kaçan lambda, native callback veya
coroutine, borrow'u hedefinin geçerli yaşam süresinin dışına taşıyamaz. Borrow
ile askıya almak, object'i retain etmekle aynı değildir. Özellikler arası tam
borrow doğrulaması `*` olarak sürer; desteklenmeyen kaçış sessizce sahip kopyaya
dönüşmek yerine reddedilmelidir.

## Geçerli ve geçersiz borrow örüntüleri

| Örüntü | Sözleşme |
| --- | --- |
| Yerel değerin ref'ini senkron çağrıya vermek | Hedef çağrı boyunca canlıdır; çağrılan onu saklamamalıdır |
| Çağırana ait argümanın içinden referans döndürmek | Çağıranın arka deposu geçerliyken kullanılabilir |
| Yerel component/diziye ref döndürmek | Reddedilir: return o yerelin saklama alanını devretmez |
| Yeniden boyutlanan diziye view saklamak | Sabit adres garantisi yoktur; geçersiz borrow'u kullanmayın |
| ref gereken yere view vermek | Reddedilir: salt okunur erişim yükseltilemez |
| Stack ref yakalayan işi detach etmek | Hedefi aşamaz; detach stack saklamasını retain etmez |
| Object handle hücresini borrow etmek | Hücrenin o anda tuttuğu object'i retain etmekten farklıdır |

Mevcut değer bağlamları okunabilir referansı otomatik okuyabilir. Bu, türü
çıkarılmış yerelin kesin alias olduğu anlamına gelmez. Alias için açık ref/view
türü, okumayı anlatırken açık deref kullanın. Yukarıdaki v1 derinlik kararı atama,
indeks, üye çağrısı ve return'e tutarlı uygulanmalıdır; belge değişince kendiliğinden
uygulanmış olmaz.

Native borrow saklamadan önce saklama alanının sahibini, onu geçersizleştiren
işlemi, sahibin taşınıp taşınamayacağını ve son kullanım sınırını belirleyin.
Null olmayan adres bu soruların hiçbirini yanıtlamaz. Async/native sınırda stack
adresini opaque üzerinden kaçırmak yerine desteklenen sahip veya pin'li aktarımı
kullanın. [SDK değerlerine](sdk-values.md) bakın.
