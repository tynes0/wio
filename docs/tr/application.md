# Application ve system yapıları

Application yaşam döngüsünü ve zamanlamayı sahiplenir; her kullanıcının entry
döngüsünü elle yazması gerekmez. Start başlatır, Update geçen saniyeyi alır,
Close kaynakları bırakır. Exit temizliği atlamak yerine yaşam döngüsü üzerinden
sonlandırma ister.

```wio
application CounterApp {
    frames: i32;

    fn Start() {
        self.frames = 0;
    }

    fn Update(delta: f64) {
        self.frames += 1;
        if (self.frames == 3) {
            self.Exit(0);
        }
    }

    fn Close() {
    }
}
```

## Zaman ve thread bağlılığı

Delta frame sayacı değil, geçen süredir. Native ve VM aynı geçen-saniye
sözleşmesini kullanır; ilk frame saat çözünürlüğünde sıfıra yuvarlanabilir.
Simülasyon varsayılan render FPS yerine delta kullanmalıdır. Gerçek saatin
farklı okumaları farklı girdidir; belirli simülasyon eşitliğini ölçerken sabit
delta/girdi izini yeniden oynatın.

Application host main executor'ı bağlar ve pompalar. Render/UI kodu sahibi
thread kısıtlarını korur. Worker'da çalışan handler main-affine native API'yi
çağırabileceğini varsayamaz.

## System ve aşamalar

System tekrar kullanılabilir yaşam döngüsü/update davranışını paketler.
Application kaynakları desteklenen handler sözleşmeleriyle enjekte edilir.
Aşama sırası normalize attribute kullanır: `[After(Physics)]` bağımlılık,
`[Fixed(60)]` sabit frekans, `[Main]` main bağlılığı belirtir. Döngü ve uyumsuz
kaynak erişimi belirsiz sıralama yerine tanı üretmelidir. Geleneksel
Start/Update/Close isimleri ve açık attribute'lar aynı modeli besler.

Çözümlenen türü `system` olan normal alanlar otomatik katılır. Türün daha sonra
bildirilmesi, başka dosyadan import edilmesi, realm içinde olması veya tür alias'ı
üzerinden kullanılması bunu değiştirmez. Sınıflandırma kısa ada değil gerçek türe
bakacaktır: başka realm'de aynı adlı system bulunması `Pulse` adlı component'i
system yapmaz. `resource alan: Tür;` alanı açık kaynak ödünç alma için görünür
yapar; alanın türü aynı zamanda system ise otomatik yaşam döngüsüne katılmayı
sürdürür. `system alan: Tür;` gerçek bir system türü ister. İki backend aynı
çözümlenmiş zamanlama ve yaşam döngüsünü kullanır; mevcut resource/system çift
rolü korunur.

Yaşam döngüsü handler'ları senkron, generic olmayan ve unit döndüren fonksiyonlardır.
Start/Close parametresizdir; Update parametresiz veya tek f64 delta alır.
Application tek update rolü taşır; tekrar rol hatadır. Normal alanlar varsayılan
mutable'dır. Sahip system alanı alan sırasıyla başlar, başarıyla başlayanların
ters sırasıyla kapanır. Aynı anda hazır aşamalar bildirim sırasını korur. Fixed
adım delta biriktirir; render frame'inde sıfır veya birden fazla kez çalışabilir.

`[Worker]` handler çalıştırma ayrılmıştır `*`; paralel update etkin değildir.
Mevcut kanonik scheduler sıralıdır. Yalnız attribute yüzeyinde türlü kaynak
enjeksiyonu `*` olarak sürer; bugünkü açık kaynak argümanları eski schedule
uyumluluk yazımını kullanır. Parametre adına göre enjeksiyon tahmin etmeyin.
Yerel birleşik schedule attribute'u aynı modülde daha önce bildirilmelidir;
import/ileri bildirim üzerinden birleşim `*` olarak sürer.

## Hata ve kapanış

Kısmi başlatma hatası edinilmiş kaynakları bırakmalıdır. Exit/Close native
kaynağı iki kez kapatamaz; bekleyen sahip iş için iptal/join politikası gerekir.
Windows DLL loader-time global initializer içinde thread başlatıp senkron
beklemeyin; yükleme sonrasında açık başlatma kullanın.

## Host entegrasyonu *

Tam application hosting, kaynak/zamanlama reflection'ı ve SDK backend eşitliği
doğrulanmaktadır. Döngüyü sahiplenen C++ host export edilen yaşam döngüsünü
açıkça sürmelidir; ikinci gizli Wio uygulama döngüsü de başlatmamalıdır.

## Yeniden kullanılabilir system sahiplenmek

```wio
system CounterSystem {
    ticks: i32;

    fn Update(delta: f64) {
        self.ticks += 1;
    }
}

application ThreeFrames {
    counter: CounterSystem;
    frames: i32;

    fn Update(delta: f64) {
        self.frames += 1;
        if (self.frames == 3) {
            self.Exit(self.counter.ticks == 3 ? 0 : 1);
        }
    }
}
```

Sahip olunan system yaşam döngüsüne ve otomatik update'e katılır; ikinci elle
yazılmış döngü isteyen ilgisiz object değildir. Kare hızı varsaymadan üç kare
sonra çıkar. Application ile açık Entry aynı executable'ın girişini birlikte
sahiplenemez. Birden çok kök application reddedilir.

## Sıra, sabit adım ve kaynaklar

Sabit simülasyon için Fixed(frequency) taşıyan ayrı handler; aşamalar için
After/Before bağımlılıkları kullanın. Main affinity belirtir. Sabit frekans
pozitif/sonlu olmalıdır. Render karesinde sıfır veya birden çok sabit adım olabilir;
sabit çağrıları render karesi saymayın. Eşit hazır aşamalar bildirim sırasını
korur; bağımlılık döngüleri ve bilinmeyen hedefler reddedilir.

Türlü kaynak parametresi alan adı eşleşince kendiliğinden inject edilmez.
Canonical attribute-only türlü injection ve Worker çalıştırma `*` durumundadır.
Eski açık schedule/resource sözdizimi uyumluluktur; ikinci önerilen application
modeli değildir. Özel host lifecycle/update çağırmalı ve async main'i pompalamalı;
üretilen application döngüsünü de ayrıca çalıştırmamalıdır. [SDK session örneği](sdk-hosting.md)
gizli döngü olmadan host'un yönettiği durumu gösterir.
