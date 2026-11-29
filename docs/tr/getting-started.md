# Kurulum ve ilk program

İndirme sayfasındaki dağıtımı kurun. Windows installer araç zincirini kurar;
portable arşiv ise denetiminizdeki bir dizine açılabilir. `bin`, `std`, `runtime`,
`sdk` ve sağlanan araç zincirini birlikte tutun. Yalnızca SDK header dosyaları
tam bir derleyici kurulumu değildir.

## Araç zincirini doğrulamak

<a id="install"></a>

Yeni terminal açıp şu komutları çalıştırın:

```sh
wio --version
wio --help
wio env status
wio env doctor
```

`wio` bulunamıyorsa paketin `bin` dizinini PATH'e ekleyin. Ortamı değiştirmeden
kabuğa özel kurulum seçeneklerini görmek için `wio env print --help` kullanın.
Mevcut Windows installer imzasızdır; resmi kaynağı ve yayımlanan SHA-256
değerlerini doğrulayın. Hash uyuşmazlığı gösterir, yayıncı kimliğini doğrulamaz.

## Tek dosya çalıştırmak

<a id="run"></a>

`hello.wio` dosyasını kaydedin:

```wio
use std::console as console;

fn Entry() -> i32 {
    console::PrintLine!("Hello from Wio.");
    return 0;
}
```

```sh
wio file check hello.wio
wio file run hello.wio
```

`check` programı çalıştırmadan analiz eder. `run` derleyip çalıştırır. `PrintLine`
hata döndürebilir; `!` çağrısı Result değerini açıkça açar ve hata durumunda panic
üretir. Kurtarılabilir G/Ç hatalarında bu kısayolu seçmeden [hatalar](errors.md)
bölümünü okuyun.

## Proje başlatmak

```sh
wio project new --help
wio project check
wio project build
wio project run
wio project run --backend vm
```

Projeyi `project new --help` içinde gösterilen şablon ve seçeneklerle oluşturun;
komutları manifest dizininde çalıştırın. `project check`, manifest içindeki entry,
hedef, import ve include ayarlarını kullanır; C++ bağımlılıklarını derlemez.
Varsayılan yürütme native'dir. VM seçimi dilin anlamını değil yürütmeyi değiştirir.
Native bağımlılık varsa ilk VM derlemesi bir köprü gerektirebilir.

## Argüman geçirmek ve yeniden derlemek

`--` sonrasındaki argümanlar Wio'ya değil programa aittir:

```sh
wio project run -- --name Ada
wio project run --backend vm --rebuild
```

Argüman gereken uygulamada `Entry(args: string[])` kullanın. Araç zinciri
değiştirildiğinde eski üretilmiş entry bytecode'unun yenilenmesi gerekiyorsa
yeniden derleme uygundur. Üretilmiş C++ dosyalarını kaynak dizinine kopyalamayın.

Ardından [projeler](projects.md), [fonksiyonlar](functions.md) ve [backend](backends.md)
bölümlerine geçin.
