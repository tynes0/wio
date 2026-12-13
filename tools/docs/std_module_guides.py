"""Reviewed module-level contracts for the current source-aligned reference.

These are not future API renames. Declaration signatures come from source;
module prose explains how to choose and use the family.
"""

# name: (English purpose, Turkish purpose, English boundary, Turkish boundary)
GUIDES = {
    'algorithms': (
        'Sequence queries and transformations: predicates, search, filtering, mapping, reduction, grouping and numeric accumulation.',
        'Dizi sorgu ve dönüşümleri: koşullar, arama, filtreleme, map, reduce, gruplama ve sayısal toplama.',
        'Predicate callbacks receive the declared element type. A transformation returning an array allocates a result rather than mutating the source unless its signature says otherwise. Current Find/First/Last return contracts are preserved; not all are Result APIs.',
        'Koşul callback\'i bildirilen eleman türünü alır. Dizi döndüren dönüşüm, imza aksini söylemedikçe kaynağı değiştirmek yerine sonuç ayırır. Mevcut Find/First/Last dönüşleri korunur; hepsi Result değildir.'),
    'assert': (
        'Assertions and explicit failures for invariants, tests, numeric tolerance, sequences and container expectations.',
        'Değişmezler, testler, sayısal tolerans, diziler ve koleksiyon beklentileri için assertion ve açık hata işlemleri.',
        'A failed assertion stops the operation; it is not recoverable validation of external input. Near comparisons express an application tolerance, not permission to conceal a backend precision bug.',
        'Başarısız assertion işlemi durdurur; dış girdinin kurtarılabilir doğrulaması değildir. Near uygulama toleransıdır; backend hassasiyet hatasını gizleme izni değildir.'),
    'async': (
        'Shared coroutine/task handles, polling, cancellation, executor selection, structured scopes, channels and main-thread dispatch.',
        'Paylaşılan coroutine/task handle, poll, iptal, executor seçimi, yapısal kapsam, kanal ve main-thread yönlendirme.',
        'Pending is not a default T. Poll never waits; Block/WaitFor can block the caller. Existing u64 timer/timeout parameters are milliseconds. Native blocking work is cancelled cooperatively. Option-returning timeout compatibility APIs remain current.',
        'Pending varsayılan T değildir. Poll beklemez; Block/WaitFor çağıranı bloklayabilir. Mevcut u64 timer/timeout birimi milisaniyedir. Native blocking iş işbirlikli iptal edilir. Option timeout uyumluluk API\'leri bugün korunur.'),
    'attribute': (
        'Public compile-time declarations for attribute targets, retention, policy, composition, validation, derivation and behavioral phases.',
        'Attribute hedefi, retention, politika, birleştirme, doğrulama, türetme ve davranış aşamaları için genel compile-time bildirimler.',
        'These declarations describe compiler-owned contracts, not runtime implementations. Respect target/conflict/order constraints. Around is synchronous and proceed cannot escape; async around is rejected.',
        'Bildirimler runtime uygulaması değil compiler sözleşmesidir. Hedef/çakışma/sıra kısıtlarına uyun. Around senkrondur ve proceed kaçamaz; async around reddedilir.'),
    'benchmark': (
        'Monotonic timing, observable input/output sinks, calibration, statistics, process-memory observations and benchmark report construction.',
        'Monoton zamanlama, gözlemlenebilir girdi/çıktı, kalibrasyon, istatistik, process bellek gözlemi ve benchmark raporu üretimi.',
        'Distinguish process RSS from live allocations and CPU time from wall time. Missing counters are unavailable, not zero. Calibrated/statistical output still needs correctness and environment qualification.',
        'Process RSS ile canlı allocation, CPU ile duvar saatini ayırın. Eksik sayaç sıfır değil kullanılamazdır. Kalibrasyon/istatistik çıktısı yine doğruluk ve ortam doğrulaması ister.'),
    'bigint': (
        'Arbitrary-size signed integer values represented through normalized decimal data, with arithmetic, comparison and text conversion.',
        'Normalize ondalık veriyle gösterilen keyfi büyüklükte işaretli tamsayı, aritmetik, karşılaştırma ve metin dönüşümü.',
        'Use the declared parse/divide failure contract instead of fixed-width overflow assumptions. This is an integer facility, not arbitrary-precision floating point.',
        'Sabit genişlik taşma varsayımı yerine parse/divide hata sözleşmesini kullanın. Bu tamsayı aracıdır; keyfi hassasiyetli kayan nokta değildir.'),
    'binary': (
        'Framed binary payload encoding and decoding with explicit byte counts and validation.',
        'Açık byte sayıları ve doğrulamayla çerçeveli binary payload kodlama/çözme.',
        'A frame is a wire format, not a raw dump of component memory. Decode validates its envelope before returning a payload; preserve its error result.',
        'Frame, component belleğinin ham kopyası değil veri biçimidir. Decode payload öncesi zarfı doğrular; hata sonucunu koruyun.'),
    'buffer': (
        'Resizable byte storage, cursor-based reads/writes, little-endian integers and owner/generation-checked reusable pools.',
        'Büyüyebilir byte depolama, cursor tabanlı okuma/yazma, little-endian tamsayı ve owner/generation denetimli pool.',
        'Core types are declared under std::heap with aliases elsewhere. Count, capacity and position differ. Returning a pool handle ends that rental; an old generation cannot access a reused slot. Try APIs remain current until the std migration.',
        'Çekirdek türler std::heap altında, takma adlar diğer kapsamlardadır. Count, capacity, position farklıdır. Handle iadesi kiralamayı bitirir; eski generation yeni slot\'a erişemez. Try API geçişe kadar korunur.'),
    'builders': (
        'String assembly and binary reader/writer helpers with explicit endian, variable-integer and length-prefixed data operations.',
        'String oluşturma ve açık endian, değişken tamsayı, uzunluk önekli veri işlemleriyle binary reader/writer yardımcıları.',
        'Use reserve/append to reuse storage when assembling many pieces. Reader position advances only according to the operation contract; truncated input must not be treated as a valid zero value. String and byte construction are different workloads.',
        'Çok parça oluştururken reserve/append ile depolamayı kullanın. Reader konumu işlem sözleşmesine göre ilerler; kesik girdi geçerli sıfır sayı sayılmaz. String ve byte oluşturma farklı iş yüküdür.'),
    'chars': (
        'Byte/ASCII character classification, case conversion and digit decoding/creation.',
        'Byte/ASCII karakter sınıflandırma, harf dönüşümü ve basamak çözme/oluşturma.',
        'A char is not a Unicode grapheme. Use unicode/text for scalar or grapheme-aware operations. Digit/base boundaries follow the declared conversion helper.',
        'Char Unicode grapheme değildir. Skaler/grapheme işlemi için unicode/text kullanın. Basamak/taban sınırında somut dönüşüm yardımcısının sözleşmesi geçerlidir.'),
    'collections': (
        'Convenience aliases and functions for arrays, hash/ordered dictionaries, tuples, queues and sets.',
        'Dizi, hash/sıralı sözlük, tuple, kuyruk ve set için kolaylık takma adları ve fonksiyonlar.',
        'Names ending in ed/Clone commonly produce a copy; inspect the exact signature. Do not assume ordered and unordered traversal agree. Current Get/At/TryGet variants retain distinct failure contracts.',
        'ed/Clone adlı işlemler çoğunlukla kopya üretir; somut imzayı inceleyin. Sıralı ve sırasız dolaşımın aynı olduğunu varsaymayın. Get/At/TryGet farklı hata sözleşmesini korur.'),
    'compression': (
        'Run-length encoding and decoding of byte payloads.',
        'Byte payload için run-length kodlama ve çözme.',
        'RLE is effective for repeated runs, not a universal compression win. Decoding must validate encoded lengths; compressed data is not trusted merely because it is binary.',
        'RLE tekrar eden dizilerde faydalıdır; her veride küçülme garantisi değildir. Decode uzunlukları doğrulamalıdır; binary olması güvenilir girdi yapmaz.'),
    'concurrency': (
        'Mutexes, condition variables, atomic integers, native threads, channels and future/promise coordination.',
        'Mutex, condition variable, atomik tamsayı, native thread, kanal ve future/promise eşgüdümü.',
        'Synchronization primitives own native state and need correct shutdown order. A notification is not the protected predicate. Shared object state is not synchronized by its reference count.',
        'Eşzamanlama araçları native durum taşır ve doğru kapanış sırası ister. Bildirim korunan koşulun kendisi değildir. Object durumu referans sayacıyla eşzamanlanmaz.'),
    'config': (
        'INI configuration parsing, lookup, modification and writing.',
        'INI yapılandırma ayrıştırma, arama, değiştirme ve yazma.',
        'The current format is INI, not a TOML/YAML parser. Read the lookup missing-value contract. Use explicit filesystem Result handling when loading/saving the produced text.',
        'Mevcut biçim INI\'dir; TOML/YAML parser değildir. Eksik değer arama sözleşmesine bakın. Metni yüklerken/kaydederken dosya sistemi Result hatalarını ele alın.'),
    'console': (
        'Console output/input, formatting, terminal properties, cursor/window control, key events and structured status errors.',
        'Konsol çıktı/girdi, biçimlendirme, terminal özellikleri, cursor/pencere denetimi, tuş olayları ve yapısal status hataları.',
        'Terminal capabilities vary by platform and redirection. PrintLine returns Result; Raw/status/Try/Result-suffixed compatibility layers are not interchangeable. Clear is terminal control, not shell command execution.',
        'Terminal yeteneği platforma ve yönlendirmeye bağlıdır. PrintLine Result döndürür; Raw/status/Try/Result uyumluluk katmanları eşdeğer değildir. Clear terminal denetimidir; shell komutu çalıştırmak değildir.'),
    'convert': (
        'Typed numeric/boolean parsing, base formatting and generic value-to-string conversion.',
        'Türlü sayı/boolean ayrıştırma, taban biçimlendirme ve generic değerden string dönüşümü.',
        'Parsing is not the numeric fit operator. Inspect the current checked/direct return type and base argument. Generic ToString is source-defined; not every user type gains an intrinsic member automatically.',
        'Ayrıştırma sayısal fit değildir. Mevcut checked/doğrudan dönüşü ve taban argümanını inceleyin. Generic ToString kaynak tanımlıdır; her kullanıcı türü otomatik yerleşik metot kazanmaz.'),
    'csv': (
        'CSV field quoting, record parsing and writing.',
        'CSV alan tırnaklama, kayıt ayrıştırma ve yazma.',
        'Separators and quoted embedded newlines are format data, not safe split points. Parse preserves its declared error contract; do not substitute a naive Split for quoted CSV.',
        'Ayırıcı ve tırnak içi satır sonu biçimin parçasıdır; güvenli bölme noktası değildir. Parse hata sözleşmesini korur; tırnaklı CSV yerine basit Split kullanmayın.'),
    'encoding': (
        'Hex, Base64 and URL byte-string encoding/decoding.',
        'Hex, Base64 ve URL byte-string kodlama/çözme.',
        'Encoding is not encryption or Unicode normalization. Invalid encoded input must use the decoder\'s failure path. URL escaping is not a complete URI parser.',
        'Kodlama şifreleme veya Unicode normalizasyonu değildir. Bozuk girdi decoder hata yoluna gider. URL escape tam URI parser değildir.'),
    'environment': (
        'Process/user environment lookup, mutation, PATH management and conventional user/application directories.',
        'Process/kullanıcı ortamı arama, değiştirme, PATH yönetimi ve standart kullanıcı/uygulama dizinleri.',
        'Process environment and persistent user environment differ; changes need not affect an existing unrelated shell. Preserve missing-value and OS failure distinctions. Do not overwrite unrelated PATH entries.',
        'Process ortamıyla kalıcı kullanıcı ortamı farklıdır; değişiklik açık ilgisiz terminale yansımayabilir. Eksik değer ile OS hatasını ayırın. İlgisiz PATH kayıtlarını ezmeyin.'),
    'event': (
        'Event data with handled/reset state and optional typed-erased payload/context.',
        'Handled/reset durumu ve isteğe bağlı tür silmeli payload/context taşıyan olay verisi.',
        'HasPayload/HasContext describe presence, not an arbitrary successful type cast. Clearing payload/context releases their stored values according to normal ownership.',
        'HasPayload/HasContext varlığı belirtir; keyfi tür dönüşümünün başarısını değil. Payload/context temizlemek saklı değeri normal sahiplik kurallarıyla bırakır.'),
    'fs': (
        'Filesystem queries, text/line I/O, directory traversal, copying/moving/atomic replacement and asynchronous file operations.',
        'Dosya sistemi sorgusu, metin/satır G/Ç, dizin dolaşma, kopyalama/taşıma/atomik değiştirme ve asenkron dosya işlemleri.',
        'Use Result-returning operations for recoverable OS errors. RemoveAll is recursive and destructive. Ensure-parent helpers change directory state; raw/Or compatibility fallbacks can hide missing-file distinctions. Async portable I/O uses a bounded worker backend, not guaranteed kernel-native completion.',
        'Kurtarılabilir OS hatasında Result kullanın. RemoveAll recursive ve yıkıcıdır. Ensure-parent dizin durumunu değiştirir; raw/Or uyumluluk yedekleri eksik dosya ayrımını gizleyebilir. Portable async G/Ç sınırlı worker kullanır; kernel-native completion garantisi değildir.'),
    'geometry': (
        'Point, size, rectangle and color values with containment/intersection and RGBA packing helpers.',
        'Point, size, rectangle ve color değerleri; içerme/kesişim ve RGBA paketleme yardımcıları.',
        'Geometry values are not native raylib types merely because fields look alike. Check component/native identity, coordinate and channel types before binding another library.',
        'Alanları benziyor diye geometry değeri native raylib türü olmaz. Başka kütüphaneye bağlarken component/native kimlik, koordinat ve kanal türünü denetleyin.'),
    'hash': (
        'Fast FNV-1a hashing and SHA-256 digest/text output.',
        'Hızlı FNV-1a hash ile SHA-256 digest/metin çıktısı.',
        'Hash defaults to FNV-1a for lookup; it is not cryptographic integrity/authentication. Use the distinct SHA-256 API when that digest is required. A digest alone does not establish publisher identity.',
        'Hash arama için varsayılan FNV-1a kullanır; kriptografik doğrulama değildir. Gerektiğinde ayrı SHA-256 API kullanın. Digest tek başına yayıncı kimliği kurmaz.'),
    'heap': (
        'Managed boxes for storing and accessing a value through heap-backed identity.',
        'Değeri heap destekli kimlikle saklayıp erişmek için yönetilen box.',
        'Copying a Box handle and cloning its payload are different operations. Ref/view borrowing still cannot escape beyond valid storage lifetime. Use buffer/pool for bulk bytes rather than boxing each byte.',
        'Box handle kopyası ile payload klonlamak farklıdır. Ref/view borrow geçerli depolama süresini aşamaz. Toplu byte için her byte\'ı box yapmak yerine buffer/pool kullanın.'),
    'io': (
        'Native file handles, open modes, byte/text reads and writes, cursors and structured I/O errors.',
        'Native file handle, açma modları, byte/metin okuma-yazma, cursor ve yapısal G/Ç hataları.',
        'Ownership distinguishes Attach/Release/Close. A short read and EOF are not always OS errors; inspect the declared byte count/status. Binary bytes should not be round-tripped through numeric string formatting.',
        'Sahiplik Attach/Release/Close ayrımı yapar. Kısa okuma ve EOF her zaman OS hatası değildir; byte sayısı/status\'a bakın. Binary byte\'ı sayı string\'inden geçirip geri çevirmeyin.'),
    'iterator': (
        'Callback-based map/filter/fold/search operations over supported sequences.',
        'Desteklenen dizilerde callback tabanlı map/filter/fold/arama işlemleri.',
        'This convenience module is not a promise of lazy allocation-free iteration. Inspect the returned container and callback signature before assuming fusion or short-circuit behavior.',
        'Bu modül lazy allocation-free yineleme vaadi değildir. Fusion veya erken kesme varsaymadan dönüş koleksiyonu ve callback imzasına bakın.'),
    'json': (
        'JSON values, validated parsing, compact/pretty writing, numeric conversion, JSON Pointer and Merge Patch.',
        'JSON değeri, doğrulanan parse, sıkıştırılmış/okunabilir yazma, sayı dönüşümü, JSON Pointer ve Merge Patch.',
        'Null is a JSON value, distinct from a missing key or failed parse. Exact number text and bounded integer conversion matter for large values. Merge Patch is not RFC 6902 operation-list JSON Patch; full schema/derivation is not implied.',
        'Null JSON değeridir; eksik anahtar veya parse hatası değildir. Büyük sayıda tam sayı metni ve sınırlı tamsayı dönüşümü önemlidir. Merge Patch RFC 6902 işlem listeli JSON Patch değildir; tam schema/derive desteği çıkarılamaz.'),
    'localization': (
        'Application-owned translation catalog lookup and fallback text.',
        'Uygulamanın tuttuğu çeviri kataloğunda arama ve yedek metin.',
        'Catalog lookup is not an online machine-translation service. The application supplies keys/translations and chooses the missing-key fallback.',
        'Katalog arama çevrimiçi makine çevirisi değildir. Anahtar/çeviriyi uygulama sağlar ve eksik anahtar yedeğini seçer.'),
    'log': (
        'Structured log fields, levels, filtering, formatting and console/result-based emission.',
        'Yapısal log alanı, seviye, filtre, biçimlendirme ve konsol/Result tabanlı yazma.',
        'Logging can fail when its output fails; use WriteResult when the caller needs that error. Do not use timestamps/log prefixes for normal CLI help text merely because a logger exists.',
        'Çıktı hatasında log da başarısız olabilir; hata gerekliyse WriteResult kullanın. Logger var diye normal CLI yardımına timestamp/log prefix eklemeyin.'),
    'math': (
        'Scalar arithmetic helpers, transcendental functions, interpolation, angles, bit operations and saturating arithmetic.',
        'Skaler aritmetik, transandantal fonksiyon, interpolation, açı, bit işlemi ve saturating aritmetik.',
        'Overloads preserve declared widths. Fast approximations trade accuracy for implementation cost and are not synonyms for exact variants. Angle units are explicit in names; domain/non-finite behavior follows the concrete operation.',
        'Overload bildirilen genişliği korur. Fast yaklaşımlar doğruluk/maliyet değiş tokuşudur; tam varyantın eşanlamlısı değildir. Açı birimi isimde açıktır; tanım kümesi/sonlu olmayan değer davranışı somut işleme bağlıdır.'),
    'meta': (
        'Compile-time type/value pack queries and typed pack-storage access.',
        'Derleme zamanı tür/değer pack sorguları ve tür denetimli pack depolama erişimi.',
        'A pack is not automatically a homogeneous runtime array. Empty/positional access needs its declared constraint. Const-generic values and ordinary runtime parameters are different.',
        'Pack otomatik olarak tek türde runtime dizi değildir. Boş/konumsal erişim kendi kısıtını ister. Const-generic değer ile runtime parametresi farklıdır.'),
    'mime': (
        'MIME-type lookup from file extensions and text-type classification.',
        'Dosya uzantısından MIME türü arama ve metin türü sınıflandırma.',
        'An extension-based guess is not file-content validation or a security boundary. Keep caller policy for unknown extensions and untrusted uploads.',
        'Uzantı tahmini dosya içeriği doğrulaması veya güvenlik sınırı değildir. Bilinmeyen uzantı ve güvenilmeyen yüklemede çağıranın politikası gerekir.'),
    'net': (
        'URI parsing, name resolution, TCP sockets/listeners, UDP datagrams and asynchronous network operations.',
        'URI ayrıştırma, ad çözümleme, TCP socket/listener, UDP datagram ve asenkron ağ işlemleri.',
        'Socket resources must close exactly once; short send/receive and empty/closed states require their declared contract. This module does not imply TLS, HTTP or WebSocket support. Async cancellation does not authorize killing an arbitrary foreign thread.',
        'Socket tam bir kez kapanır; kısa send/receive ve boş/kapalı durum için somut sözleşmeye bakın. TLS, HTTP veya WebSocket desteği çıkarılamaz. Async iptal keyfi yabancı thread\'i öldürme izni değildir.'),
    'numeric': (
        'Checked and saturating fixed-width integer arithmetic.',
        'Sabit genişlikli tamsayıda denetimli ve saturating aritmetik.',
        'Checked operations preserve overflow failure; saturating operations clamp; ordinary operators wrap according to language rules. Current Checked returns and Try out-parameters remain distinct until Result-first migration.',
        'Checked taşma hatasını korur; saturating sınıra çeker; normal operatör dil kuralıyla sarar. Checked dönüşü ve Try çıktı parametresi Result-first geçişine kadar ayrıdır.'),
    'option': (
        'Explicit user-selected optional values with map/bind/filter/zip and Result conversions.',
        'Map/bind/filter/zip ve Result dönüşümleriyle kullanıcının seçtiği isteğe bağlı değer.',
        'None is absence, not an error domain. Value/Unwrap require Some; ValueOr supplies a fallback. This type remains available after standard checked operations migrate to Result.',
        'None hata domain\'i değil yokluktur. Value/Unwrap Some ister; ValueOr yedek sağlar. Denetimli std işlemleri Result\'a geçse de bu tür kullanılabilir kalır.'),
    'os': (
        'Portable file-change watching and change records exposed as asynchronous work.',
        'Asenkron iş olarak sunulan taşınabilir dosya değişim izleme ve olay kayıtları.',
        'Portable observation may poll rather than use a native OS watcher. Cancellation and resource shutdown remain explicit; a change record is not a transactional filesystem snapshot.',
        'Portable izleme native OS watcher yerine poll kullanabilir. İptal ve kaynak kapanışı açıktır; değişim kaydı transactional dosya sistemi snapshot\'ı değildir.'),
    'path': (
        'Path joining, normalization, components, absolute/relative/canonical resolution and filesystem equivalence.',
        'Yol birleştirme, normalize etme, bileşenler, absolute/relative/canonical çözümleme ve dosya sistemi eşdeğerliği.',
        'Lexical normalization differs from resolving real symlinks or requiring an existing path. Use Result-returning resolution for recoverable failures. String equality alone does not prove two files differ: hard links and symlinks matter.',
        'Sözcüksel normalize, gerçek symlink çözmek veya var olan yol istemekten farklıdır. Kurtarılabilir hatada Result çözümlemesi kullanın. String eşitsizliği dosya farklılığını kanıtlamaz; hard link/symlink önemlidir.'),
    'platform': (
        'Operating-system/architecture identification, pointer width, byte order, thread capacity and native separators.',
        'İşletim sistemi/mimari tanıma, pointer genişliği, byte sırası, thread kapasitesi ve native ayırıcılar.',
        'Reported hardware concurrency is a capacity hint, not a promise all threads are available to the process. Portable file formats must not silently adopt native endian or pointer width.',
        'Hardware concurrency kapasite ipucudur; tüm thread\'lerin process\'e ayrıldığı vaadi değildir. Taşınabilir dosya biçimi native endian/pointer genişliğini sessizce benimsememelidir.'),
    'process': (
        'Executable discovery, argument-vector launch, capture, managed child pipes, wait/termination and asynchronous process I/O.',
        'Executable keşfi, argüman listesiyle başlatma, capture, yönetilen child pipe, bekleme/sonlandırma ve async process G/Ç.',
        'Executable plus arguments is not an automatically interpreted shell command. Drain redirected output correctly to avoid pipe deadlock. Process close and process termination are different operations; check exit status separately from launch failure.',
        'Executable ve argümanlar otomatik yorumlanan shell komutu değildir. Pipe kilitlenmesini önlemek için yönlendirilmiş çıktıyı doğru drain edin. Process close ile terminate farklıdır; çıkış durumunu başlatma hatasından ayırın.'),
    'queue': (
        'Generic FIFO queue storage, enqueue/dequeue, inspection and copy operations.',
        'Generic FIFO kuyruk, enqueue/dequeue, inceleme ve kopyalama işlemleri.',
        'Dequeue/Peek on empty follow their declared direct/Option/Try contracts. Capacity reservation does not enqueue elements. Copying a queue does not deep-clone object identities stored inside.',
        'Boş kuyrukta Dequeue/Peek doğrudan/Option/Try sözleşmesini izler. Reserve eleman eklemez. Kuyruk kopyası içerideki object kimliklerini derin klonlamaz.'),
    'random': (
        'Seeded MT19937, xoroshiro128+, LXM and Wichmann-Hill generators plus secure OS random bytes.',
        'Başlangıç değerli MT19937, xoroshiro128+, LXM, Wichmann-Hill ve güvenli OS rastgele byte kaynağı.',
        'The default alias is MT19937. Seeded PRNG output is for reproducibility/simulation, not secrets. SecureBytes is a separate OS facility. Preserve the exact bound/integer interval of each overload.',
        'Varsayılan takma ad MT19937\'dir. Seeded PRNG tekrarlanabilirlik/simülasyon içindir; secret için değil. SecureBytes ayrı OS aracıdır. Her overload\'ın tam sınır/tamsayı aralığını koruyun.'),
    'range': (
        'Checked index-range values, membership, positional access and array materialization.',
        'Denetimli indis aralığı, üyelik, konumsal erişim ve diziye dönüştürme.',
        'Use the explicit Make/Contains contract rather than assuming draft range-membership syntax is implemented. A range token does not own an unrelated collection. Current At/Get/First/Last failures retain their declared forms.',
        'Taslak range-membership sözdizimini uygulanmış saymak yerine açık Make/Contains sözleşmesini kullanın. Range token ilgisiz koleksiyona sahip değildir. At/Get/First/Last hataları mevcut biçimlerini korur.'),
    'reflect': (
        'Type, member, generic, attribute and behavioral-pipeline descriptions plus enum/flagset reflection.',
        'Tür, üye, generic, attribute, davranış hattı betimlemesi ve enum/flagset reflection.',
        'Metadata visibility is not permission to mutate private storage. Underlying enum value and ordinal index differ. Descriptors crossing a module boundary require the appropriate capability and live generation.',
        'Metadata görünürlüğü private depolamayı değiştirme izni değildir. Enum alt değeri ve sıra indisi farklıdır. Modül sınırındaki descriptor uygun capability ve canlı generation ister.'),
    'regex': (
        'Regular-expression matching/search/replacement/splitting, detailed captures and bounded-safety helpers.',
        'Regex eşleme/arama/değiştirme/bölme, ayrıntılı capture ve sınırlı güvenlik yardımcıları.',
        'A malformed pattern is not the same as no match. PatternLooksSafe is a heuristic, not a proof arbitrary patterns cannot consume excessive resources. Use limits and input policy; preserve capture offset/count units.',
        'Bozuk desen eşleşme bulunamaması değildir. PatternLooksSafe sezgiseldir; keyfi desenin fazla kaynak tüketmeyeceğini kanıtlamaz. Limit ve girdi politikası kullanın; capture offset/count birimini koruyun.'),
    'resource': (
        'Explicit owned/borrowed native-resource wrappers and disposal/borrowing operations.',
        'Açık sahip/ödünç native kaynak sarmalları ve dispose/borrow işlemleri.',
        'Owned releases once; Borrowed does not acquire release authority. Dispose/Release semantics differ from copying a raw pointer. Never use a disposed resource merely because its wrapper still exists.',
        'Owned bir kez bırakır; Borrowed bırakma yetkisi almaz. Dispose/Release ham pointer kopyasından farklıdır. Wrapper duruyor diye dispose edilmiş kaynağı kullanmayın.'),
    'result': (
        'Success/error values, UnitResult, structured error identity, mapping, chaining, collection and explicit inspection.',
        'Başarı/hata değeri, UnitResult, yapısal hata kimliği, map, zincirleme, toplama ve açık inceleme.',
        'Ordinary calls preserve Result; ! unwraps/panics and ? preserves the failure across payload types. Use Ok/Err and OkUnit/ErrUnit; a single value constructor always means success, including ResultError payloads. Portable ResultCode belongs to domain standard (6); existing domain codes retain their meanings. WithContext preserves machine identity. ResultUnit remains the unit payload.',
        'Normal çağrı Result\'ı korur; ! açar/panic üretir; ? farklı payload türüne aynı hatayı aktarır. Ok/Err ve OkUnit/ErrUnit kullanılır; tek değer constructor\'ı ResultError payload\'ı dahil başarıdır. Taşınabilir ResultCode standard (6) domain\'ine aittir; eski domain kodlarının anlamı korunur. WithContext makine kimliğini korur. ResultUnit unit payload olarak kalır.'),
    'semver': (
        'Packed u64 semantic-version components, comparison, parsing and detailed semantic-version text.',
        'u64 içine paketlenen semantic version bileşenleri, karşılaştırma, parse ve ayrıntılı sürüm metni.',
        'Packed Version and detailed SemanticVersion have different payloads. Preserve bounds on major/minor/patch packing and prerelease/build semantics when comparing detailed versions. Do not order versions as plain strings.',
        'Paketlenmiş Version ve ayrıntılı SemanticVersion farklı payload taşır. Major/minor/patch paketleme sınırı ile prerelease/build kurallarını koruyun. Sürümleri düz string sırasıyla karşılaştırmayın.'),
    'serialization': (
        'Reusable encode/decode codec functions and JSON scalar/array/object construction helpers.',
        'Tekrar kullanılabilir encode/decode codec ve JSON skaler/dizi/object oluşturma yardımcıları.',
        'A codec is an explicit pair of typed conversions, not reflection-driven serialization of every type. Numeric JSON formatting is locale-independent; invalid/non-finite values follow the concrete JSON contract.',
        'Codec açık türlendirilmiş dönüşüm çiftidir; her türün reflection tabanlı serileştirmesi değildir. Sayısal JSON biçimi locale bağımsızdır; geçersiz/sonlu olmayan değer somut sözleşmeyi izler.'),
    'sets': (
        'Ordered and unordered unique-value containers with insertion, membership, removal and value extraction.',
        'Ekleme, üyelik, kaldırma ve değer alma sağlayan sıralı/sırasız tekil-değer koleksiyonları.',
        'Uniqueness depends on the supported equality/order contract. Unordered values have no portable traversal order. First/Last and optional variants retain current empty-container behavior; Add/Insert return types must be read exactly.',
        'Tekillik desteklenen eşitlik/sıra sözleşmesine bağlıdır. Unordered değer dolaşımı taşınabilir sıraya sahip değildir. First/Last/Option boş davranışını korur; Add/Insert dönüşünü somut okuyun.'),
    'sort': (
        'General sorting, sortedness checks and explicit insertion/selection/stable algorithms.',
        'Genel sıralama, sıralılık kontrolü ve açık insertion/selection/stable algoritmalar.',
        'Sort mutates the ref sequence; Sorted produces a result. Comparator ordering must be consistent. Planned module consolidation may move these APIs into algorithms, but current import/signatures remain documented here.',
        'Sort ref diziyi değiştirir; Sorted sonuç üretir. Comparator tutarlı sıra vermelidir. Planlı birleştirme API\'yi algorithms altına taşıyabilir; bugünkü import/imza burada korunur.'),
    'span': (
        'Checked start/count tokens used with a separately borrowed array for bounded access and mutation.',
        'Sınırlı erişim/değiştirme için ayrıca ödünç geçirilen diziyle kullanılan start/count token.',
        'Span stores no escaping view reference. Pass the source array explicitly. Full/Make/Slice establish a bounded token; At/Get/First/Last use their current direct/Result/Option contracts. It is not raw pointer arithmetic.',
        'Span kaçan view referansı saklamaz. Kaynak dizi açık geçirilir. Full/Make/Slice sınırlandırılmış token kurar; At/Get/First/Last bugünkü doğrudan/Result/Option sözleşmesini izler. Ham pointer aritmetiği değildir.'),
    'statistics': (
        'Sum, mean, median, population variance and descriptive summaries over numeric observations.',
        'Sayısal gözlemlerde toplam, ortalama, medyan, population variance ve özet istatistik.',
        'Population variance is not an unbiased sample-variance estimator. Empty/small sample handling follows each declaration. Do not infer a confidence interval from a median alone.',
        'Population variance yansız sample variance tahmini değildir. Boş/küçük örnek her bildirimin sözleşmesini izler. Yalnızca medyandan güven aralığı çıkarılmaz.'),
    'stream': (
        'In-memory string reader/writer operations with explicit cursor and end-of-input state.',
        'Açık cursor ve girdi-sonu durumuyla bellek içi string reader/writer işlemleri.',
        'This module is not a native OS stream abstraction or proof of C++ iostream use. Read advances its string cursor; ToString materializes/returns its declared textual value. Binary workloads belong to byte I/O/buffers.',
        'Bu modül native OS stream soyutlaması veya C++ iostream kullanımı kanıtı değildir. Read string cursor\'ını ilerletir; ToString bildirilen metin değerini verir. Binary iş byte G/Ç/buffer\'a aittir.'),
    'strings': (
        'Byte-string searching, slicing, whitespace/case handling, splitting/joining and copy-producing edits.',
        'Byte-string arama, dilimleme, boşluk/harf işlemi, bölme/birleştirme ve kopya üreten düzenleme.',
        'Indices/counts are byte-oriented. Case-insensitive helpers are not full Unicode collation. Get/At/Or variants differ on absence. Use text/unicode for scalar, normalization and grapheme semantics.',
        'İndis/sayı byte odaklıdır. Harf duyarsız yardımcı tam Unicode collation değildir. Get/At/Or yoklukta farklıdır. Skaler, normalizasyon ve grapheme için text/unicode kullanın.'),
    'time': (
        'Duration/instant/date-time values, monotonic elapsed clocks, Unix timestamps, sleeping and formatting.',
        'Duration/instant/date-time, monoton geçen-zaman saati, Unix damgaları, bekleme ve biçimlendirme.',
        'Unix and monotonic clocks are not interchangeable. Names specify nanoseconds/microseconds/milliseconds/seconds; sleep arguments use their explicit units. Current Duration is a std object, distinct from the planned literal-inferred language duration migration.',
        'Unix ile monoton saat birbirinin yerine geçmez. İsim nanosaniye/mikrosaniye/milisaniye/saniyeyi belirtir; sleep açık birimini kullanır. Mevcut Duration std object\'idir; literalden çıkarılan dil duration geçişinden ayrıdır.'),
    'traits': (
        'Compiler-known category facts and the declaration model for user-defined generic traits/constraints.',
        'Derleyicinin tür kategori bilgileri ve kullanıcı generic trait/constraint bildirim modeli.',
        'A user trait does not redefine primitive representation or make arbitrary native memory transfer-safe. Empty generic interfaces are current constraint declarations, not unfinished runtime objects.',
        'Kullanıcı trait primitive gösterimini değiştirmez veya keyfi native belleği aktarım güvenli yapmaz. Boş generic interface mevcut constraint bildirimidir; eksik runtime object değildir.'),
    'tuple': (
        'Typed heterogeneous tuple values with positional inspection and replacement.',
        'Konumsal inceleme/değiştirme sağlayan farklı türde tuple değerleri.',
        'Tuple positions retain concrete types. Make()/Tuple() create an empty tuple with Count() == 0 and Empty() == true; Set() accepts its empty pack. First/Last and their Replace variants require one element; Second/ReplaceSecond require two. Unavailable positions are rejected during analysis, not returned as Option. Set/Replace mutate the tuple.',
        'Tuple konumları somut türünü korur. Make()/Tuple() boş tuple oluşturur; Count() == 0 ve Empty() == true olur, Set() boş paketi kabul eder. First/Last ve Replace biçimleri bir, Second/ReplaceSecond iki eleman ister. Olmayan konumlar Option dönmez; analizde reddedilir. Set/Replace tuple üzerinde değişiklik yapar.'),
    'unicode': (
        'Validated UTF-8/16/32 conversion, code points, graphemes, display width, classification, case folding and normalization.',
        'Doğrulanan UTF-8/16/32 dönüşümü, code point, grapheme, görüntü genişliği, sınıflandırma, case folding ve normalizasyon.',
        'Reject malformed scalar/encoding input through the declared decoder contract. Normalization and case folding are explicit, not implicit equality. Display width is a column estimate under Unicode rules, not a font pixel measurement.',
        'Bozuk skaler/kodlama girdisini decoder sözleşmesiyle reddedin. Normalizasyon/case folding açıktır; eşitlikte örtük yapılmaz. Display width Unicode sütun hesabıdır; font piksel ölçümü değildir.'),
    'uuid': (
        'Version-4 UUID generation, syntax validation, version/variant extraction and normalized text.',
        'Sürüm-4 UUID üretimi, biçim doğrulama, version/variant çıkarma ve normalize metin.',
        'A UUID identifies a value; it is not authentication or an automatically secret access token. Validate externally supplied text before interpreting version/variant fields.',
        'UUID kimliktir; doğrulama veya otomatik gizli erişim token\'ı değildir. Dış metnin version/variant alanını yorumlamadan biçimini doğrulayın.'),
    'vector': (
        'Vector2/3/4 component values with arithmetic extensions, geometry, interpolation and normalization.',
        'Aritmetik extension, geometri, interpolation ve normalize işlemleriyle Vector2/3/4 component değerleri.',
        'Current fields use their declared scalar types, not a guessed raylib ABI. Copying a vector copies value storage. Normalized/NormalizeInPlace and Fast variants have different mutation/accuracy contracts. Zero-length normalization needs the selected fallback behavior.',
        'Alanlar tahminî raylib ABI\'si değil bildirilen skaler türü kullanır. Vector kopyası değer depolamasını kopyalar. Normalized/NormalizeInPlace/Fast farklı değişim/doğruluk sözleşmesine sahiptir. Sıfır uzunlukta seçilen yedek davranışı kullanın.'),
}
