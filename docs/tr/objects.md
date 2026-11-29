# Object ve yaşam döngüsü

Object kimlik ve yönetilen yaşam süresi taşır. Wio intrusive referans sayımı
kullanır: handle nesneyi canlı tutar; handle kopyası aynı nesneyi paylaşır.
Bu, component değer depolamasının kopyalanmasından farklıdır.

```wio
object Counter {
    private value: i32;

    OnConstruct(value: i32) {
        self.value = value;
    }

    public fn Increment() {
        self.value += 1;
    }

    public fn Read() -> i32 {
        return self.value;
    }
}

fn Entry() -> i32 {
    let first = Counter(4);
    let second = first;
    second.Increment();
    return first.Read() == 5 ? 0 : 1;
}
```

## Görünürlük ve self

Örnek ve kütüphane API'sinde görünürlüğü açık yazın. Object üyeleri varsayılan
olarak private'dır; public metot tasarlanan erişim sınırıdır. `self` etkin
alıcıdır. Yerel `let` handle yeniden atanamaz; ancak izin verilen metotlarla
değiştirilebilir nesne durumuna erişebilir.

## Yaşam süresi

Son sahip handle bırakılınca nesne yok edilir. Native kaynak tam bir kez
bırakılmalıdır. Açık close/dispose, wrapper nesne ölmeden kaynak kullanımını
bitirebilir. Wio wrapper canlıyken native motor kaynağı geçersizleştirebilir;
wrapper kimliği native eşin kullanılabilir olduğunu kanıtlamaz. Canlılık
koruması bağlama sözleşmesinin parçasıdır.

## Döngüsel referanslar

Referans sayımı tek başına sahiplik döngülerini toplamaz. Birbirine sahip iki
nesne, dış handle'lar yok olduktan sonra sayaçlarını sıfırın üzerinde tutabilir.
Uygun sahip olmayan ilişki veya açık sökümle döngüyü kırın; tracing garbage
collector bulunduğunu varsaymayın. Borrow genel weak-reference mekanizması
değildir; gösterdiği değerden uzun yaşayamaz.

## Kalıtım ve kimlik

Bildirilmiş taban/interface ilişkileri dinamik çağrı ile `is`/`fit` işlemlerini
belirler. Aynı nesnenin interface görünümü kimliğini korur. Benzer alanlı bir
component oluşturmak taban sınıf ilişkisi yaratmaz. Çağrı ve temizlik için
[interface](interfaces.md) ve [sahiplik](memory.md) bölümlerine bakın.

## Kurulum ve erişim matrisi

| Bildirim | Anlamı |
| --- | --- |
| OnConstruct(parameters) | Instance'ı başlatır; argümanlar/varsayılanlar erişilebilir constructor'ı seçer |
| OnDestruct() | Parametresiz, unit dönüşlü temizlik; elle tekrarlanan sıradan Close çağrısı değil |
| public üye | Public receiver sözleşmesinden erişilebilir |
| protected üye | Bildiren/türeyen uygulamaya açıktır; keyfî çağırana değil |
| private üye | Bildiren türün uygulama ayrıntısı |
| const üye | Derleme zamanı değeri; genel static mutable alan veya static method değil |

Alan varsayılanları constructor gövdesi self'i kullanmadan önce ilk durumu kurar.
Varsayılan başlatma, zorunlu constructor'ın argümanlarını uydurmaz. Public alan
sonradan doldurulabilse bile erişilemeyen constructor erişilemez kalır.
GenerateCtors/NoDefaultCtor desteklenen üretilmiş constructor'ları yönetir;
kaynak invariant'larını aşma izni vermez.

```wio
object Base {
    protected score: i32 = 10;
    private secret: i32 = 2;

    public fn Secret() -> i32 {
        return self.secret;
    }
}

[From(Base)]
object Player {
    public fn Score() -> i32 {
        return self.score + super.Secret();
    }
}

fn Entry() -> i32 {
    let player = Player();
    return player.Score() == 12 ? 0 : 1;
}
```

Program 0 ile çıkar. Entry'den player.score/secret erişimi yasaktır. Super,
kalıtılan uygulama bağlamını seçer; ikinci bağımsız object değildir. Bir object
tabanı ve bildirilen interface'ler nominal ilişkiyi oluşturur; birden çok object
tabanı, component kalıtımı ve Final'dan türeme reddedilir. Final method kısıtları
override'larda da geçerlidir. Tam kurulum sırası/hata yolu doğrulaması `*`
durumundadır; C++ initializer-list sözdizimi ima edilmez.

## Belirli yaşam döngüsüyle yok etme

İç kapsamdan çıkmak yalnızca o kapsamın sahip handle'ını bırakır. Dış handle
object'i tutuyorsa OnDestruct henüz çalışmamıştır. Son sahiplik bittiğinde
temizlik bir kez çalışır; kendi lifecycle'ı olan componentin kopyası ise bağımsız
component yaşam süreleri oluşturur. Destructor argüman alamaz, içerik döndüremez
ve askıya alınamaz. Temizliği exception atmadan yapın; kurtarılabilir kapatma
hatasında yaşam süresi bitmeden açık Result döndüren Close kullanın. Destructor'ı
elle çağırıp normal sahiplik temizliğinin aynı kaynağı tekrar bırakmasına izin vermeyin.
