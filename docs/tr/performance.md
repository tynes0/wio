# Performans ve derleme maliyeti

Çalışma süresi, bellek ve derleme süresini ayrı ölçün. Hızlı compiler hızlı
programı; küçük executable düşük peak belleği kanıtlamaz. Wio'nun hedefi tek
sentetik sayı değil dengeli ve öngörülebilir maliyettir.

## Maliyetin yerini bulmak

Derleme; lexer/parser, anlamsal analiz, Typed WIR, Lowered WIR, backend üretimi
ve gerekli native hazırlık/derleme/link adımlarını içerir. Sıcak native-adapter
hit'i yine dependency preprocessing ve toolchain sorgusuna zaman harcayabilir.
Bunları object derlemeden ayrı raporlayın.

Runtime işinde hesaplama, indisleme, allocation, biçimlendirme, buffer büyütme ve
G/Ç'yi ayırın. Ondalık string append eden Mandelbrot saf kayan nokta benchmark'ı
değildir. Farkın tümünü aritmetiğe bağlamadan hesaplama-only checksum yolu ve
ayrı byte/dosya çıktı yolu ölçün.

## Eşdeğer programları karşılaştırmak

Wio/C++/C#/Python'da aynı iş, gösterim, flag, taşma/float sözleşmesi ve gözlemlenen
checksum kullanın. Isınmayı ölçüm dışında tutun; zamanlanan işin sabit katlama
veya silmeyle yok olmamasını sağlayın. Native ve VM için ayrı son tekrarlar alın.
Seçilmiş en iyi örnek yerine medyan, yayılım, örnek sayısı ve ortamı verin.

Milisaniyelik işler çok native örnek isteyebilir. Her VM koşusu uzunsa daha az
örnek kullanılabilir; farkı raporlayın. Arka plan yükü, saat çözünürlüğü, CPU
frekansı, ısı, cache/page fault, zamanlama ve managed JIT/GC yayılımı etkileyebilir.
Gürültülü koşu küçük hız kazanımının nitelikli kanıtı değildir.

## Bellek

Duvar saati yanında allocation, kopyalanan byte, boş kapasite, canlı/peak depolama
ve sahiplik trafiğini izleyin. Ufak hesap kazancı için dev buffer'ı süresiz tutmayın.
Process RSS ile allocation sayısı farklıdır; aynı metrikleri karşılaştırın.

## Sonuçlar ve hedefler *

Ağır native, JIT'siz VM ve build-time pass'leri geliştirilmektedir. Uygun native
işlerde C++'a yakın ek maliyet hedeftir; her API/program için garantili yüzde
değildir. Eski mühendislik ölçümleri asıl iş/ortamıyla korunur; güncel v1
benchmark'ı diye yeniden etiketlenmez. Birleştirilmiş doğrulanmış v1 karşılaştırma
panosu `*` olarak sürer.

JIT v1 sonrası yöndür; bugünkü her VM darboğazının tek açıklaması değildir.
İki backend önce doğruluğu korumalıdır. [Testler](testing.md) bölümüne bakın.
