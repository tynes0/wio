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
