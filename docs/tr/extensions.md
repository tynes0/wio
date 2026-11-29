# Extension yapıları

Extension, component yerleşimine metot veya object kimliği eklemeden üye benzeri
işlemler sunar. Derleyici `value.Method()` çağrısını açık alıcılı seçilmiş haricî
işleve dönüştürür.

```wio
component Counter {
    public value: i32;
}

extension CounterOps for Counter {
    public view fn Read() -> i32 {
        return self.value;
    }

    public ref fn Add(amount: i32) -> i32 {
        self.value += amount;
        return self.value;
    }
}

fn Entry() -> i32 {
    mut counter = Counter(7);
    counter.Add(5);
    return counter.Read() == 12 ? 0 : 1;
}
```

## Alıcı sözleşmesi

`view` salt okunur erişim sağlar. `ref` yazılabilir alıcı depolaması ister ve
çağıranın component'ini değiştirebilir. Ödünç alan döndürmek alıcının yaşam
süresini uzatmaz. Değer dönüşlü işlem gizli yazılabilir alias değil değer üretir.
Native extension dahil overload ve generic özelleştirme backend indirgemesinden
önce seçilir.

## Ad çözümleme ve isim

Extension adı bir bildirimi tanımlar; kullanıcının oluşturması gereken örnek
değildir. Mevcut sözdizimi adı korur. Önerilmiş isimsiz `extension for Type`
kolaylığı tasarım notudur; dondurulmuş genel sözdizimi değildir. Import görünürlüğü
ve belirsizlik korunur; backend önce hangisini üretti diye rastgele seçim yapılamaz.

## Native extension

C++ POD referansı alan serbest native fonksiyon uyumlu component extension'ı
olarak sunulabilir. Bağlama native sembolü ve alıcı ABI'sini kaydeder; serbest
fonksiyonu C++ üyesiymiş gibi göstermez. Salt okunur/yazılabilir referans,
pointer/null ve lifetime kuralları geçerliliğini korur.

Std span/vector metotları, bildirimleri öyle belirtiyorsa bu modeli kullanır.
Std tarayıcısı somut sahibi ve alıcı belirteçlerini gösterir; her kolaylık
işleminin yerinde değişiklik yaptığını varsaymak yerine bunlara bakın.
