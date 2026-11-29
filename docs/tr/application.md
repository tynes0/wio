# Application ve system yapıları

Application yaşam döngüsünü ve zamanlamayı sahiplenir; her kullanıcının entry
döngüsünü elle yazması gerekmez. Start başlatır, Update geçen saniyeyi alır,
Close kaynakları bırakır. Exit temizliği atlamak yerine yaşam döngüsü üzerinden
sonlandırma ister.

```wio
application CounterApp {
    resource frames: i32;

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

## Hata ve kapanış

Kısmi başlatma hatası edinilmiş kaynakları bırakmalıdır. Exit/Close native
kaynağı iki kez kapatamaz; bekleyen sahip iş için iptal/join politikası gerekir.
Windows DLL loader-time global initializer içinde thread başlatıp senkron
beklemeyin; yükleme sonrasında açık başlatma kullanın.

## Host entegrasyonu *

Tam application hosting, kaynak/zamanlama reflection'ı ve SDK backend eşitliği
doğrulanmaktadır. Döngüyü sahiplenen C++ host export edilen yaşam döngüsünü
açıkça sürmelidir; ikinci gizli Wio uygulama döngüsü de başlatmamalıdır.
