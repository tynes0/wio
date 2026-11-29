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
