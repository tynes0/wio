# Tanılar ve hata kodları

Tanı; aşama, kod, kaynak aralığı ve red sebebini belirtir. Runtime hatasını
ilgisiz frontend uyarısını kapatarak düzeltmeyin. Kaynaktan çıkarılmış tam kod
kataloğu [İngilizce mühendislik kod envanterinde](https://github.com/tynes0/wio/blob/main/docs/WIO_ERROR_CODES.md) korunur; referans
yenilenirken kodlar yeniden numaralanmaz.

## Aşamayı belirlemek

| Yüzey | Anlam |
| --- | --- |
| Lexer/parser | Geçersiz karakter, literal durumu veya sözdizimi |
| Anlamsal analiz | Ad, tür, overload, görünürlük, lifetime veya sözleşme reddi |
| Typed/Lowered WIR | Çözülmüş yapının/IR değişmezinin gösterilememesi veya doğrulanamaması |
| Bytecode doğrulama | Bozuk/uyumsuz bytecode veya sahiplik metadata'sı |
| VM runtime | Yürütme, native giriş, sınır veya seçili politika hatası |
| C++ compiler/linker | Native template/header/sembol/toolchain hatası |
| SDK/modül | ABI/capability, export, generation veya sahiplik uyuşmazlığı |

## Örnek kodlar

WVM1008 sonlu VM instruction bütçesinin bittiğini bildirir. WIR2302/2303 unary/
binary Typed WIR indirgeme hatalarını belirtir; analizden geçmek sonraki
indirgemeyi kanıtlamaz. Elle yazılmış bytecode sahiplik metadata hatası, fixture'da
düzeltilmelidir; verifier zayıflatılmaz. Programın davranışını değiştirmeden
somut kodu ve kaynak koşulunu araştırın.

## Sorun bildirmek

Tam kod/mesajı, kaynak konumunu, komut/backend'i, toolchain'i ve küçük örneği
ekleyin. Result domain/code/native-code alanlarını koruyun. Editör ile terminal
farklı hata gösteriyorsa önce çözülmüş manifest, executable yolu ve argümanı karşılaştırın.

## Ortak tanılar *

Tam compiler/runtime/logger kod geçişi, daha iyi not/fix-it ve ortak yerelleştirilmiş
tanı arayüzü ayrı iştir. Kodsuz mevcut mesaja doküman üzerinden hayali sabit kod
atanmaz. İngilizce/Türkçe açıklamalar kimliği çevirmeden aynı sabit kodu paylaşır.
