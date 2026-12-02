# Nullable akış ve güvenli erişim

Null olabilmek türün parçasıdır; her tür için geçerli bir boş değer değildir.
`Box?` nullable bir object handle'dır. `string`, `text`, sayısal değerler ve sıradan
componentler boş veya varsayılan başlatılmış olabilseler de nullable olmazlar.
Desteklenen nullable hedefler için [türlere](types.md), varsayılan değerler için
[değişkenlere](variables.md) bakın.

## Null olmayan bir yol oluşturmak

```wio
object Score {
    public points: i32;

    OnConstruct(points: i32) {
        self.points = points;
    }

    public fn Value() -> i32 {
        return self.points;
    }
}

fn Read(value: Score?) -> i32 {
    if (value == null) {
        return -1;
    }

    return value.points;
}

fn Double(value: i32) -> i32 {
    return value * 2;
}

fn Entry() -> i32 {
    let missing: Score? = null;
    let scores: Score?[] = [Score(21), null];
    let first = scores[0];
    let transform: (fn(i32) -> i32)? = Double;
    if (first != null and transform != null) {
        return transform(first.points) == 42 and Read(missing) == -1 ? 0 : 1;
    }

    return 2;
}
```

Program 0 ile çıkar. Erken return, Read içindeki null yolunu ortadan kaldırır.
`and` sağ tarafı yalnızca sol koşul başarılıysa çalışır; callable çağrıdan hemen
önce denetlenir. Bu kanıttan önce transform'u çağırmak
veya doğrudan missing.Value() çağırmak reddedilmelidir.

`and`, iki başarılı operandın garantilerini birleştirir. `or` doğru dalında
yalnızca iki alternatifin ortak garantileri kalır; yanlış dalında iki null
kontrolünün de yanlış olduğu kanıtlanabilir. `not` yolları ters çevirir. Aynı
bilgiler `if`/`else`, erken-return guard'ları, kısa devrenin sağ operandı, koşullu
ifadeler ve `while` gövdesinde kullanılır. Null olmadığı kanıtlanan object handle
üzerinde method çağrısının yanında doğrudan alan okuma/yazma da çalışır;
görünürlük ve readonly kuralları değişmez. KI-025 ve KI-028'in özgün kaynakları
[hata kaydında](../WIO_KNOWN_ISSUES.md) regresyon örnekleri olarak korunur.

## Parantez, neyin nullable olduğunu değiştirir

`(view i32)?` isteğe bağlı salt okunur borrow demektir. `(fn(i32) -> i32)?`
nullable i32 döndüren fonksiyon değil, isteğe bağlı çağrılabilir değerdir.
`Score?[]`, elemanları null olabilen dizidir; nullable dizi handle'ı değildir.
Dinamik dizi handle'ı `i32[]?` yazılarak nullable hâle gelmez.

Nullable borrow mevcut olduğunda yine canlı bir hedefe ihtiyaç duyar. Null
olmayan opaque, native kaynağın daha önce kapatılmadığının kanıtı değildir.
Bunlar null denetimine ek yaşam süresi ve canlılık yükümlülükleridir.

## Kararlı bir yerel değeri daraltmak

Daraltmadan önce dizi elemanını yerel değişkene alın. `scores[index]` üzerindeki
bir denetimin sonraki her indeksli erişimi güvenli yaptığını varsaymayın: indeks,
koleksiyon veya alias'lar değişebilir. Tekrarlanan fonksiyon çağrıları da aynı
kararlı değer değildir. Sonucu bir kez saklayın, denetleyin ve o değişkeni kullanın.

Atama, nullable değişkenin kanıtını geçersiz kılar. Dal birleşiminde garanti tüm
devam eden yollarda geçerli olmalıdır; dal veya döngüdeki atama eski bilgi kümesini
geri yükleyerek yok sayılamaz. Keyfi çağrılar, capture/ref erişimi olabilen hücreler
dahil mutable bağlamalar ve global değişkenlerin kanıtlarını temkinli olarak
geçersiz kılar. Kararlı bir `let` kopyası alın veya çağrıdan sonra yeniden denetleyin.
Kanıtı kullanıma yakın tutun; denetlenmeyen değişim veya eşzamanlama boyunca
geçerli saymayın. Referans,
tüm program alias analizini veya guard'ın bağımsız olarak yok edilen native
karşılığı canlı tutacağını vaat etmez.

## Null, None ve hata farklıdır

Mevcut `Dict<string, Score?>` içinde başarılı arama null içerebilir. `Get(key)`
None döndürürse anahtar yoktur; Some(null), anahtarın null değeriyle mevcut
olduğunu söyler. Bunlar iki bağımsız karardır. Boş string de sıradan başka bir
değerdir; bu iki durumdan biri değildir.

V1'in [Result-first geçişi](errors.md), standart hata API'lerini değiştirir;
null olan bir değer ile başarısız arama arasındaki farkı kaldırmaz. Option,
kullanıcının açıkça seçtiği isteğe bağlı değer koleksiyonu olarak kalır.
`!`/`?` kontrollü çağrıları genel nullable dereference operatörleri değildir.

## Geçersiz ve sınır durumları

Kanıt olmadan nullable yerel değere erişmek, null olmayan object'e null atamak,
türe tekrarlı `??` soneki eklemek veya componenti nullable object saymak
reddedilir. Geçerli null guard; görünürlük, receiver değiştirilebilirliği veya
borrow yaşam süresi denetimini kaldırmaz. Kalan çapraz özellik yaşam süresi ve
backend doğrulama işleri [durumda](status.md) `*` ile işaretlidir; desteklenmeyen
durumlar native ve VM'de sessizce farklı anlamlar edinmemelidir.
