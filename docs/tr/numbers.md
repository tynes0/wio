# Sayısal türler, yükseltme ve dönüşüm

Sayının yazımı, ifadenin ortak türü ve hedef türe dönüşümü üç ayrı karardır.
Bir değerin bugün hedef aralığa sığması, aynı türdeki her çalışma zamanı
değerinin oraya örtük atanabileceği anlamına gelmez. Sonekler ve tabanlar için
[literallere](literals.md) bakın.

## Genişlik ve gösterim

İşaretli tamsayılar i8/i16/i32/i64; işaretsizler u8/u16/u32/u64'tür.
Genişlikleri türün parçasıdır; C++ derleyicisinin `int` seçimine bırakılmaz.
isize/usize hedefin pointer genişliğini izler; taşınabilir sabit genişlikli dosya
biçiminde bunları kullanmayın. f32 ve f64 ayrı kayan nokta türleridir. Tamsayının
bit sayısının artması onu kesirleri tam saklayan bir kayan nokta türü yapmaz.

İşaretli n bitlik tamsayı -2^(n-1) ile 2^(n-1)-1; işaretsiz n bitlik tamsayı
0 ile 2^n-1 arasındadır. `byte` bayt odaklı işaretsiz yüzey, `char` ise bayt
odaklı karakter verisidir. Unicode skalerleri `uchar`/`text` kullanır; char'ın
tamsayı gösterimi bir emojinin kod noktası değildir.

## Bağlam, çalışma zamanı cast'i değildir

```wio
fn TakeSmall(value: i8) -> i8 {
    return value;
}

fn Entry() -> i32 {
    let small: i8 = 12;
    let contextual = TakeSmall(12);
    let large: i64 = 500;
    let saturated: i8 = large fit i8;
    let negative: i32 = -5;
    let nonnegative: u32 = negative fit u32;
    let fraction: f64 = 3.75;
    let whole: i32 = fraction fit i32;
    return small == contextual and saturated == 127
        and nonnegative == 0u32 and whole == 3 ? 0 : 1;
}
```

Program mevcut native backend'de 0 ile çıkar. VM kısıtı `*` (KI-026): aynı test,
tamsayı fit işlemi native sınırlaması yerine sardığı için 1 döndürür. Küçültülmüş
denetimde 500 fit i8 VM'de -12, -5 fit u32 4294967291 olur; native'de 127 ve 0
elde edilir. [Hata kaydına](../WIO_KNOWN_ISSUES.md) bakın; bu ikinci dil sözleşmesi
değil hatadır. Soneksiz 12, i8 bağlamında denetlenir. Genel `large`
değişkenini doğrudan i8'e atamak aynı işlem değildir. `fit`, 500'ü alt bayta
sarmak yerine açıkça 127'ye sınırlar. Sonlu kesirli sayı tamsayıya çevrilirken
kesir kısmı sıfır yönünde atılır.

## Aritmetik ortak tür

Mevcut ortak tür seçimi simetriktir; sol ve sağ operandı değiştirmek seçilen
türü değiştirmez:

| Operandlar | Ortak tür ve nedeni |
| --- | --- |
| Aynı sayısal tür | O tür; her durumda C benzeri i32 yükseltmesi yoktur |
| İşaretliliği aynı iki tamsayı | Daha geniş operandın türü |
| İşaretli ve işaretsiz tamsayı | İşaretlinin genişliği kesinlikle daha büyükse işaretli; değilse işaretsiz |
| f32 ve tamsayı | f32 |
| Operandlardan biri f64 | f64 |

Dolayısıyla i32+i64 i64; u32+i64 i64; i32+u32 ise u32 üretir. Seçilen tür
matematiksel değerin tam gösterimini garanti etmez: f32 her i64'ü tam saklayamaz.
Hassasiyet önemliyse f64'ü veya başka algoritmayı açıkça seçin. Pointer boyutlu
türler derleme hedefinde çözülür.

Bu tablodan atama kuralları çıkarmayın: ifadenin ortak türünü seçmek ile türü
yazılmış bir değişkene veya çağrıya dönüşümü kabul etmek farklı işlemlerdir.
Özellikle negatifler ve sınır değerleri mümkünse işaretli/işaretsiz karışımında
istenen sayı alanını açıkça belirleyin.

## fit ve ayrı cast sözleşmesi *

Mevcut sonlu sayısal `fit`, tamsayı hedefini kendi aralığına sınırlar. Negatif
işaretli değer işaretsize fit edilirse sıfır olur. Tamsayıdan kayan noktaya
dönüşüm yuvarlayabilir; her büyük tamsayıyı tam koruyamaz. Kayan nokta genişliğini
azaltmak da yuvarlayabilir. Gerektiğinde kaynak ifadeyi parantezleyin:
`(left + right) fit i32` yalnızca son operandı değil toplamı dönüştürür.

V1'in ayrı `cast` operatörü ve NaN/sonsuzluk, taşma ve istisnai dönüşümlerin tam
matrisi burada dondurulmuş değildir. Fit ile bit yeniden yorumlaması uydurmayın,
C++ tanımsız davranışını Wio özelliği saymayın veya enum dönüşümünü sayısal
sınırlama sanmayın. Bu ayrı işlemler için [enum/tür kurallarına](types.md) bakın.
Sıfıra bölme ve geçersiz dönüşüm, çağıranın sessizce yok sayacağı sıradan sentinel
değerler değildir.

## Sayısal kodu test etmek

İki operand sırasını, işaretli alt/üst sınırları, işaretsiz sınırları, sıfırı,
kesirleri ve istenen float hassasiyetini test edin. Native ile VM'i aynı girdilerle,
uygun yerde açıklanmış kayan nokta toleransıyla karşılaştırın. Uygulamalar arasında
türleri değişen benchmark farklı işler ölçer. Metinden sayı ayrıştırmak bir API
işlemidir; sayısal cast değildir. Mevcut hata sözleşmesi [yerleşik üye
referansında](builtins.md) bulunur.
