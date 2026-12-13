"""Reviewed operation descriptions shared by source-identical overload families.

Return/parameter/receiver contracts are added from each actual declaration, not
guessed from this prose. Module-specific overrides take precedence.
"""
import re

DESCRIPTIONS = {}


def rows(text):
    for line in text.strip().splitlines():
        name, english, turkish = line.split('|', 2)
        DESCRIPTIONS[name] = (english, turkish)


rows('''Count|Report the number of contained items.|İçerilen öğe sayısını bildirir.
Empty|Test whether the contained sequence has no items.|İçerilen dizinin boş olup olmadığını denetler.
IsEmpty|Test whether the value has no available payload/items.|Değerin kullanılabilir payload/öğe içerip içermediğini denetler.
Capacity|Report reserved storage capacity, distinct from the current count.|Mevcut sayıdan farklı olan ayrılmış kapasiteyi bildirir.
Reserve|Request capacity without adding logical elements.|Mantıksal eleman eklemeden kapasite ister.
ShrinkToFit|Request release of excess reserved capacity.|Fazla ayrılmış kapasitenin bırakılmasını ister.
Clear|Clear the receiver or produce the cleared value as its signature specifies.|İmzasına göre alıcıyı temizler veya temizlenmiş değer üretir.
Clone|Produce the declared copied value; stored object handles retain their normal identity contract.|Bildirilen kopyayı üretir; saklı object handle normal kimlik sözleşmesini korur.
Contains|Test membership using the supported comparison contract.|Desteklenen karşılaştırma sözleşmesiyle üyeliği denetler.
ContainsKey|Test whether the supplied key exists.|Verilen anahtarın bulunup bulunmadığını denetler.
ContainsValue|Test whether a matching value exists.|Eşleşen değerin bulunup bulunmadığını denetler.
IndexOf|Find the first matching position under this sequence's index contract.|Dizinin indis sözleşmesine göre ilk eşleşme konumunu bulur.
LastIndexOf|Find the last matching position under this sequence's index contract.|Dizinin indis sözleşmesine göre son eşleşme konumunu bulur.
First|Retrieve the first element using the declared empty-value contract.|Bildirilen boş-değer sözleşmesiyle ilk elemanı alır.
Last|Retrieve the last element using the declared empty-value contract.|Bildirilen boş-değer sözleşmesiyle son elemanı alır.
FirstOr|Retrieve the first element, or the supplied fallback when empty.|İlk elemanı, boşsa verilen yedeği alır.
LastOr|Retrieve the last element, or the supplied fallback when empty.|Son elemanı, boşsa verilen yedeği alır.
GetOr|Retrieve the selected value or use the supplied fallback.|Seçilen değeri alır veya verilen yedeği kullanır.
Get|Retrieve the selected payload/element using this overload's checked or direct contract.|Bu overload'ın denetimli/doğrudan sözleşmesiyle seçilen payload/elemanı alır.
At|Retrieve at the specified position; inspect the explicit invalid-position contract.|Belirtilen konumdan alır; geçersiz konum sözleşmesine bakın.
Set|Store the supplied value at the declared position/key.|Verilen değeri belirtilen konum/anahtara yazar.
Replace|Produce or apply the replacement according to this overload's receiver/result contract.|Bu overload'ın alıcı/sonuç sözleşmesine göre değiştirmeyi üretir veya uygular.
Slice|Select a bounded start/count region; count is not an end index.|Başlangıç/sayı ile sınırlı bölge seçer; sayı bitiş indisi değildir.
Take|Select up to the requested number of leading elements.|İstenen sayıya kadar baştaki elemanları seçer.
Skip|Skip the requested leading elements and retain the remainder.|İstenen baştaki elemanları atlayıp kalanı tutar.
Concat|Combine sequences in source order into the declared result.|Dizileri kaynak sırasında bildirilen sonuçta birleştirir.
Reversed|Produce a copy in reverse sequence order.|Ters sırada kopya üretir.
Reverse|Reverse the sequence according to its mutation contract.|Değiştirme sözleşmesine göre diziyi ters çevirir.
Join|Combine values using the declared separator or join owned work according to the owner type.|Sahip türüne göre değerleri ayırıcıyla birleştirir veya sahip işi join eder.
Push|Add an item according to the container's insertion convention.|Koleksiyonun ekleme sözleşmesine göre öğe ekler.
PushFront|Insert an item at the front.|Başa öğe ekler.
Pop|Remove and return the selected end item under the empty-container contract.|Boş-koleksiyon sözleşmesiyle uç öğeyi kaldırıp döndürür.
Insert|Insert an item/value at the supplied position or into a set.|Verilen konuma veya set içine öğe/değer ekler.
Remove|Remove the selected item/key according to the returned removal-status contract.|Dönen kaldırma-durumu sözleşmesine göre seçilen öğe/anahtarı kaldırır.
RemoveAt|Remove the item at the supplied position.|Verilen konumdaki öğeyi kaldırır.
Extend|Append/merge the supplied contents into the target.|Verilen içeriği hedefe ekler/birleştirir.
Fill|Replace existing elements with the supplied value.|Mevcut elemanları verilen değerle doldurur.
ToArray|Materialize the declared contents as an array.|Bildirilen içeriği dizi olarak oluşturur.
Keys|Return the dictionary's keys under its traversal-order contract.|Sözlük anahtarlarını dolaşım sırası sözleşmesiyle döndürür.
Values|Return the stored values under the owner's traversal contract.|Saklanan değerleri sahibin dolaşım sözleşmesiyle döndürür.
Merge|Combine dictionaries; inspect duplicate-key precedence in the module contract.|Sözlükleri birleştirir; aynı anahtar önceliği için modül sözleşmesine bakın.
With|Produce a value containing the specified addition.|Belirtilen eklemeyi içeren değer üretir.
Without|Produce a value without the specified member/bits.|Belirtilen üye/bitler olmadan değer üretir.
Toggle|Produce the flagset value with the supplied bits inverted.|Verilen bitleri terslenmiş flagset değeri üretir.
Has|Test whether all requested members/bits are present.|İstenen üye/bitlerin tümünün varlığını denetler.
HasAny|Test whether at least one requested bit is present.|İstenen bitlerden en az birinin varlığını denetler.
Map|Transform values through the supplied typed callback.|Değerleri verilen tür denetimli callback ile dönüştürür.
Filter|Keep values satisfying the predicate.|Koşulu sağlayan değerleri tutar.
Fold|Accumulate a sequence with the declared initial value and callback.|Başlangıç değeri ve callback ile diziyi biriktirir.
Reduce|Accumulate a sequence with the declared reduction callback.|Bildirilen reduce callback'i ile diziyi biriktirir.
Any|Test whether any predicate/value satisfies the declared condition.|En az bir koşul/değerin belirtilen şartı sağlamasını denetler.
All|Test/collect all values according to this overload's sequence/task contract.|Bu overload'ın dizi/task sözleşmesine göre tüm değerleri denetler/toplar.
None|Construct absence or test that no item satisfies the predicate, according to the declared owner.|Bildirilen sahibine göre yokluk oluşturur veya hiçbir öğenin koşulu sağlamadığını denetler.
Find|Search for a matching value using this overload's absence contract.|Bu overload'ın yokluk sözleşmesiyle eşleşen değer arar.
FindIndex|Return the matching index using the declared not-found representation.|Bildirilen bulunamama gösterimiyle eşleşme indisini döndürür.
ForEach|Invoke the callback for each supported element in traversal order.|Desteklenen her eleman için dolaşım sırasında callback çağırır.
CountBy|Count values satisfying the predicate.|Koşulu sağlayan değerleri sayar.
Reject|Keep values that do not satisfy the predicate.|Koşulu sağlamayan değerleri tutar.
TakeWhile|Take the leading values while the predicate remains true.|Koşul doğru kaldığı sürece baştaki değerleri alır.
SkipWhile|Skip leading values while the predicate remains true.|Koşul doğru kaldığı sürece baştaki değerleri atlar.
Distinct|Produce the sequence without repeated equivalent values.|Eşdeğer tekrarları olmayan dizi üretir.
Appended|Produce a value with the supplied content appended.|Verilen içerik sona eklenmiş değer üretir.
Prepended|Produce a value with the supplied content prepended.|Verilen içerik başa eklenmiş değer üretir.
Repeat|Repeat the supplied value/content the requested number of times.|Verilen değer/içeriği istenen sayıda tekrarlar.
Flatten|Flatten one supported sequence/result layer as its signature specifies.|İmzanın belirttiği desteklenen dizi/Result katmanını düzleştirir.
Chunk|Partition the sequence into bounded groups of the requested size.|Diziyi istenen boyutta sınırlı gruplara böler.
Windowed|Produce consecutive windows under the declared size/step contract.|Bildirilen boyut/adım sözleşmesiyle ardışık pencereler üretir.
GroupCountBy|Count occurrences grouped by the callback's key.|Callback anahtarına göre oluşumları gruplandırıp sayar.
Range|Produce the declared numeric sequence.|Bildirilen sayısal diziyi üretir.
Sum|Accumulate numeric values using the declared scalar type.|Bildirilen skaler türle sayısal değerleri toplar.
Mean|Compute the arithmetic mean with the declared empty-sample policy.|Bildirilen boş-örnek politikasıyla aritmetik ortalama hesaplar.
Median|Compute the middle-value statistic under the sample-size contract.|Örnek boyutu sözleşmesiyle ortanca istatistiği hesaplar.
PopulationVariance|Compute population variance, not the unbiased sample estimator.|Yansız örnek tahmini değil population variance hesaplar.
Calculate|Compute the module's declared summary of the supplied observations.|Verilen gözlemlerin modülde bildirilen özetini hesaplar.
Sort|Order the supplied mutable sequence using the supported ordering contract.|Desteklenen sıra sözleşmesiyle değiştirilebilir diziyi sıralar.
Sorted|Produce an ordered copy without assuming the original is mutated.|Kaynağın değiştiğini varsaymadan sıralanmış kopya üretir.
IsSorted|Test whether the sequence already satisfies the ordering contract.|Dizinin sıra sözleşmesini sağlayıp sağlamadığını denetler.
InsertionSort|Sort by inserting each item into its ordered prefix.|Her öğeyi sıralı öneke yerleştirerek sıralar.
SelectionSort|Sort by selecting the next ordered item.|Sıradaki öğeyi seçerek sıralar.
StableSort|Sort while preserving equivalent-element order under a valid comparator.|Geçerli comparator ile eşdeğer eleman sırasını koruyarak sıralar.
SequenceEqual|Compare sequence lengths and corresponding values.|Dizi uzunluğu ve karşılıklı değerleri karşılaştırır.
SetEquals|Compare set membership rather than traversal order.|Dolaşım sırası değil set üyeliğini karşılaştırır.
Enqueue|Append a value to FIFO work storage.|FIFO iş deposunun sonuna değer ekler.
Dequeue|Remove the next FIFO value under the declared empty-queue contract.|Boş-kuyruk sözleşmesiyle sıradaki FIFO değerini çıkarır.
Peek|Observe the next queued value without removing it.|Sıradaki kuyruk değerini çıkarmadan gözler.
FirstKey|Retrieve the smallest ordered key under the empty-tree contract.|Boş-ağaç sözleşmesiyle en küçük sıralı anahtarı alır.
LastKey|Retrieve the largest ordered key under the empty-tree contract.|Boş-ağaç sözleşmesiyle en büyük sıralı anahtarı alır.
FirstValue|Retrieve the value belonging to the smallest key.|En küçük anahtarın değerini alır.
LastValue|Retrieve the value belonging to the largest key.|En büyük anahtarın değerini alır.
FloorKeyOr|Find the greatest key not exceeding the request, or return the fallback.|İsteneni aşmayan en büyük anahtarı, yoksa yedeği bulur.
CeilKeyOr|Find the smallest key not below the request, or return the fallback.|İstenenden küçük olmayan en küçük anahtarı, yoksa yedeği bulur.
Position|Report the current reader/writer cursor.|Mevcut reader/writer konumunu bildirir.
Remaining|Report the available contents after the current cursor.|Mevcut cursor sonrasındaki kullanılabilir içeriği bildirir.
End|Report the owner's end position/state as its return type specifies.|Dönüş türüne göre sahibin bitiş konumunu/durumunu bildirir.
Rewind|Move the cursor back to its initial position.|Cursor'ı başlangıca alır.
Seek|Move the cursor according to the requested origin/offset contract.|İstenen başlangıç/offset sözleşmesine göre cursor taşır.
Reset|Restore the owner's declared initial state/cursor.|Sahibin belirtilen başlangıç durumunu/cursor'ını kurar.
ToString|Produce the declared textual representation.|Bildirilen metinsel gösterimi üretir.
Parse|Validate and parse external text into the declared structured value.|Dış metni doğrular ve bildirilen yapısal değere ayrıştırır.
Encode|Encode the supplied value into the declared representation.|Verilen değeri bildirilen gösterime kodlar.
Decode|Validate and decode the supplied representation.|Verilen gösterimi doğrular ve çözer.
Write|Write the supplied contents according to the receiver/format contract.|Verilen içeriği alıcı/biçim sözleşmesine göre yazar.
WriteLine|Write a value followed by the configured line ending.|Değeri ayarlı satır sonuyla yazar.
Read|Read the declared unit/count from the source.|Kaynaktan bildirilen birim/sayıyı okur.
ReadLine|Read through the line boundary under the declared EOF policy.|Bildirilen EOF politikasıyla satır sınırına kadar okur.
ReadWord|Read the next word under the delimiter/EOF contract.|Ayırıcı/EOF sözleşmesiyle sonraki sözcüğü okur.
ReadChar|Read the next byte character under the EOF contract.|EOF sözleşmesiyle sonraki byte karakterini okur.
ReadAll|Read the remaining source contents.|Kaynaktaki kalan içeriği okur.
Close|Close the owned resource according to its error/idempotence contract.|Sahip kaynağı hata/tekrarlı çağrı sözleşmesine göre kapatır.
Release|Release/transfer the stored resource claim according to its owner type.|Sahip türüne göre saklı kaynak yetkisini bırakır/devreder.
Dispose|End use of the owned native resource once.|Sahip native kaynak kullanımını bir kez bitirir.
Borrow|Create supported non-owning access to the live resource.|Canlı kaynağa desteklenen sahip olmayan erişimi oluşturur.
Value|Retrieve the declared payload; a missing/failed state is not an arbitrary default.|Bildirilen payload'ı alır; eksik/hatalı durum keyfi varsayılan değer değildir.
ValueOr|Retrieve a present/successful payload or return the supplied fallback.|Var/başarılı payload'ı veya verilen yedeği alır.
Unwrap|Require and return the successful/present payload; otherwise follow the failure path.|Başarılı/var payload ister ve döndürür; yoksa hata yolunu izler.
IsSome|Test for an explicitly present Option payload.|Açıkça var Option payload'ını denetler.
IsNone|Test for an absent Option payload.|Yok Option payload'ını denetler.
IsOk|Test for Result success.|Result başarısını denetler.
IsError|Test for Result failure.|Result hatasını denetler.
HasValue|Test the owner's payload-presence/success state.|Sahibin payload-varlık/başarı durumunu denetler.
ErrorValue|Retrieve the structured error from the failure state.|Hata durumundan yapısal hatayı alır.
MapError|Transform the error path while preserving success.|Başarıyı koruyarak hata yolunu dönüştürür.
AndThen|Chain a payload-dependent operation while preserving absence/error propagation.|Yokluk/hata aktarımını koruyarak payload'a bağlı işlemi zincirler.
OrElse|Recover through the supplied callback when the source is absent/failed.|Kaynak yok/hatalıysa verilen callback ile kurtarır.
Inspect|Observe a successful/present payload without replacing its declared container contract.|Kap sözleşmesini değiştirmeden başarılı/var payload'ı gözler.
InspectError|Observe a Result error without replacing its failure identity.|Hata kimliğini değiştirmeden Result hatasını gözler.
Some|Construct a present optional value.|Var isteğe bağlı değer oluşturur.
Ok|Construct a successful Result containing the supplied payload.|Verilen payload'lı başarılı Result oluşturur.
OkUnit|Construct successful completion without a data payload.|Veri payload'ı olmadan başarılı tamamlanma oluşturur.
Err|Construct a failed Result with the supplied structured error.|Verilen yapısal hatayla başarısız Result oluşturur.
ErrUnit|Construct payload-free Result failure.|Payload'sız Result hatası oluşturur.
MakeResultError|Construct structured domain/code/native-code/message error data.|Domain/code/native-code/message hata verisi oluşturur.
WithContext|Return an error copy with human context while preserving domain, code and native code.|Domain, code ve native code alanlarını koruyup insan bağlamı eklenmiş hata kopyası döndürür.
Matches|Compare the error's domain and numeric code as one machine identity.|Hatanın domain ve sayısal code alanlarını birlikte makine kimliği olarak karşılaştırır.
Is|Test a portable ResultCode only in the standard error domain.|Taşınabilir ResultCode değerini yalnızca standard hata domain'inde denetler.
MakeError|Construct this module's structured error value.|Modülün yapısal hata değerini oluşturur.
Panic|Stop the operation through the Wio panic path.|İşlemi Wio panic yoluyla durdurur.
Fail|Report a failure through this module's failure boundary.|Modülün hata sınırından başarısızlığı bildirir.
Require|Require an invariant; fail when the condition is false.|Değişmez ister; koşul false ise hata verir.
Unreachable|Report execution of a path declared unreachable.|Ulaşılamaz denilen yolun yürütülmesini bildirir.
That|Assert the supplied condition.|Verilen koşulu assertion ile denetler.
Equal|Assert equality under the overload's comparison contract.|Overload karşılaştırma sözleşmesiyle eşitlik ister.
NotEqual|Assert inequality under the overload's comparison contract.|Overload karşılaştırma sözleşmesiyle eşitsizlik ister.
Expect|Assert the declared expectation and fail with context otherwise.|Beklentiyi denetler; sağlanmazsa bağlamla hata verir.
ExpectTrue|Require a true condition.|Koşulun true olmasını ister.
ExpectFalse|Require a false condition.|Koşulun false olmasını ister.
ExpectEqual|Require the expected and actual values to compare equal.|Beklenen ve gerçek değerin eşit olmasını ister.
ExpectNotEqual|Require the compared values to differ.|Karşılaştırılan değerlerin farklı olmasını ister.
ExpectNear|Require numeric values within the supplied tolerance.|Sayıların verilen tolerans içinde olmasını ister.
ExpectSequenceEqual|Require matching lengths and corresponding sequence values.|Dizi uzunluğu ve karşılıklı değerlerin eşleşmesini ister.
Todo|Report the explicitly unfinished execution path.|Açıkça tamamlanmamış yürütme yolunu bildirir.
NotImplementedYet|Fail explicitly for behavior not implemented by the application.|Uygulamada sağlanmayan davranış için açık hata verir.
Sleep|Suspend/wait for the declared delay; inspect the owner's async/blocking contract.|Belirtilen süre bekler/askıya alır; sahibin async/bloklama sözleşmesine bakın.
Yield|Yield execution through the selected runtime scheduling boundary.|Seçili runtime zamanlama sınırından yürütmeyi bırakır.
Start|Start the declared task/resource operation without inventing a completed payload.|Tamamlanmış payload uydurmadan task/kaynak işlemini başlatır.
Cancel|Request cooperative cancellation under the owner's contract.|Sahibin sözleşmesiyle işbirlikli iptal ister.
IsReady|Test whether completion is available.|Tamamlanmanın kullanılabilirliğini denetler.
IsPending|Test whether work is still pending.|İşin hâlâ beklediğini denetler.
IsFailed|Test completed failure state.|Tamamlanmış hata durumunu denetler.
IsFaulted|Test completed task failure state.|Tamamlanmış task hatasını denetler.
IsCancelled|Test cancellation state without assuming forceful native termination.|Native işi zorla öldürdüğünü varsaymadan iptal durumunu denetler.
Status|Return the declared task/status discriminator.|Bildirilen task/status ayırıcısını döndürür.
Failure|Return the declared failure payload/context.|Bildirilen hata payload/bağlamını döndürür.
FailureMessage|Return the completed failure's diagnostic text.|Tamamlanmış hatanın tanı metnini döndürür.
Poll|Observe state without waiting for future completion.|Gelecek tamamlanmayı beklemeden durumu gözler.
WaitFor|Wait up to the declared timeout on the calling thread.|Çağıran thread'de belirtilen timeout'a kadar bekler.
BlockOn|Synchronously wait for coroutine completion.|Coroutine tamamlanmasını senkron bekler.
Run|Execute the declared callback/process/work contract.|Bildirilen callback/process/iş sözleşmesini yürütür.
RunBlocking|Schedule blocking work on the dedicated bounded blocking executor.|Bloklayan işi özel sınırlı blocking executor'a atar.
Race|Observe the winning completion under the losing-task cancellation policy.|Kaybeden task iptal politikasıyla kazanan tamamlanmayı gözler.
Select|Return the winning completion together with its declared index/payload.|Kazanan tamamlanmayı bildirilen indis/payload ile döndürür.
Timeout|Apply the declared completion timeout policy; inspect the actual failure/absence type.|Tamamlanma timeout politikasını uygular; gerçek hata/yokluk türüne bakın.
CancelAfter|Request cancellation after the delay if work remains incomplete.|İş bitmediyse süre sonunda iptal ister.
Detach|Let work continue outside structured ownership under its shutdown policy.|İşi kapanış politikasıyla yapısal sahiplik dışında sürdürür.
BindMain|Bind the calling thread as the main-executor owner.|Çağıran thread'i main-executor sahibi yapar.
DrainMain|Run currently queued main-executor work without waiting for future work.|Gelecek işi beklemeden mevcut main-executor kuyruğunu çalıştırır.
MainPendingCount|Report queued main-executor work count.|Main-executor kuyruk sayısını bildirir.
IsMainThread|Test whether the caller owns the main executor.|Çağıranın main executor sahibi olduğunu denetler.
ShutdownRuntime|Stop accepting work and drain the runtime according to shutdown policy.|Yeni işi durdurur ve kapanış politikasına göre runtime'ı boşaltır.
Post|Queue a callback for the dispatcher's owner to drain.|Callback'i dispatcher sahibinin drain etmesi için kuyruğa koyar.
Drain|Execute queued dispatcher work on its permitted owner.|Kuyruktaki dispatcher işini izinli sahibinde yürütür.
JoinAll|Join the owned child work according to its failure/cancellation contract.|Sahip çocuk işleri hata/iptal sözleşmesine göre birleştirir.
CancelAll|Request cancellation of the owned child work.|Sahip çocuk işlerin iptalini ister.
Send|Send the declared data through a channel/socket or other transport.|Veriyi kanal/socket veya ilgili taşıyıcıyla gönderir.
Receive|Receive data under the declared pending/EOF/error contract.|Pending/EOF/hata sözleşmesiyle veri alır.
IsClosed|Test whether the resource/channel is closed.|Kaynak/kanalın kapalı olduğunu denetler.
IsDrained|Test whether closed/available work has been fully drained.|Kapanmış/mevcut işin tamamen boşaldığını denetler.
IsBounded|Test whether storage/queue capacity is bounded.|Depolama/kuyruk kapasitesinin sınırlı olduğunu denetler.
Spawn|Start owned work or a child process according to the declared module.|Modüle göre sahip iş veya child process başlatır.
SpawnWorker|Schedule transfer-safe work on the worker executor.|Aktarım güvenli işi worker executor'a atar.
SpawnBlocking|Schedule owned blocking work on the blocking executor.|Sahip blocking işi blocking executor'a atar.
SetDeadline|Set the scope's declared completion deadline.|Kapsamın tamamlanma deadline'ını ayarlar.
Token|Retrieve the associated cancellation token.|İlgili iptal token'ını alır.
IsRuntimeRunning|Report whether the async runtime still accepts/runs work.|Async runtime'ın hâlâ işi kabul edip yürüttüğünü bildirir.
NativeHandle|Expose the underlying native identity without inventing ownership transfer.|Sahiplik devri uydurmadan alttaki native kimliği sunar.
Lock|Acquire the mutex using its synchronization contract.|Eşzamanlama sözleşmesiyle mutex edinir.
Unlock|Release the caller's permitted mutex ownership.|Çağıranın izinli mutex sahipliğini bırakır.
Wait|Wait according to the owner's condition/future/process contract.|Sahibin condition/future/process sözleşmesine göre bekler.
NotifyOne|Wake one eligible condition-variable waiter.|Uygun condition-variable bekleyenlerinden birini uyandırır.
NotifyAll|Wake all eligible condition-variable waiters.|Uygun condition-variable bekleyenlerinin tümünü uyandırır.
Load|Atomically read the stored integer under the declared memory contract.|Bildirilen bellek sözleşmesiyle saklı tamsayıyı atomik okur.
Store|Atomically replace the stored integer.|Saklı tamsayıyı atomik değiştirir.
Exchange|Atomically replace a value and return the specified previous/result value.|Değeri atomik değiştirip belirtilen önceki/sonuç değerini döndürür.
CompareExchange|Compare the expected value and conditionally perform the atomic replacement.|Beklenen değeri karşılaştırıp koşullu atomik değiştirme yapar.
Joinable|Test whether the thread still has a joinable execution claim.|Thread'in join edilebilir yürütme yetkisini denetler.
GetFuture|Retrieve the future associated with the promise.|Promise'a bağlı future'ı alır.
Complete|Publish the promised completion under its single-completion contract.|Tek tamamlanma sözleşmesiyle promise sonucunu yayımlar.
Await|Wait for the declared future/task payload.|Bildirilen future/task payload'ını bekler.
AwaitFor|Wait up to the specified timeout using the declared outcome type.|Bildirilen sonuç türüyle belirtilen timeout'a kadar bekler.''')


rows('''Abs|Compute absolute magnitude under the declared integer/float policy.|Bildirilen integer/float politikasıyla mutlak büyüklük hesaplar.
SaturatingAbs|Compute absolute magnitude, clamping the unrepresentable signed minimum.|Mutlak büyüklük hesaplar; gösterilemeyen işaretli minimumu sınırlandırır.
Min|Select the componentwise/scalar minimum specified by the overload.|Overload'ın skaler/bileşensel minimumunu seçer.
Max|Select the componentwise/scalar maximum specified by the overload.|Overload'ın skaler/bileşensel maksimumunu seçer.
Clamp|Restrict a value to the declared lower/upper bounds.|Değeri belirtilen alt/üst sınırlara çeker.
ClampScalar|Clamp each vector component to scalar bounds.|Vector bileşenlerini skaler sınıra çeker.
Saturate|Clamp to the operation's unit interval.|İşlemin birim aralığına sınırlandırır.
Clamp01|Clamp to the interval from zero to one.|Sıfır-bir aralığına sınırlandırır.
Sign|Return the sign classification in the declared result type.|İşaret sınıfını bildirilen sonuç türünde döndürür.
SignNonZero|Return the declared nonzero sign representative.|Bildirilen sıfır olmayan işaret temsilini döndürür.
Square|Multiply a value by itself under its numeric-width contract.|Sayısal genişlik sözleşmesiyle değeri kendisiyle çarpar.
Cube|Compute the third power under the declared numeric contract.|Bildirilen sayısal sözleşmeyle üçüncü kuvvet hesaplar.
InRangeInclusive|Test membership including both supplied endpoints.|Verilen iki uç dahil üyeliği denetler.
InRangeExclusive|Test membership excluding the supplied endpoints.|Verilen uçlar hariç üyeliği denetler.
IsNan|Test whether the float/component value is NaN under the overload's aggregation rule.|Float/bileşen değerinin overload kuralıyla NaN durumunu denetler.
IsInf|Test for an infinite floating-point value.|Sonsuz kayan nokta değerini denetler.
IsFinite|Test whether the scalar/components are finite.|Skaler/bileşenlerin sonlu olduğunu denetler.
IsNormal|Test normal floating-point classification.|Normal kayan nokta sınıfını denetler.
SignBit|Observe the floating-point sign bit, including signed zero.|İşaretli sıfır dahil float işaret bitini gözler.
ApproxEq|Compare within the explicitly supplied/default numeric tolerance.|Verilen/varsayılan sayısal toleransla karşılaştırır.
ApproxZero|Test proximity to zero under the specified tolerance.|Belirtilen toleransla sıfıra yakınlığı denetler.
CopySign|Combine the first magnitude with the second operand's sign.|İlk büyüklüğü ikinci operandın işaretiyle birleştirir.
NextAfter|Return the next representable floating value toward the target.|Hedef yönünde sonraki gösterilebilir float değerini döndürür.
Sin|Compute sine of the supplied radian angle.|Verilen radyan açının sinüsünü hesaplar.
Cos|Compute cosine of the supplied radian angle.|Verilen radyan açının kosinüsünü hesaplar.
Tan|Compute tangent of the supplied radian angle.|Verilen radyan açının tanjantını hesaplar.
Asin|Compute inverse sine with radian result.|Radyan sonuçlu ters sinüs hesaplar.
Acos|Compute inverse cosine with radian result.|Radyan sonuçlu ters kosinüs hesaplar.
Atan|Compute inverse tangent with radian result.|Radyan sonuçlu ters tanjant hesaplar.
Atan2|Compute a quadrant-aware radian angle from the declared coordinate order.|Bildirilen koordinat sırasıyla bölgeyi koruyan radyan açı hesaplar.
Exp|Compute the exponential with base e.|e tabanlı üstel fonksiyonu hesaplar.
Exp2|Compute the base-two exponential.|İki tabanlı üstel fonksiyonu hesaplar.
Expm1|Compute exp(x)-1 using the dedicated operation.|Özel işlemle exp(x)-1 hesaplar.
Log|Compute the natural logarithm.|Doğal logaritma hesaplar.
Log2|Compute the base-two logarithm.|İki tabanlı logaritma hesaplar.
Log10|Compute the base-ten logarithm.|On tabanlı logaritma hesaplar.
Log1p|Compute log(1+x) using the dedicated operation.|Özel işlemle log(1+x) hesaplar.
Pow|Raise the base to the supplied exponent.|Tabanı verilen üsse yükseltir.
Sqrt|Compute the square root.|Karekök hesaplar.
Cbrt|Compute the cube root.|Küpkök hesaplar.
Hypot|Compute the hypotenuse from the supplied components.|Verilen bileşenlerden hipotenüs hesaplar.
Rsqrt|Compute reciprocal square root under the declared domain policy.|Bildirilen tanım kümesiyle ters karekök hesaplar.
FastRsqrt|Compute the fast reciprocal-square-root approximation.|Hızlı ters-karekök yaklaşımını hesaplar.
FastSqrt|Compute the fast square-root approximation.|Hızlı karekök yaklaşımını hesaplar.
FastCbrt|Compute the fast cube-root approximation.|Hızlı küpkök yaklaşımını hesaplar.
Floor|Round down to the next integral floating value/component.|Aşağı integral float değerine/bileşenine yuvarlar.
Ceil|Round up to the next integral floating value/component.|Yukarı integral float değerine/bileşenine yuvarlar.
Trunc|Discard the fractional part toward zero.|Kesir kısmını sıfır yönünde atar.
Round|Round using the declared nearest-integer policy.|Bildirilen en yakın tamsayı politikasıyla yuvarlar.
NearbyInt|Round to a nearby integral floating value under the runtime rounding mode.|Runtime yuvarlama moduyla yakın integral float'a yuvarlar.
Fmod|Compute floating remainder under fmod semantics.|Fmod semantiğiyle kayan nokta kalanı hesaplar.
Remainder|Compute floating remainder under the distinct remainder operation.|Ayrı remainder işlemiyle float kalanı hesaplar.
Fdim|Compute the positive floating difference.|Pozitif float farkını hesaplar.
Fma|Compute the fused multiply-add operation.|Birleşik çarp-topla işlemini hesaplar.
Fract|Extract the fractional part under this operation's sign convention.|İşlemin işaret kuralıyla kesir parçasını alır.
Lerp|Linearly interpolate without assuming the factor is clamped.|Faktörün sınırlandığını varsaymadan doğrusal interpolation yapar.
LerpClamped|Linearly interpolate using a clamped factor.|Sınırlandırılmış faktörle doğrusal interpolation yapar.
InvLerp|Find the interpolation factor between the supplied bounds.|Verilen sınırlar arasında interpolation faktörünü bulur.
InvLerpClamped|Find and clamp the interpolation factor.|Interpolation faktörünü bulup sınırlar.
Remap|Map a value between the declared source/destination intervals.|Değeri kaynak/hedef aralıkları arasında eşler.
RemapClamped|Remap using the bounded interpolation policy.|Sınırlandırılmış interpolation ile yeniden eşler.
SmoothStep|Compute the smooth-step interpolation curve.|Smooth-step interpolation eğrisini hesaplar.
SmootherStep|Compute the smoother-step interpolation curve.|Smoother-step interpolation eğrisini hesaplar.
Step|Select the step-function side of the supplied edge.|Verilen eşik için step fonksiyonunun tarafını seçer.
DegToRad|Convert degrees to radians.|Dereceyi radyana çevirir.
RadToDeg|Convert radians to degrees.|Radyanı dereceye çevirir.
NormalizeAngleRad|Wrap a radian angle into the operation's canonical interval.|Radyan açıyı işlemin kanonik aralığına sarar.
NormalizeAngleDeg|Wrap a degree angle into the operation's canonical interval.|Derece açıyı işlemin kanonik aralığına sarar.
DeltaAngleRad|Compute the wrapped difference between radian angles.|Radyan açılar arasındaki sarılmış farkı hesaplar.
DeltaAngleDeg|Compute the wrapped difference between degree angles.|Derece açılar arasındaki sarılmış farkı hesaplar.
Wrap|Wrap into the declared interval.|Bildirilen aralığa sarar.
PingPong|Alternate direction within the bounded repetition interval.|Sınırlı tekrar aralığında yönü sırayla değiştirir.
Gcd|Compute greatest common divisor.|En büyük ortak böleni hesaplar.
Lcm|Compute least common multiple.|En küçük ortak katı hesaplar.
PopCount|Count set bits in the integer width.|Tamsayı genişliğinde bir bitleri sayar.
CountLeadingZeros|Count leading zero bits under the zero-input contract.|Sıfır-girdi sözleşmesiyle baştaki sıfır bitleri sayar.
CountTrailingZeros|Count trailing zero bits under the zero-input contract.|Sıfır-girdi sözleşmesiyle sondaki sıfır bitleri sayar.
RotateLeft|Rotate bits left within the declared width.|Bitleri bildirilen genişlikte sola döndürür.
RotateRight|Rotate bits right within the declared width.|Bitleri bildirilen genişlikte sağa döndürür.
NextPowerOfTwo|Find the next power-of-two boundary under the overflow policy.|Taşma politikasıyla sonraki iki-kuvvet sınırını bulur.
PrevPowerOfTwo|Find the previous power-of-two boundary.|Önceki iki-kuvvet sınırını bulur.
IsPowerOfTwo|Test whether the value is a power of two.|Değerin ikinin kuvveti olduğunu denetler.
IsEven|Test even integer parity.|Çift tamsayı olmasını denetler.
IsOdd|Test odd integer parity.|Tek tamsayı olmasını denetler.
Add|Add the operands or insert the declared item according to its owner.|Sahibine göre operandları toplar veya öğeyi ekler.
Sub|Subtract the operands.|Operandları çıkarır.
Subtract|Subtract the operands.|Operandları çıkarır.
Mul|Multiply the operands.|Operandları çarpar.
Multiply|Multiply the operands.|Operandları çarpar.
Divide|Divide under the declared zero/domain contract.|Bildirilen sıfır/tanım kümesi sözleşmesiyle böler.
SaturatingAdd|Add and clamp overflow to the type's bounds.|Toplar ve taşmayı tür sınırına çeker.
SaturatingSub|Subtract and clamp overflow to the type's bounds.|Çıkarır ve taşmayı tür sınırına çeker.
SaturatingMul|Multiply and clamp overflow to the type's bounds.|Çarpar ve taşmayı tür sınırına çeker.
CheckedAdd|Add with the declared explicit overflow result.|Açık taşma sonucuyla toplar.
CheckedSub|Subtract with the declared explicit overflow result.|Açık taşma sonucuyla çıkarır.
CheckedMul|Multiply with the declared explicit overflow result.|Açık taşma sonucuyla çarpar.
Dot|Compute the vector dot product.|Vector iç çarpımını hesaplar.
Cross|Compute the dimension-appropriate cross product.|Boyuta uygun çapraz çarpımı hesaplar.
Length|Compute sequence length or vector magnitude according to the owner.|Sahibine göre dizi uzunluğu veya vector büyüklüğü hesaplar.
LengthSquared|Compute squared vector magnitude without a square root.|Karekök almadan vector büyüklüğünün karesini hesaplar.
LengthFast|Compute vector magnitude using the fast approximation.|Hızlı yaklaşımla vector büyüklüğü hesaplar.
Distance|Compute Euclidean distance between vectors.|Vector'lar arasında Öklid uzaklığı hesaplar.
DistanceSquared|Compute squared Euclidean distance.|Öklid uzaklığının karesini hesaplar.
Normalize|Produce the owner's canonical/normalized representation under its explicit policy.|Sahibin açık politikasıyla kanonik/normalize gösterim üretir.
NormalizeFast|Normalize a vector using the fast magnitude approximation.|Hızlı büyüklük yaklaşımıyla vector normalize eder.
NormalizeOr|Normalize a vector or use the supplied fallback under its zero-length policy.|Sıfır-uzunluk politikasıyla normalize eder veya yedeği kullanır.
Normalized|Return a normalized vector value under its zero-length policy.|Sıfır-uzunluk politikasıyla normalize vector döndürür.
NormalizeInPlace|Normalize the writable vector receiver in place.|Yazılabilir vector alıcısını yerinde normalize eder.
IsZero|Test zero components under the declared exact/approximate contract.|Bildirilen tam/yaklaşık sözleşmeyle sıfır bileşenleri denetler.
WithLength|Produce a vector scaled to the requested length.|İstenen uzunluğa ölçeklenmiş vector üretir.
ClampLength|Limit vector magnitude to the requested boundary.|Vector büyüklüğünü istenen sınıra çeker.
MoveTowards|Move toward the target by at most the declared distance step.|En çok belirtilen uzaklık adımıyla hedefe ilerler.
PerpendicularClockwise|Produce the clockwise perpendicular 2D vector.|Saat yönünde dik 2D vector üretir.
PerpendicularCounterClockwise|Produce the counterclockwise perpendicular 2D vector.|Saat yönünün tersine dik 2D vector üretir.
Reflect|Reflect the vector about the declared normal.|Vector'ı belirtilen normale göre yansıtır.
Project|Project the vector onto the supplied direction.|Vector'ı verilen yöne izdüşürür.
AngleRadians|Compute a radian angle for the vector.|Vector'ın radyan açısını hesaplar.
AngleDegrees|Compute a degree angle for the vector.|Vector'ın derece açısını hesaplar.
AngleBetweenRadians|Compute the unsigned angle between vectors in radians.|Vector'lar arası işaretsiz açıyı radyan hesaplar.
AngleBetweenDegrees|Compute the unsigned angle between vectors in degrees.|Vector'lar arası işaretsiz açıyı derece hesaplar.
SignedAngleRadians|Compute the signed angle in radians.|İşaretli açıyı radyan hesaplar.
SignedAngleDegrees|Compute the signed angle in degrees.|İşaretli açıyı derece hesaplar.
FromAngleRadians|Construct a direction vector from a radian angle.|Radyan açıdan yön vector'ı oluşturur.
FromAngleDegrees|Construct a direction vector from a degree angle.|Derece açıdan yön vector'ı oluşturur.
RotateRadians|Rotate the vector through the supplied radian angle.|Vector'ı verilen radyan açıyla döndürür.
RotateDegrees|Rotate the vector through the supplied degree angle.|Vector'ı verilen derece açıyla döndürür.
Slope|Compute the vector slope under its division policy.|Bölme politikasıyla vector eğimini hesaplar.
Aspect|Compute the dimension ratio under its division policy.|Bölme politikasıyla boyut oranını hesaplar.
Area|Multiply the relevant dimensions to obtain area.|İlgili boyutları çarparak alan hesaplar.
Volume|Multiply the relevant dimensions to obtain volume.|İlgili boyutları çarparak hacim hesaplar.
Product|Multiply the components.|Bileşenleri çarpar.
Hadamard|Multiply vectors componentwise.|Vector'ları bileşen bazında çarpar.
Inverse|Compute the componentwise inverse under its division policy.|Bölme politikasıyla bileşensel ters hesaplar.
Zero|Construct the zero vector/value.|Sıfır vector/değer oluşturur.
One|Construct the all-one vector/value.|Tüm bileşenleri bir olan vector/değer oluşturur.
UnitX|Construct the X-axis unit direction.|X ekseni birim yönünü oluşturur.
UnitY|Construct the Y-axis unit direction.|Y ekseni birim yönünü oluşturur.
UnitZ|Construct the Z-axis unit direction.|Z ekseni birim yönünü oluşturur.
UnitW|Construct the W-axis unit direction.|W ekseni birim yönünü oluşturur.
Up|Return the declared upward direction.|Bildirilen yukarı yönü döndürür.
Down|Return the declared downward direction.|Bildirilen aşağı yönü döndürür.
Right|Return the rightward vector or trailing string segment according to the owner.|Sahibine göre sağ vector yönü veya sondaki string parçasını döndürür.
Left|Return the leftward vector or leading string segment according to the owner.|Sahibine göre sol vector yönü veya baştaki string parçasını döndürür.
Forward|Return the declared forward direction.|Bildirilen ileri yönü döndürür.
Backward|Return the declared backward direction.|Bildirilen geri yönü döndürür.
SafeDivValue|Apply the vector helper's defined division/zero fallback policy.|Vector yardımcısının bölme/sıfır yedek politikasını uygular.
SafeModValue|Apply the vector helper's defined remainder/zero fallback policy.|Vector yardımcısının kalan/sıfır yedek politikasını uygular.''')


rows('''Append|Append the supplied content using the owner's storage contract.|Verilen içeriği sahibin depolama sözleşmesiyle sona ekler.
AppendLine|Append text followed by the declared line ending.|Metni belirtilen satır sonuyla ekler.
AppendChar|Append one byte character.|Bir byte karakteri ekler.
AppendCodePoint|Validate and append one Unicode scalar value.|Unicode skaler değerini doğrulayıp ekler.
AppendByte|Append one raw byte.|Bir ham byte ekler.
AppendByteCharacter|Append the byte represented by the supplied character.|Verilen karakterin byte gösterimini ekler.
AppendText|Append text to the selected file.|Seçilen dosyaya metin ekler.
ToLower|Produce lowercase under the module's byte/Unicode contract.|Modülün byte/Unicode sözleşmesiyle küçük harf üretir.
ToUpper|Produce uppercase under the module's byte/Unicode contract.|Modülün byte/Unicode sözleşmesiyle büyük harf üretir.
IsAscii|Test the ASCII range of the declared character/text input.|Karakter/metin girdisinin ASCII aralığını denetler.
IsControl|Test ASCII control-character classification.|ASCII kontrol karakteri sınıfını denetler.
IsWhitespace|Test the module's byte/Unicode whitespace classification.|Modülün byte/Unicode boşluk sınıfını denetler.
IsDigit|Test the declared digit-character classification.|Bildirilen basamak karakteri sınıfını denetler.
IsBinaryDigit|Test for a binary digit character.|İkili basamak karakterini denetler.
IsOctalDigit|Test for an octal digit character.|Sekizli basamak karakterini denetler.
IsHexDigit|Test for a hexadecimal digit character.|Onaltılı basamak karakterini denetler.
IsLower|Test lowercase character classification.|Küçük harf sınıfını denetler.
IsUpper|Test uppercase character classification.|Büyük harf sınıfını denetler.
IsAlpha|Test alphabetic byte-character classification.|Alfabetik byte karakteri sınıfını denetler.
IsAlphaNumeric|Test alphabetic-or-digit byte classification.|Alfabetik veya basamak byte sınıfını denetler.
IsLetter|Test Unicode letter classification.|Unicode harf sınıfını denetler.
IsCombiningMark|Test Unicode combining-mark classification.|Unicode birleştirme işareti sınıfını denetler.
DigitValue|Decode a digit character using the helper's invalid-digit result.|Geçersiz-basamak sonucunu koruyarak basamak karakterini çözer.
HexValue|Decode a hexadecimal digit using the invalid-digit result.|Geçersiz-basamak sonucuyla onaltılı basamak çözer.
FromDigit|Create a digit character using the supplied base/case contract.|Taban/harf sözleşmesiyle basamak karakteri oluşturur.
Compare|Compare values using the module's declared ordering result.|Modülün sıralama sonucuyla değerleri karşılaştırır.
CompareIgnoreCase|Compare byte strings without case distinction under this module's rules.|Modül kurallarıyla byte string'i harf duyarsız karşılaştırır.
EqualsIgnoreCase|Test byte-string equality ignoring case under this module's rules.|Modül kurallarıyla harf duyarsız byte-string eşitliği denetler.
ContainsIgnoreCase|Search byte strings ignoring case under this module's rules.|Modül kurallarıyla harf duyarsız byte-string arar.
ContainsChar|Test whether the byte character occurs.|Byte karakterinin bulunmasını denetler.
StartsWith|Test the supplied prefix.|Verilen öneki denetler.
EndsWith|Test the supplied suffix.|Verilen soneki denetler.
StartsWithIgnoreCase|Test the prefix under the module's case-insensitive rules.|Modülün harf duyarsız kurallarıyla öneki denetler.
EndsWithIgnoreCase|Test the suffix under the module's case-insensitive rules.|Modülün harf duyarsız kurallarıyla soneki denetler.
CountOccurrences|Count matches under the declared occurrence/overlap policy.|Bildirilen oluşum/örtüşme politikasıyla eşleşmeleri sayar.
IndexOfChar|Find the first byte-character position or the declared not-found value.|İlk byte-karakter konumunu veya bulunamama değerini bulur.
LastIndexOfChar|Find the last byte-character position or the not-found value.|Son byte-karakter konumunu veya bulunamama değerini bulur.
SplitWhitespace|Split using the module's whitespace classification.|Modülün boşluk sınıflandırmasıyla böler.
CollapseWhitespace|Collapse whitespace runs under the module's byte rules.|Modülün byte kurallarıyla boşluk dizilerini birleştirir.
IsNullOrWhiteSpace|Test empty/whitespace string content according to the actual string type contract.|Gerçek string sözleşmesine göre boş/boşluk içeriğini denetler.
SliceFrom|Select contents from the supplied starting index.|Verilen başlangıç indisinden içeriği seçer.
RemovePrefix|Remove a matching prefix under this helper's unchanged-input policy.|Yardımcının kaynak-koruma politikasıyla eşleşen öneki kaldırır.
RemoveSuffix|Remove a matching suffix under this helper's unchanged-input policy.|Yardımcının kaynak-koruma politikasıyla eşleşen soneki kaldırır.
EnsurePrefix|Return content with the prefix present without blindly duplicating it.|Öneki körlemesine tekrarlamadan içerikte bulunmasını sağlar.
EnsureSuffix|Return content with the suffix present without blindly duplicating it.|Soneki körlemesine tekrarlamadan içerikte bulunmasını sağlar.
BeforeFirst|Select text before the first delimiter under the missing-delimiter policy.|Eksik-ayırıcı politikasıyla ilk ayırıcı öncesini seçer.
AfterFirst|Select text after the first delimiter under the missing-delimiter policy.|Eksik-ayırıcı politikasıyla ilk ayırıcı sonrasını seçer.
BeforeLast|Select text before the last delimiter under the missing-delimiter policy.|Eksik-ayırıcı politikasıyla son ayırıcı öncesini seçer.
AfterLast|Select text after the last delimiter under the missing-delimiter policy.|Eksik-ayırıcı politikasıyla son ayırıcı sonrasını seçer.
Trim|Remove whitespace at both ends and return the result.|İki uçtaki boşlukları kaldırıp sonucu döndürür.
TrimStart|Remove leading whitespace and return the result.|Baştaki boşlukları kaldırıp sonucu döndürür.
TrimEnd|Remove trailing whitespace and return the result.|Sondaki boşlukları kaldırıp sonucu döndürür.
Capitalize|Apply the module's initial-character capitalization.|Modülün ilk-karakter büyük harf dönüşümünü uygular.
Uncapitalize|Apply the module's initial-character lowercasing.|Modülün ilk-karakter küçük harf dönüşümünü uygular.
Truncate|Limit string content under the declared length/suffix policy.|String içeriğini uzunluk/sonek politikasıyla sınırlar.
ReplaceFirst|Replace the first matching substring.|İlk eşleşen alt string'i değiştirir.
Split|Split contents according to the declared delimiter/pattern contract.|Bildirilen ayırıcı/desen sözleşmesiyle içeriği böler.
Lines|Split text into line values.|Metni satır değerlerine böler.
PadLeft|Pad the leading side up to the requested byte width.|Başı istenen byte genişliğine kadar doldurur.
PadRight|Pad the trailing side up to the requested byte width.|Sonu istenen byte genişliğine kadar doldurur.
ByteAt|Access the explicitly indexed raw byte under its bounds contract.|Sınır sözleşmesiyle belirtilen ham byte'a erişir.
CodePointCount|Count Unicode scalar values, not bytes or graphemes.|Byte/grapheme değil Unicode skaler değerleri sayar.
GraphemeCount|Count Unicode grapheme clusters.|Unicode grapheme kümelerini sayar.
SliceGraphemes|Slice by grapheme start/count rather than UTF-8 byte offsets.|UTF-8 byte offset yerine grapheme başlangıç/sayısıyla dilimler.
DisplayWidth|Compute Unicode display columns rather than font-pixel width.|Font pikseli değil Unicode görüntü sütunu hesaplar.
CaseFold|Produce the Unicode case-folded representation.|Unicode case-folded gösterim üretir.
IsValidUtf8|Validate the UTF-8 byte sequence.|UTF-8 byte dizisini doğrular.
FromUtf8|Validate/decode UTF-8 into the declared Unicode representation.|UTF-8'i bildirilen Unicode gösterimine doğrular/çözer.
FromUtf16|Validate/decode UTF-16, including surrogate-pair rules.|Surrogate-pair kurallarıyla UTF-16 doğrular/çözer.
FromUtf32|Validate Unicode scalar values from UTF-32 input.|UTF-32 girdisinin Unicode skalerlerini doğrular.
ToUtf8|Encode the Unicode input as UTF-8 bytes.|Unicode girdiyi UTF-8 byte olarak kodlar.
ToUtf16|Encode the Unicode input as UTF-16 code units.|Unicode girdiyi UTF-16 code unit olarak kodlar.
ToUtf32|Expose validated Unicode scalar values as UTF-32 data.|Doğrulanmış Unicode skalerleri UTF-32 veri olarak sunar.
IsNormalized|Test whether text is in the declared Unicode normalization form.|Metnin belirtilen Unicode normalizasyon biçiminde olmasını denetler.
NormalizeNfc|Normalize Unicode text to NFC.|Unicode metni NFC biçimine normalize eder.
NormalizeNfd|Normalize Unicode text to NFD.|Unicode metni NFD biçimine normalize eder.
NormalizeNfkc|Normalize Unicode text to NFKC.|Unicode metni NFKC biçimine normalize eder.
NormalizeNfkd|Normalize Unicode text to NFKD.|Unicode metni NFKD biçimine normalize eder.
ReadBytes|Read a declared byte count using the source's EOF/error contract.|Kaynağın EOF/hata sözleşmesiyle belirtilen byte sayısını okur.
ReadString|Read the string using the declared length/encoding format.|Bildirilen uzunluk/kodlama biçimiyle string okur.
WriteBytes|Write a byte sequence without numeric-to-text formatting.|Sayıyı metne biçimlendirmeden byte dizisi yazar.
WriteBlock|Write the specified byte block/range.|Belirtilen byte bloğu/aralığını yazar.
WriteString|Write text using the declared length/encoding format.|Bildirilen uzunluk/kodlama biçimiyle metin yazar.
ReadVarUInt|Decode a variable-length unsigned integer and validate input bounds.|Değişken uzunluklu işaretsiz tamsayı çözer ve girdi sınırlarını doğrular.
WriteVarUInt|Encode an unsigned integer in the declared variable-length format.|İşaretsiz tamsayıyı değişken uzunluk biçiminde kodlar.
EndOfInput|Report exhausted input under the reader's failure contract.|Reader hata sözleşmesiyle tükenmiş girdiyi bildirir.
ReadFailure|Construct/report the reader's structured failure.|Reader'ın yapısal hatasını üretir/bildirir.
EncodeFrame|Encode the declared binary frame envelope and payload.|Binary frame zarfı ve payload'ını kodlar.
DecodeFrame|Validate and decode the binary frame envelope/payload.|Binary frame zarfını/payload'ı doğrular ve çözer.
RleEncode|Encode repeated byte runs in the module's RLE format.|Tekrarlanan byte dizilerini modülün RLE biçimine kodlar.
RleDecode|Validate and decode the module's RLE representation.|Modülün RLE gösterimini doğrular ve çözer.
HexEncode|Encode bytes as hexadecimal text.|Byte'ları onaltılı metne kodlar.
HexDecode|Validate and decode hexadecimal text to bytes.|Onaltılı metni doğrular ve byte'a çözer.
Base64Encode|Encode the supplied bytes as Base64.|Verilen byte'ları Base64 kodlar.
Base64Decode|Validate and decode Base64 input.|Base64 girdisini doğrular ve çözer.
UrlEncode|Percent-encode the declared URL byte-string data.|URL byte-string verisini percent-encode eder.
UrlDecode|Validate and decode percent-encoded byte-string data.|Percent-encoded byte-string verisini doğrular ve çözer.
ParseIni|Parse INI text into the module's configuration value.|INI metnini modülün yapılandırma değerine ayrıştırır.
WriteIni|Write the configuration as INI text.|Yapılandırmayı INI metni olarak yazar.
EncodeField|Quote/escape a CSV field according to CSV delimiter rules.|CSV ayırıcı kurallarıyla alanı tırnaklar/escape eder.
IsMatch|Test regex matching while preserving invalid-pattern errors.|Geçersiz desen hatasını koruyarak regex eşleşmesini denetler.
IsMatchSafe|Apply declared regex safety limits before matching.|Eşleşme öncesi regex güvenlik limitini uygular.
FindAll|Find matches according to the declared result/capture contract.|Sonuç/capture sözleşmesiyle eşleşmeleri bulur.
FindAllMatches|Return detailed regex matches and captures.|Ayrıntılı regex eşleşme ve capture döndürür.
FindAllMatchesSafe|Return detailed matches after declared safety checks.|Güvenlik kontrollerinden sonra ayrıntılı eşleşme döndürür.
Escape|Escape text for the module's regex/JSON syntax.|Metni modülün regex/JSON sözdizimi için escape eder.
PatternLooksSafe|Apply a heuristic regex-pattern safety check, not a proof of bounded execution.|Sınırlı yürütme kanıtı değil sezgisel regex güvenliği denetler.
DefaultLimits|Construct the module's default operation limits.|Modülün varsayılan işlem limitlerini oluşturur.
CheckSafety|Validate a pattern/input against the declared limits.|Desen/girdiyi belirtilen limitlere göre doğrular.
ErrorName|Map the module's error discriminator to a readable name.|Modülün hata ayırıcısını okunabilir ada eşler.
ErrorCode|Expose the module's stable numeric error code.|Modülün sabit sayısal hata kodunu sunar.
ErrorMessage|Return the module's diagnostic error text.|Modülün tanı hata metnini döndürür.
IsValid|Validate the declared handle/value rather than assuming any bit pattern is valid.|Her bit desenini geçerli saymadan handle/değeri doğrular.
NewV4|Generate a version-4 UUID through the declared random source.|Bildirilen rastgele kaynaktan sürüm-4 UUID üretir.
Version|Extract the UUID/version field under its text/value contract.|Metin/değer sözleşmesiyle UUID/version alanını çıkarır.
Variant|Extract the UUID variant classification.|UUID variant sınıfını çıkarır.
IntegerToString|Format the integer using the declared numeric base/case.|Tamsayıyı belirtilen taban/harfle biçimlendirir.
ToHex|Format the numeric value as hexadecimal text.|Sayısal değeri onaltılı metin yapar.
ToHexUpper|Format the numeric value as uppercase hexadecimal.|Sayısal değeri büyük harf onaltılı metin yapar.
ToBinary|Format the numeric value in base two.|Sayısal değeri iki tabanında biçimlendirir.
ToOctal|Format the numeric value in base eight.|Sayısal değeri sekiz tabanında biçimlendirir.
MakeParseResultError|Preserve parse error identity in a ResultError value.|Ayrıştırma hata kimliğini ResultError içinde korur.''')

rows('''Create|Create the module's configured value/resource.|Modülün ayarlı değer/kaynağını oluşturur.
Destroy|Destroy the native resource under its ownership contract.|Native kaynağı sahiplik sözleşmesiyle yok eder.
Make|Construct a value after applying the helper's validation/default policy.|Yardımcının doğrulama/varsayılan politikasıyla değer oluşturur.
Full|Construct a range token covering the supplied array.|Verilen diziyi kapsayan aralık token oluşturur.
Size|Report the owner's size under the declared units.|Sahibin boyutunu belirtilen birimle bildirir.
Name|Return the declared stored/reflected name.|Bildirilen saklı/reflected adı döndürür.
Index|Return the declared selected/reflected position.|Bildirilen seçilmiş/reflected konumu döndürür.
Second|Retrieve the second typed position under the arity contract.|Arity sözleşmesiyle ikinci türlü konumu alır.
Penultimate|Retrieve the position immediately before the last.|Sondan bir önceki konumu alır.
FromI64|Construct an arbitrary-size integer from an i64 value.|i64 değerden keyfi büyüklükte tamsayı oluşturur.
FindOr|Find a matching value or return the supplied fallback.|Eşleşen değeri bulur veya verilen yedeği döndürür.
FailIf|Fail when the supplied condition holds.|Verilen koşul doğruysa hata verir.
NextPoolOwnerId|Allocate the pool owner's identity used in handle validation.|Handle doğrulamada kullanılan pool-owner kimliğini ayırır.
BlockCapacity|Report the byte pool's per-block capacity.|Byte pool'un blok başına kapasitesini bildirir.
Owns|Validate that a rental handle belongs to this owner/generation.|Kiralanmış handle'ın bu owner/generation'a aitliğini doğrular.
Rent|Acquire a reusable pool slot and its validated handle.|Yeniden kullanılabilir pool slot ve denetimli handle edinir.
Return|Return a rented slot to its pool under owner/generation checks.|Owner/generation denetimiyle kiralanmış slot'u iade eder.
WriteByteBuffer|Write buffer contents through the native byte-I/O helper.|Buffer içeriğini native byte-G/Ç yardımcısıyla yazar.
AppendBytes|Append supplied bytes under the builder's storage contract.|Builder depolama sözleşmesiyle verilen byte'ları ekler.
ReserveString|Reserve string capacity through the native builder helper.|Native builder yardımcısıyla string kapasitesi ayırır.
Swap|Exchange the declared values under the ref/ownership contract.|Ref/sahiplik sözleşmesiyle değerleri değiş tokuş eder.
Exists|Test filesystem existence under the native query contract.|Native sorgu sözleşmesiyle dosya sistemi varlığını denetler.
IsFile|Test whether the path identifies a file.|Yolun dosya göstermesini denetler.
IsDirectory|Test whether the path identifies a directory.|Yolun dizin göstermesini denetler.
IsDirectoryEmpty|Test whether a directory has no entries under the query/error contract.|Sorgu/hata sözleşmesiyle dizinin boşluğunu denetler.
IsExecutable|Test the platform's executable-file condition.|Platformun yürütülebilir dosya koşulunu denetler.
CreateDirectories|Create the requested directory hierarchy.|İstenen dizin ağacını oluşturur.
RemoveAll|Recursively remove the selected filesystem tree; this is destructive.|Seçilen dosya ağacını recursive kaldırır; yıkıcı işlemdir.
CopyFile|Copy one file under the overwrite/error policy.|Ezme/hata politikasıyla tek dosya kopyalar.
CopyRecursive|Recursively copy the selected directory contents.|Seçilen dizin içeriğini recursive kopyalar.
MoveFile|Move/rename the selected file under the filesystem error policy.|Dosyayı hata politikasıyla taşır/yeniden adlandırır.
ReplaceFileAtomic|Replace the destination through the module's atomic-replacement operation.|Hedefi modülün atomik değiştirme işlemiyle yeniler.
ListFilesRecursive|Enumerate the selected tree's file paths.|Seçilen ağacın dosya yollarını listeler.
ReadText|Read the file's text while preserving the declared failure result.|Bildirilen hata sonucunu koruyarak dosya metnini okur.
WriteText|Write the file text under the overwrite/error contract.|Ezme/hata sözleşmesiyle dosya metnini yazar.
CurrentPath|Obtain the current filesystem working path.|Mevcut dosya sistemi çalışma yolunu alır.
CurrentDirectory|Obtain the process working directory.|Process çalışma dizinini alır.
SetCurrentDirectory|Change the process working directory.|Process çalışma dizinini değiştirir.
FileSize|Query the selected file's size in bytes.|Seçilen dosyanın byte boyutunu sorgular.
LastWriteTime|Query the file's recorded modification time.|Dosyanın kayıtlı değiştirme zamanını sorgular.
Metadata|Query the structured filesystem metadata record.|Yapısal dosya sistemi metadata kaydını sorgular.
SetExecutable|Set the platform-supported executable permission/state.|Platformun desteklediği yürütme izni/durumunu ayarlar.
MakeExecutable|Apply executable permissions/state through the convenience helper.|Kolaylık yardımcısıyla yürütme izni/durumunu uygular.
EnsureDirectory|Ensure the requested directory exists under the error contract.|Hata sözleşmesiyle istenen dizinin varlığını sağlar.
EnsureParentDirectory|Ensure the destination's parent directory exists.|Hedefin üst dizininin varlığını sağlar.
DeleteIfExists|Remove the selected path when present under the helper's error policy.|Varsa seçilen yolu hata politikasıyla kaldırır.
Touch|Create/update the selected file through the helper's touch contract.|Touch sözleşmesiyle dosyayı oluşturur/günceller.
ReadLines|Read text and split it into declared line values.|Metni okuyup bildirilen satır değerlerine böler.
WriteLines|Write the supplied lines using the line-ending contract.|Verilen satırları satır-sonu sözleşmesiyle yazar.
HasText|Test file text content according to the helper's read/failure policy.|Okuma/hata politikasıyla dosya metin içeriğini denetler.
IsMissing|Classify the filesystem error as a missing-path condition.|Dosya sistemi hatasını eksik-yol olarak sınıflandırır.
Intersects|Test overlap of the declared geometry values.|Bildirilen geometri değerlerinin kesişimini denetler.
Rgb|Construct a color from RGB channels using the declared alpha policy.|Alpha politikasıyla RGB kanallarından renk oluşturur.
Rgba|Construct a color from explicit RGBA channels.|Açık RGBA kanallarından renk oluşturur.
PackRgba|Pack channels into the declared integer representation.|Kanalları bildirilen tamsayı gösterimine paketler.
Fnv1a32|Compute the 32-bit FNV-1a hash.|32 bit FNV-1a hash hesaplar.
Fnv1a64|Compute the 64-bit FNV-1a hash.|64 bit FNV-1a hash hesaplar.
Hash|Compute the module's default noncryptographic FNV-1a hash.|Modülün varsayılan kriptografik olmayan FNV-1a hash'ini hesaplar.
HashValue|Hash a value using the supported representation/equality contract.|Desteklenen gösterim/eşitlik sözleşmesiyle değer hash'ler.
Sha256|Compute the declared SHA-256 text/digest representation.|Bildirilen SHA-256 metin/digest gösterimini hesaplar.
Sha256Digest|Compute the SHA-256 byte digest.|SHA-256 byte digest hesaplar.
Attach|Attach the supplied native file identity under the declared ownership mode.|Native dosya kimliğini belirtilen sahiplik moduyla bağlar.
Open|Open the file using the declared mode/error contract.|Bildirilen mod/hata sözleşmesiyle dosya açar.
IsOpen|Test whether the file resource is open.|Dosya kaynağının açık olduğunu denetler.
IsReadable|Test whether the file mode permits reading.|Dosya modunun okumaya izin vermesini denetler.
IsWritable|Test whether the file mode permits writing.|Dosya modunun yazmaya izin vermesini denetler.
IsAppendOnly|Test append-only file-mode state.|Yalnızca ekleme dosya modunu denetler.
InvalidNativeHandle|Return the native invalid-handle sentinel.|Native geçersiz-handle işaretini döndürür.
Sync|Flush/synchronize the file according to the native operation contract.|Native işlem sözleşmesiyle dosyayı flush/synchronize eder.
Tell|Report the current file offset.|Mevcut dosya offset'ini bildirir.
ReadSome|Read currently requested/available data under the partial-read contract.|Kısmi-okuma sözleşmesiyle istenen/mevcut veriyi okur.
ReadSomeBytes|Read a byte sequence with explicit partial-read behavior.|Açık kısmi-okuma davranışıyla byte dizisi okur.
ReadBytesInto|Read into the supplied byte storage, preserving count/error state.|Sayı/hata durumunu koruyarak verilen byte depolamasına okur.
ReadSomeBytesInto|Read a possibly partial byte count into existing storage.|Mevcut depolamaya kısmi olabilen byte sayısıyla okur.
ReadCount|Read the requested count under the declared EOF/error contract.|İstenen sayıyı EOF/hata sözleşmesiyle okur.
ReadUntil|Read through the declared delimiter/limit contract.|Ayırıcı/limit sözleşmesine göre okur.
WriteBytesRange|Write only the selected byte-array region.|Yalnızca seçilen byte-dizi bölgesini yazar.
HasOpenModeFlag|Test a bit in the file open-mode flags.|Dosya açma-modu bitini denetler.
NativeErrorCodeValue|Expose the numeric native error discriminator.|Sayısal native hata ayırıcısını sunar.
Capture|Run/capture child process output under the declared launch/exit contract.|Başlatma/çıkış sözleşmesiyle child process çıktısını yakalar.
FindExecutable|Resolve an executable using the helper's search policy.|Yardımcının arama politikasıyla executable çözer.
ExecutablePath|Return the current executable's resolved path.|Mevcut executable'ın çözülmüş yolunu döndürür.
ExecutableSuffix|Return the target platform's executable suffix.|Hedef platform executable uzantısını döndürür.
SharedLibrarySuffix|Return the platform's shared-library suffix.|Platform shared-library uzantısını döndürür.
StaticLibrarySuffix|Return the platform's static-library suffix.|Platform static-library uzantısını döndürür.
ReadStdout|Read the child process's stdout pipe.|Child process stdout pipe'ını okur.
ReadStderr|Read the child process's stderr pipe.|Child process stderr pipe'ını okur.
ReadAllStdout|Read the remaining child stdout under its EOF policy.|Kalan child stdout'u EOF politikasıyla okur.
ReadAllStderr|Read the remaining child stderr under its EOF policy.|Kalan child stderr'i EOF politikasıyla okur.
WriteStdin|Write bytes/text to the child's stdin pipe.|Child stdin pipe'ına byte/metin yazar.
CloseStdin|Close the child-input pipe to signal end of input.|Girdi sonunu bildirmek için child input pipe'ını kapatır.
IsRunning|Query whether the child process is still running.|Child process'in hâlâ çalışmasını sorgular.
Terminate|Request native child-process termination under the OS contract.|OS sözleşmesiyle child-process sonlandırma ister.
Resolve|Resolve a host/service into the declared network addresses.|Host/service'i bildirilen ağ adreslerine çözer.
Connect|Connect the socket under the declared timeout/error policy.|Socket'i timeout/hata politikasıyla bağlar.
Listen|Create a listening socket using the requested address/backlog.|İstenen adres/backlog ile dinleyen socket oluşturur.
Accept|Accept a connection from the listener.|Listener'dan bağlantı kabul eder.
BindUdp|Bind a UDP socket to the requested local endpoint.|UDP socket'i yerel uç noktaya bağlar.
SendTo|Send a UDP payload to the declared destination.|UDP payload'ı belirtilen hedefe gönderir.
ReceiveFrom|Receive a datagram together with the declared sender metadata.|Datagram'ı bildirilen gönderici metadata'sıyla alır.
LocalPort|Query the socket/listener's bound local port.|Socket/listener'ın bağlı yerel portunu sorgular.
SetTimeout|Configure the socket's declared timeout value/units.|Socket'in timeout değer/birimini ayarlar.
ParseUri|Parse URI components without implying a full HTTP client.|Tam HTTP client vaadi olmadan URI parçalarını ayrıştırır.
WatchFile|Observe file changes through the portable asynchronous watcher.|Portable async watcher ile dosya değişimini gözler.
FromExtension|Map a filename extension to the declared MIME fallback/type.|Dosya uzantısını MIME yedek/türüne eşler.
IsText|Classify the MIME value as textual under the lookup table.|MIME değerini tabloya göre metinsel sınıflandırır.
Translate|Look up application-supplied catalog text under its missing-key policy.|Uygulamanın katalog metnini eksik-anahtar politikasıyla arar.
TranslateOr|Look up catalog text or use the caller's fallback.|Katalog metnini veya çağıranın yedeğini kullanır.
IsDisposed|Test whether the resource has already been disposed.|Kaynağın önceden dispose edildiğini denetler.
MakeOwned|Construct a wrapper with explicit release authority.|Açık bırakma yetkili sarmal oluşturur.
MakeBorrowed|Construct a non-owning resource wrapper.|Sahip olmayan kaynak sarmalı oluşturur.
Collect|Collect the declared successful results, preserving failure according to the operation.|Başarılı sonuçları toplar; hatayı işlem sözleşmesiyle korur.
Sequence|Sequence the declared result values into the aggregate outcome.|Result değerlerini birleşik sonuca sıralar.
ErrLike|Re-express the supplied error in the declared Result type.|Verilen hatayı bildirilen Result türünde yeniden sunar.
ToOption|Convert using the explicitly chosen loss/preservation-of-error contract.|Açıkça seçilen hata kaybı/koruma sözleşmesiyle Option'a çevirir.
ToResult|Convert optional presence/absence using the supplied Result error.|Verilen Result hatasıyla var/yok durumunu dönüştürür.
ResultToOption|Convert Result to explicit optional data, discarding the error as declared.|Bildirildiği gibi hatayı atarak Result'ı isteğe bağlı veriye çevirir.
FromResult|Construct optional data from the declared Result source.|Bildirilen Result kaynağından isteğe bağlı veri oluşturur.
Transpose|Exchange the declared Option/Result nesting while preserving each case.|Her durumu koruyarak Option/Result iç içe sırasını değiştirir.
TransposeOptionResult|Exchange Option/Result nesting under the explicit conversion contract.|Açık dönüşüm sözleşmesiyle Option/Result sırasını değiştirir.
Zip|Combine present optional payloads under the declared tuple/pair contract.|Var optional payload'ları tuple/pair sözleşmesiyle birleştirir.''')

rows('''Print|Write the supplied values to console using the declared formatting/status contract.|Verilen değerleri biçim/status sözleşmesiyle konsola yazar.
PrintLine|Write values followed by the configured console line ending.|Değerleri ayarlı konsol satır sonuyla yazar.
PrintFormat|Write using the declared formatting template and argument pack.|Bildirilen biçim şablonu ve argüman pack'iyle yazar.
PrintLineFormat|Write formatted contents followed by the line ending.|Biçimlendirilmiş içeriği satır sonuyla yazar.
PrintSpace|Write the declared spacing to console.|Bildirilen boşluğu konsola yazar.
Format|Format the declared values/template into the returned representation.|Değer/şablonu dönen gösterime biçimlendirir.
WriteSlice|Write the selected string region to console.|Seçilen string bölgesini konsola yazar.
WriteBuffer|Write the supplied byte/character buffer to console.|Verilen byte/karakter buffer'ı konsola yazar.
WriteDecimal|Write a decimal numeric representation with the declared options.|Ondalık sayıyı bildirilen seçeneklerle yazar.
WriteDecimalLine|Write decimal contents followed by the line ending.|Ondalık içeriği satır sonuyla yazar.
WriteError|Write contents to the error output stream.|İçeriği hata çıktı akışına yazar.
WriteErrorLine|Write an error-output line.|Hata çıktı satırı yazar.
WriteRepeat|Write the supplied contents repeatedly.|Verilen içeriği tekrarlı yazar.
WriteJoined|Write values joined with the supplied separator.|Değerleri verilen ayırıcıyla yazar.
WriteEachLine|Write each value as a separate line.|Her değeri ayrı satır olarak yazar.
Input|Read console input under the declared input/error contract.|Girdi/hata sözleşmesiyle konsoldan okur.
InputN|Read up to the requested console input count.|İstenen konsol girdi sayısına kadar okur.
InputChar|Read one console byte character.|Konsoldan bir byte karakteri okur.
InputWord|Read the next console word.|Sıradaki konsol sözcüğünü okur.
InputUntil|Read console input until the declared delimiter/limit.|Ayırıcı/limite kadar konsol girdisi okur.
BackgroundColor|Read/set console background color according to this overload's parameters.|Overload parametrelerine göre konsol arka plan rengini okur/ayarlar.
ForegroundColor|Read/set console foreground color according to this overload's parameters.|Overload parametrelerine göre konsol yazı rengini okur/ayarlar.
Title|Read/set the terminal title according to this overload's parameters.|Overload parametrelerine göre terminal başlığını okur/ayarlar.
Capabilities|Query terminal capability support, including redirected/noninteractive contexts.|Yönlendirilmiş/etkileşimsiz bağlam dahil terminal yeteneklerini sorgular.
HasModifier|Test the requested console key-modifier bit.|İstenen konsol tuş-modifier bitini denetler.
ClearLastError|Clear the console wrapper's recorded error state.|Konsol sarmalının kayıtlı hata durumunu temizler.
LastError|Return the previously recorded console error record.|Önceden kaydedilen konsol hata kaydını döndürür.
LastResultError|Adapt the last console error into ResultError.|Son konsol hatasını ResultError'a uyarlar.
LastStatusCode|Read the previous console status code.|Önceki konsol status kodunu okur.
LastErrorDomainCode|Read the previous console error-domain code.|Önceki konsol hata-domain kodunu okur.
LastNativeCode|Read the previous console native error code.|Önceki konsol native hata kodunu okur.
LastErrorLine|Read the recorded error source-line context.|Kayıtlı hatanın kaynak satır bağlamını okur.
LastErrorFile|Read the recorded error source-file context.|Kayıtlı hatanın kaynak dosya bağlamını okur.
StatusName|Format the console status discriminator as a name.|Konsol status ayırıcısını ad olarak biçimlendirir.
StatusCodeValue|Expose the numeric console status code.|Sayısal konsol status kodunu sunar.
ErrorDomainName|Format the error-domain discriminator as a name.|Hata-domain ayırıcısını ad olarak biçimlendirir.
ResultFromStatus|Adapt console status/error state into the declared Result.|Konsol status/hata durumunu bildirilen Result'a uyarlar.
Failed|Test the declared failure-status condition.|Bildirilen başarısız-status koşulunu denetler.
Beep|Request the supported terminal/system beep.|Desteklenen terminal/sistem sesini ister.
FlushError|Flush buffered error output.|Buffer'lı hata çıktısını flush eder.
FlushOut|Flush buffered normal console output.|Buffer'lı normal konsol çıktısını flush eder.
ReadHidden|Read console input using the declared hidden-input policy.|Gizli-girdi politikasıyla konsoldan okur.
ReadKey|Read a console key-event record.|Konsol tuş olayı kaydını okur.
ResetColor|Restore the terminal's declared default colors.|Terminalin belirtilen varsayılan renklerini kurar.
MoveBufferArea|Move the selected console-buffer region.|Seçilen konsol buffer bölgesini taşır.
OpenStandardError|Open/describe the standard error stream under the wrapper's ownership contract.|Sahiplik sözleşmesiyle standart hata akışını açar/betimler.
OpenStandardInput|Open/describe the standard input stream under the wrapper's ownership contract.|Sahiplik sözleşmesiyle standart girdi akışını açar/betimler.
OpenStandardOutput|Open/describe the standard output stream under the wrapper's ownership contract.|Sahiplik sözleşmesiyle standart çıktı akışını açar/betimler.
Now|Read the module's current monotonic/time instant in its declared representation.|Modülün mevcut monoton/zaman anını bildirilen gösterimde okur.
Memory|Observe process memory counters where the platform supports them.|Platform destekliyorsa process bellek sayaçlarını gözler.
AllocationAvailable|Test whether allocation diagnostics are available for this build.|Bu build'de allocation tanılamasının bulunmasını denetler.
BeginAllocations|Begin an explicitly instrumented allocation observation window.|Açık ölçümlenmiş allocation gözlem penceresini başlatır.
Allocations|Read the allocation diagnostic snapshot.|Allocation tanı snapshot'ını okur.
EndAllocations|End the allocation diagnostic window.|Allocation tanı penceresini bitirir.
Input|Supply the declared runtime input/read operation according to the module.|Modüle göre bildirilen runtime girdi/okuma işlemini sağlar.
Consume|Consume the declared input or publish a benchmark sink according to the owner.|Sahibine göre bildirilen girdiyi tüketir veya benchmark sink yayımlar.
Execute|Execute the benchmark callback under the declared measurement contract.|Benchmark callback'ini ölçüm sözleşmesiyle yürütür.
Fingerprint|Hash/identify the declared source/artifact inputs.|Bildirilen kaynak/çıktı girdilerini hash'ler/kimliklendirir.
SelfFingerprint|Identify the running benchmark artifact.|Çalışan benchmark çıktısını kimliklendirir.
Environment|Capture the declared benchmark environment metadata.|Benchmark ortam metadata'sını alır.
Samples|Return the report's recorded measurement samples.|Raporun ölçüm örneklerini döndürür.
Summary|Return the report's computed statistics.|Raporun hesaplanan istatistiğini döndürür.
NanosecondsPerOperation|Return normalized nanoseconds per declared operation.|Bildirilen işlem başına normalize nanosaniyeyi döndürür.
Checksum|Return the benchmark's correctness/observable checksum.|Benchmark doğruluk/gözlemlenebilir checksum'ını döndürür.
Operations|Report the executed operation count.|Yürütülen işlem sayısını bildirir.
Sorted|Produce an ordered copy of the declared values.|Bildirilen değerlerin sıralı kopyasını üretir.
Percentile|Compute the declared sample percentile.|Bildirilen örnek percentile değerini hesaplar.
QuantileSorted|Compute a quantile from already ordered observations.|Önceden sıralı gözlemlerden quantile hesaplar.
Analyze|Compute descriptive benchmark statistics.|Benchmark özet istatistiğini hesaplar.
AnalyzeWithLimits|Compute statistics and apply the explicit qualification limits.|İstatistik hesaplar ve açık uygunluk limitlerini uygular.
Calibrate|Select a workload repetition count under the target measurement duration.|Hedef ölçüm süresine göre iş tekrar sayısı seçer.
Protocol|Construct the declared machine-readable benchmark protocol record.|Makinece okunabilir benchmark protokol kaydı oluşturur.
WorkerCount|Report continuation/CPU executor worker capacity.|Devam/CPU executor worker kapasitesini bildirir.
BlockingWorkerCount|Report dedicated blocking-worker capacity.|Özel blocking-worker kapasitesini bildirir.
BlockingQueueCapacity|Report the bounded blocking queue capacity.|Sınırlı blocking kuyruğu kapasitesini bildirir.
BlockingPendingCount|Report queued blocking work.|Kuyruktaki blocking iş sayısını bildirir.
IoWorkerCount|Report portable I/O-worker capacity.|Portable G/Ç worker kapasitesini bildirir.
IoQueueCapacity|Report bounded I/O queue capacity.|Sınırlı G/Ç kuyruk kapasitesini bildirir.
IoPendingCount|Report queued I/O work.|Kuyruktaki G/Ç iş sayısını bildirir.
WithCancellation|Await/execute the declared work with the supplied cooperative cancellation token.|İşi verilen işbirlikli iptal token'ıyla bekler/yürütür.
PresentWhenReady|Produce the declared present outcome when completion is ready.|Tamamlanma hazırken belirtilen var sonucunu üretir.
AbsentAfter|Produce the declared absence outcome after the timeout.|Timeout sonrası bildirilen yokluk sonucunu üretir.
CompletedWhenReady|Produce the declared completion outcome when ready.|Hazırken bildirilen tamamlanma sonucunu üretir.
IncompleteAfter|Produce the declared not-completed outcome after timeout.|Timeout sonrası tamamlanmamış sonucunu üretir.
TimeoutOption|Apply timeout with the explicitly optional completion result.|Açık optional tamamlanma sonucuyla timeout uygular.
TimeoutCompleted|Apply timeout with the declared completion-status result.|Tamamlanma-status sonucuyla timeout uygular.
ReceiveFor|Wait for channel data up to the declared timeout.|Timeout'a kadar kanal verisi bekler.
LiveProcessCount|Report the runtime's live tracked process-resource count.|Runtime'ın izlediği canlı process-kaynak sayısını bildirir.
LiveSocketCount|Report the runtime's live tracked socket-resource count.|Runtime'ın izlediği canlı socket-kaynak sayısını bildirir.
LiveResourceCount|Report the runtime's live tracked native-resource count.|Runtime'ın izlediği canlı native-kaynak sayısını bildirir.
SystemSeed|Acquire an operating-system-derived PRNG seed.|İşletim sistemi kaynaklı PRNG seed alır.
SecureBytes|Acquire random bytes from the declared secure OS source.|Güvenli OS kaynağından rastgele byte edinir.
NextU32|Advance the generator and produce its u32 output.|Üreteci ilerletip u32 çıktısını üretir.
NextU64|Advance the generator and produce its u64 output.|Üreteci ilerletip u64 çıktısını üretir.
NextF64|Advance the generator and produce its declared f64 sample.|Üreteci ilerletip f64 örneğini üretir.
NextI32|Advance the generator using the declared integer-bound contract.|Tamsayı sınır sözleşmesiyle üreteci ilerletir.
NextBool|Advance the generator and produce a boolean sample.|Üreteci ilerletip boolean örnek üretir.
Seed|Initialize/reseed the selected pseudorandom generator.|Seçilen sözde rastgele üreteci başlatır/yeniden seed eder.
Next|Advance the selected pseudorandom generator.|Seçilen sözde rastgele üreteci ilerletir.''')

rows('''NewLine|Read the console's configured newline text.|Konsolun ayarlı satır sonu metnini okur.
GetUser|Read a persistent user-environment value under its absence/error contract.|Kalıcı kullanıcı ortamını yokluk/hata sözleşmesiyle okur.
HasUser|Test persistent user-environment key presence.|Kalıcı kullanıcı ortamı anahtar varlığını denetler.
SetUser|Set the persistent user-environment value.|Kalıcı kullanıcı ortamı değerini ayarlar.
RemoveUser|Remove a persistent user-environment entry.|Kalıcı kullanıcı ortamı kaydını kaldırır.
UserPathContains|Test membership in the user's PATH under platform path rules.|Platform yol kurallarıyla kullanıcı PATH üyeliğini denetler.
AddUserPath|Add a user-PATH entry through the helper's duplicate handling.|Tekrar denetimiyle kullanıcı PATH kaydı ekler.
RemoveUserPath|Remove the selected user-PATH entry without deleting unrelated entries.|İlgisiz kayıtları silmeden kullanıcı PATH girdisini kaldırır.
DuplicateKeys|Identify duplicate environment keys under the platform's naming rules.|Platform adlandırma kurallarıyla yinelenen ortam anahtarlarını bulur.
TemporaryDirectory|Return the platform's temporary-directory location.|Platform geçici dizin konumunu döndürür.
HomeDirectory|Return the current user's home-directory location.|Geçerli kullanıcının ev dizinini döndürür.
CacheDirectory|Return the application/user cache-directory location.|Uygulama/kullanıcı cache dizinini döndürür.
ConfigDirectory|Return the application/user configuration-directory location.|Uygulama/kullanıcı yapılandırma dizinini döndürür.
DataDirectory|Return the application/user data-directory location.|Uygulama/kullanıcı veri dizinini döndürür.
RuntimeDirectory|Return the platform's runtime-directory convention.|Platformun runtime dizini konumunu döndürür.
Handle|Mark the event as handled under the event contract.|Olayı sözleşmesine göre işlenmiş işaretler.
ClearPayload|Clear/release the event's stored payload.|Olayın saklı payload'ını temizler/bırakır.
ClearContext|Clear/release the event's stored context.|Olayın saklı bağlamını temizler/bırakır.
HasPayload|Test whether event payload data is present.|Olay payload verisinin varlığını denetler.
HasContext|Test whether event context data is present.|Olay bağlam verisinin varlığını denetler.
OpenAppendBinaryFile|Open a binary file for append using the declared mode/error contract.|Binary dosyayı ekleme moduyla açar.
OpenAppendText|Open a text file for append using the declared mode/error contract.|Metin dosyasını ekleme moduyla açar.
OpenReadBinaryFile|Open a binary file for reading.|Binary dosyayı okumak için açar.
OpenReadText|Open a text file for reading.|Metin dosyasını okumak için açar.
OpenWriteBinaryFile|Open a binary file for writing under its overwrite policy.|Ezme politikasıyla binary dosyayı yazmak için açar.
OpenWriteText|Open a text file for writing under its overwrite policy.|Ezme politikasıyla metin dosyasını yazmak için açar.
FileResultError|Adapt file-open/close status to structured Result error identity.|Dosya açma/kapama durumunu yapısal Result hatasına uyarlar.
ReadResultError|Adapt read status to structured Result error identity.|Okuma durumunu yapısal Result hatasına uyarlar.
WriteResultError|Adapt write status to structured Result error identity.|Yazma durumunu yapısal Result hatasına uyarlar.
WriteLineValue|Write the typed value followed by the configured line ending.|Türlü değeri ayarlı satır sonuyla yazar.
DefaultParseOptions|Construct the JSON parser's default limit/options value.|JSON parser varsayılan limit/seçenek değerini oluşturur.
SkipWhitespace|Advance the parser through permitted JSON whitespace.|Parser'ı izinli JSON boşluklarından ilerletir.
ParseStringToken|Parse/validate the next JSON string token and its escapes.|Sonraki JSON string token ve escape'lerini ayrıştırır/doğrular.
ParseNumberValue|Parse a JSON number while preserving its numeric-text contract.|Sayısal metin sözleşmesini koruyarak JSON sayısı ayrıştırır.
ParseArrayValue|Parse a JSON array and recursively validate its children.|JSON dizisi ve çocuklarını özyinelemeli doğrular/ayrıştırır.
ParseObjectValue|Parse a JSON object's fields under the declared duplicate-key/limit policy.|JSON object alanlarını tekrar-anahtar/limit politikasıyla ayrıştırır.
ParseAny|Select and parse the next JSON value category.|Sonraki JSON değer kategorisini seçip ayrıştırır.
IsNull|Test the JSON null category, not missing-key state.|Eksik anahtar değil JSON null kategorisini denetler.
IsBool|Test the JSON boolean category.|JSON boolean kategorisini denetler.
IsInteger|Test the declared JSON integer-number classification.|JSON tamsayı sınıfını denetler.
IsNumber|Test the JSON numeric category.|JSON sayı kategorisini denetler.
IsString|Test the JSON string category.|JSON string kategorisini denetler.
IsArray|Test the JSON array category.|JSON dizi kategorisini denetler.
IsObject|Test the JSON object category.|JSON object kategorisini denetler.
Bool|Construct/serialize the declared boolean JSON value.|Bildirilen boolean JSON değerini oluşturur/yazar.
BoolValue|Construct a boolean JSON node.|Boolean JSON düğümü oluşturur.
Number|Construct/serialize the declared JSON number.|Bildirilen JSON sayısını oluşturur/yazar.
NumberValue|Construct a numeric JSON node using the declared finite-number policy.|Sonlu-sayı politikasıyla sayısal JSON düğümü oluşturur.
NumberTextValue|Validate/preserve the supplied JSON numeric spelling.|Verilen JSON sayısının yazımını doğrular/korur.
IntegerValue|Construct an exact integer JSON value.|Tam tamsayı JSON değeri oluşturur.
String|Construct/serialize a quoted JSON string.|Tırnaklı JSON string oluşturur/yazar.
StringValue|Construct a JSON string node.|JSON string düğümü oluşturur.
Array|Construct/serialize a JSON array from the supplied elements.|Verilen elemanlardan JSON dizisi oluşturur/yazar.
ArrayValue|Construct a JSON array node.|JSON dizi düğümü oluşturur.
Object|Construct/serialize the declared JSON object fields.|JSON object alanlarını oluşturur/yazar.
ObjectValue|Construct a JSON object node.|JSON object düğümü oluşturur.
Field|Construct/serialize one quoted-name JSON field.|Tırnaklı adlı JSON alanını oluşturur/yazar.
Null|Construct/serialize the JSON null value.|JSON null değerini oluşturur/yazar.
NullValue|Construct a JSON null node.|JSON null düğümü oluşturur.
NumberTextOr|Return exact numeric text or the declared fallback.|Tam sayısal metni veya yedeği döndürür.
IntegerTextOr|Return integer numeric text or the declared fallback.|Tamsayı metnini veya yedeği döndürür.
Indent|Produce the JSON writer's requested indentation.|JSON writer'ın istediği girintiyi üretir.
WriteValue|Write one JSON value through the configured writer policy.|JSON değerini ayarlı writer politikasıyla yazar.
WritePretty|Write JSON with the declared indentation/options.|JSON'u girinti/seçeneklerle yazar.
DecodePointerToken|Decode JSON Pointer escape tokens rather than ordinary URI escaping.|Normal URI değil JSON Pointer escape token çözer.
Pointer|Resolve a JSON Pointer under the missing/invalid-path contract.|Eksik/geçersiz yol sözleşmesiyle JSON Pointer çözer.
MergePatch|Apply JSON Merge Patch semantics to the target value.|Hedefe JSON Merge Patch semantiği uygular.
Quote|Produce the module's escaped/quoted JSON string form.|Modülün escape edilmiş/tırnaklı JSON string biçimini üretir.
Unquote|Validate/decode the quoted JSON string form.|Tırnaklı JSON string biçimini doğrular/çözer.
TextField|Construct a structured text-valued log field.|Yapısal metin log alanı oluşturur.
NumberField|Construct a structured numeric log field.|Yapısal sayısal log alanı oluşturur.
BoolField|Construct a structured boolean log field.|Yapısal boolean log alanı oluşturur.
LevelName|Return the readable log-level name.|Okunabilir log seviye adını döndürür.
LevelRank|Return the log-level filtering rank.|Log seviye filtre sırasını döndürür.
Enabled|Test whether the logger permits the supplied level.|Logger'ın verilen seviyeye izin vermesini denetler.
Trace|Emit a trace-level log record.|Trace seviyesinde log kaydı yazar.
Debug|Emit a debug-level log record.|Debug seviyesinde log kaydı yazar.
Info|Emit an info-level log record.|Info seviyesinde log kaydı yazar.
Warn|Emit a warning-level log record.|Warning seviyesinde log kaydı yazar.
Error|Emit an error-level log record.|Error seviyesinde log kaydı yazar.
Critical|Emit a critical-level log record.|Critical seviyesinde log kaydı yazar.
TypeCount|Count the declared generic type pack.|Bildirilen generic tür pack'ini sayar.
ContainsType|Test membership in the declared type pack.|Tür pack üyeliğini denetler.
AllSame|Test whether the declared pack types are all identical.|Pack türlerinin tümünün aynı olduğunu denetler.
UniqueCount|Count distinct declared pack types/values under the operation contract.|Sözleşmeye göre farklı pack tür/değerlerini sayar.
CountValues|Count the supplied value-pack items.|Value-pack öğelerini sayar.
SecondValue|Retrieve the second const/value-pack item.|İkinci const/value-pack öğesini alır.
PenultimateValue|Retrieve the value-pack item before the last.|Sondan bir önceki value-pack öğesini alır.
ReplaceSecond|Produce the declared value with its second position replaced.|İkinci konumu değiştirilmiş değer üretir.
ReplaceLast|Produce the declared value with its last position replaced.|Son konumu değiştirilmiş değer üretir.
ReplacePenultimate|Produce the value with its penultimate position replaced.|Sondan bir önceki konumu değiştirilmiş değer üretir.
Absolute|Resolve an absolute path under the current-base/error contract.|Mevcut taban/hata sözleşmesiyle absolute yol çözer.
AbsoluteFrom|Resolve an absolute path using the explicit base.|Açık tabanla absolute yol çözer.
Canonical|Resolve the filesystem's canonical path and symlinks under its error policy.|Hata politikasıyla canonical dosya yolu/symlink çözer.
Relative|Compute the declared relative path.|Bildirilen relative yolu hesaplar.
RelativeTo|Compute a path relative to the explicit base.|Açık tabana göre relative yol hesaplar.
IsAbsolute|Test lexical absolute-path form.|Sözcüksel absolute yol biçimini denetler.
IsRelative|Test lexical relative-path form.|Sözcüksel relative yol biçimini denetler.
FileName|Extract the final filename component.|Son dosya adı parçasını alır.
Stem|Extract the filename stem under the platform path rules.|Platform yol kurallarıyla dosya kök adını alır.
Extension|Extract the filename extension.|Dosya uzantısını alır.
RootName|Extract the platform root-name component.|Platform root-name parçasını alır.
RootPath|Extract the path root.|Yol kökünü alır.
ParentPath|Extract the parent path lexically.|Üst yolu sözcüksel alır.
ChangeExtension|Produce a path with the extension changed.|Uzantısı değiştirilmiş yol üretir.
Equivalent|Query whether two filesystem paths identify equivalent files.|İki yolun eşdeğer dosyayı gösterdiğini sorgular.
HasParent|Test for a parent-path component.|Üst yol parçasını denetler.
HasExtension|Test for an extension component.|Uzantı parçasını denetler.
HasRoot|Test for a root component.|Kök parçasını denetler.
HasFileName|Test for a filename component.|Dosya adı parçasını denetler.
FileNameWithoutExtension|Extract the final filename without its extension.|Son dosya adını uzantısız alır.
DirectoryName|Extract the containing directory path.|İçeren dizin yolunu alır.
BaseName|Extract the helper's final filename/base component.|Yardımcının son dosya/taban parçasını alır.
RemoveExtension|Produce a path with its extension removed.|Uzantısı kaldırılmış yol üretir.
EnsureExtension|Ensure the requested extension under the helper's replacement policy.|Değiştirme politikasıyla istenen uzantıyı sağlar.
ReplaceFileName|Produce a path with a new final filename.|Yeni son dosya adlı yol üretir.
ReplaceStem|Produce a path with a new filename stem.|Yeni dosya kök adlı yol üretir.
Segments|Split the path into declared components.|Yolu bildirilen parçalara böler.
Depth|Count path components under the root policy.|Kök politikasıyla yol parçası sayar.
Ancestor|Select the declared ancestor level of a path.|Yolun belirtilen üst düzeyini seçer.
CurrentOperatingSystem|Return the compiled/runtime operating-system discriminator.|İşletim sistemi ayırıcısını döndürür.
CurrentArchitecture|Return the target architecture discriminator.|Hedef mimari ayırıcısını döndürür.
OperatingSystemName|Return the readable operating-system name.|Okunabilir işletim sistemi adını döndürür.
ArchitectureName|Return the readable architecture name.|Okunabilir mimari adını döndürür.
PointerBits|Report the target pointer width in bits.|Hedef pointer genişliğini bit olarak bildirir.
IsLittleEndian|Test native little-endian byte order.|Native little-endian byte sırasını denetler.
HardwareThreadCount|Report the platform's hardware-concurrency hint.|Platform hardware-concurrency ipucunu bildirir.
PathListSeparator|Return the native PATH-list separator.|Native PATH-list ayırıcısını döndürür.
NativeNewLine|Return the platform's conventional line ending.|Platformun geleneksel satır sonunu döndürür.
IsWindows|Test the Windows platform discriminator.|Windows platformunu denetler.
IsLinux|Test the Linux platform discriminator.|Linux platformunu denetler.
IsMacOS|Test the macOS platform discriminator.|macOS platformunu denetler.
IsUnixLike|Test the declared Unix-like platform set.|Bildirilen Unix-like platform kümesini denetler.
MakeProcessResultError|Adapt process failures to structured ResultError.|Process hatasını yapısal ResultError'a uyarlar.
NetError|Construct the network error with native/status context.|Native/status bağlamlı ağ hatası oluşturur.
PathFailure|Construct the path operation's structured error.|Yol işleminin yapısal hatasını oluşturur.
FromValue|Convert an underlying enum/flagset representation through the validation contract.|Alttaki enum/flagset gösterimini doğrulama sözleşmesiyle çevirir.
Describe|Build the reflected type descriptor from the declared metadata.|Metadata'dan reflected tür betimleyicisi oluşturur.
UnderlyingType|Return the declared underlying enum/flagset type metadata.|Bildirilen enum/flagset alt tür metadata'sını döndürür.
BaseTypes|Return reflected base/interface type identities.|Reflected taban/interface tür kimliklerini döndürür.
GenericArguments|Return the concrete reflected generic arguments.|Somut reflected generic argümanları döndürür.
GenericParameterNames|Return declared generic parameter names.|Bildirilen generic parametre adlarını döndürür.
CompareText|Compare semantic-version text through semantic parsing, not lexical order.|Sürüm metnini sözcüksel değil semantic parse ile karşılaştırır.
Major|Extract the major version component.|Major sürüm bileşenini alır.
Minor|Extract the minor version component.|Minor sürüm bileşenini alır.
Patch|Extract the patch version component.|Patch sürüm bileşenini alır.
Packed|Expose the packed u64 version representation.|Paketlenmiş u64 sürüm gösterimini sunar.
SetMajor|Replace the major component under packing bounds.|Paketleme sınırlarıyla major bileşeni değiştirir.
SetMinor|Replace the minor component under packing bounds.|Paketleme sınırlarıyla minor bileşeni değiştirir.
SetPatch|Replace the patch component under packing bounds.|Paketleme sınırlarıyla patch bileşeni değiştirir.
ParsePacked|Parse text into the packed version representation.|Metni paketlenmiş sürüm gösterimine ayrıştırır.
ParseDetailed|Parse full semantic-version components including prerelease/build data.|Prerelease/build dahil tam semantic-version ayrıştırır.
ParseSemantic|Parse the detailed semantic-version value.|Ayrıntılı semantic-version değerini ayrıştırır.
FormatJsonNumber|Format a JSON number using locale-independent numeric rules.|JSON sayısını locale bağımsız sayısal kurallarla biçimlendirir.
IsValidJsonNumber|Validate JSON number spelling.|JSON sayı yazımını doğrular.
IsJsonInteger|Test JSON integer-number spelling.|JSON tamsayı yazımını denetler.
MakeCodec|Construct the explicitly typed encoder/decoder pair.|Açık türlü encoder/decoder çifti oluşturur.
EncodeWith|Encode using the supplied codec.|Verilen codec ile kodlar.
DecodeWith|Decode using the supplied codec.|Verilen codec ile çözer.
ToJson|Produce JSON through the declared serialization contract.|Serileştirme sözleşmesiyle JSON üretir.
NullJson|Produce the JSON null representation.|JSON null gösterimi üretir.
ArrayJson|Produce a JSON array representation.|JSON dizi gösterimi üretir.
ObjectJson|Produce a JSON object representation.|JSON object gösterimi üretir.
FieldJson|Produce a quoted-name JSON field.|Tırnaklı adlı JSON alanı üretir.
EscapeJson|Escape content for a JSON string.|İçeriği JSON string için escape eder.
QuoteJson|Produce a complete quoted JSON string.|Tam tırnaklı JSON string üretir.
UnquoteJson|Validate/decode quoted JSON text.|Tırnaklı JSON metnini doğrular/çözer.
Nanoseconds|Construct/report duration in nanoseconds according to the owner/parameters.|Sahip/parametreye göre nanosaniyede süre oluşturur/bildirir.
Microseconds|Construct/report duration in microseconds.|Mikrosaniyede süre oluşturur/bildirir.
Milliseconds|Construct/report duration in milliseconds.|Milisaniyede süre oluşturur/bildirir.
Seconds|Construct/report duration in seconds.|Saniyede süre oluşturur/bildirir.
Elapsed|Compute elapsed monotonic duration from the stored instant.|Saklı andan geçen monoton süreyi hesaplar.
IsUtc|Test the UTC date-time representation flag.|UTC date-time bayrağını denetler.
IsLocal|Test the local date-time representation flag.|Yerel date-time bayrağını denetler.
ToIso8601|Format the date-time in the declared ISO 8601 form.|Date-time değerini ISO 8601 biçimine getirir.
FormatIso8601|Format the supplied date-time as ISO 8601.|Verilen date-time değerini ISO 8601 yazar.
UnixSeconds|Read the Unix clock in seconds.|Unix saatini saniye okur.
UnixMilliseconds|Read the Unix clock in milliseconds.|Unix saatini milisaniye okur.
UnixNanoseconds|Read the Unix clock in nanoseconds.|Unix saatini nanosaniye okur.
MonotonicNanoseconds|Read the elapsed-time monotonic clock in nanoseconds.|Geçen-zaman monoton saatini nanosaniye okur.
SleepMilliseconds|Block the caller for the requested millisecond delay.|Çağıranı istenen milisaniye süresi bekletir.
SleepNanoseconds|Block the caller for the requested nanosecond delay.|Çağıranı istenen nanosaniye süresi bekletir.
IsLeapYear|Test the supported calendar's leap-year rule.|Desteklenen takvimin artık-yıl kuralını denetler.
DaysInMonth|Return the calendar month length for the declared year/month.|Yıl/ay için takvim ay uzunluğunu döndürür.
BreakDown|Convert a Unix instant into calendar fields under the UTC/local policy.|Unix anını UTC/yerel politikayla takvim alanlarına çevirir.
ToUnixMilliseconds|Convert calendar fields to the declared Unix millisecond value.|Takvim alanlarını Unix milisaniyeye çevirir.
LocalUtcOffsetMinutes|Report the local UTC offset in minutes.|Yerel UTC farkını dakika bildirir.
FromUnixMilliseconds|Construct date-time data from a Unix millisecond instant.|Unix milisaniyeden date-time oluşturur.
UtcNow|Construct the current UTC date-time.|Mevcut UTC date-time oluşturur.
LocalNow|Construct the current local date-time.|Mevcut yerel date-time oluşturur.''')

OVERRIDES = {
    ('console', 'Input'): ('Read console input under the declared input/error contract.', 'Girdi/hata sözleşmesiyle konsoldan okur.'),
    ('json', 'Consume'): ('Consume the expected parser token according to the JSON parser state.', 'JSON parser durumuna göre beklenen token\'ı tüketir.'),
    ('strings', 'Erased'): ('Produce a copy with the supplied byte range removed.', 'Verilen byte aralığı kaldırılmış kopya üretir.'),
    ('math', 'Repeat'): ('Wrap a scalar through the declared repetition interval.', 'Skaleri belirtilen tekrar aralığına sarar.'),
    ('vector', 'Reject'): ('Remove the projection onto the supplied direction.', 'Verilen yöndeki izdüşümü çıkarır.'),
    ('async', 'All'): ('Await all supplied tasks and collect their results under the failure/cancellation policy.', 'Hata/iptal politikasıyla tüm task sonuçlarını bekleyip toplar.'),
    ('option', 'Map'): ('Transform only a present Option payload, retaining None otherwise.', 'Yalnızca var Option payload\'ını dönüştürür; diğer durumda None korur.'),
    ('result', 'Map'): ('Transform only the successful Result payload, preserving its error unchanged.', 'Yalnızca başarılı Result payload\'ını dönüştürür; hatayı aynen korur.'),
}

REFLECTION_FIELDS = {
    'TypeName': ('the reflected type name', 'reflected tür adı'),
    'TypeKind': ('the reflected type category', 'reflected tür kategorisi'),
    'TypeSize': ('the target type storage size', 'hedef tür depolama boyutu'),
    'TypeAlignment': ('the target type alignment', 'hedef tür hizalaması'),
    'FieldCount': ('the declared field count', 'bildirilen alan sayısı'),
    'FieldNames': ('field names', 'alan adları'),
    'FieldTypes': ('field type names', 'alan tür adları'),
    'FieldAccess': ('field visibility', 'alan görünürlüğü'),
    'FieldAttributes': ('retained field attributes', 'tutulan alan attribute kayıtları'),
    'FieldAttributeNames': ('flattened field-attribute names', 'düzleştirilmiş alan-attribute adları'),
    'FieldAttributeOffsets': ('field boundaries in flattened attribute data', 'düz attribute verisinde alan sınırları'),
    'MethodCount': ('the declared method count', 'bildirilen metot sayısı'),
    'MethodNames': ('method names', 'metot adları'),
    'MethodSignatures': ('method signatures', 'metot imzaları'),
    'MethodAccess': ('method visibility', 'metot görünürlüğü'),
    'MethodBehavioralPipeline': ('the normalized method behavioral pipeline', 'normalize metot davranış hattı'),
    'MethodBehaviorAttributeNames': ('behavioral attribute names', 'davranışsal attribute adları'),
    'MethodBehaviorProcessorTypes': ('selected behavioral processor type names', 'seçilen davranış işlemcisi tür adları'),
    'MethodBehaviorPhases': ('behavioral processor phases', 'davranış işlemcisi aşamaları'),
    'MethodBehaviorHooks': ('behavioral hook names', 'davranış hook adları'),
    'MethodBehaviorModes': ('behavioral processor modes', 'davranış işlemcisi modları'),
    'MethodBehaviorOffsets': ('method boundaries in flattened pipeline data', 'düz hat verisinde metot sınırları'),
    'TypeAttributes': ('retained type attributes', 'tutulan tür attribute kayıtları'),
    'TypeAttributeInfo': ('structured type-attribute records', 'yapısal tür-attribute kayıtları'),
    'TypeAttributeNames': ('retained attribute names', 'tutulan attribute adları'),
    'TypeAttributeStableIds': ('stable attribute type identities', 'sabit attribute tür kimlikleri'),
    'TypeAttributeRetentions': ('attribute retention categories', 'attribute retention kategorileri'),
    'TypeAttributeOrigins': ('attribute origin/composition metadata', 'attribute köken/birleşim metadata bilgisi'),
    'TypeAttributeArgumentNames': ('flattened attribute argument names', 'düzleştirilmiş attribute argüman adları'),
    'TypeAttributeArgumentTypes': ('flattened attribute argument types', 'düzleştirilmiş attribute argüman türleri'),
    'TypeAttributeArgumentValues': ('serialized attribute argument values', 'serileştirilmiş attribute argüman değerleri'),
    'TypeAttributeArgumentUsedDefaults': ('which attribute arguments used defaults', 'hangi attribute argümanlarının varsayılan kullandığı'),
    'TypeAttributeArgumentOffsets': ('argument boundaries per attribute', 'attribute başına argüman sınırları'),
}


def describe(module, name, signature):
    """Return reviewed prose or None; caller must not silently publish a gap."""
    if (module, name) in OVERRIDES:
        return OVERRIDES[module, name]
    if module == 'meta' and name == 'FirstValue':
        return ('Return the first value in the compile-time-shaped argument pack; that index must exist.',
                'Derleme zamanı şekilli argüman pack\'inin ilk değerini döndürür; bu indeks var olmalıdır.')
    if name in DESCRIPTIONS:
        return DESCRIPTIONS[name]
    if module == 'reflect' and name in REFLECTION_FIELDS:
        english, turkish = REFLECTION_FIELDS[name]
        return (f'Return {english} without granting additional access to stored values.',
                f'Saklı değerlere ek erişim vermeden {turkish} bilgisini döndürür.')
    if name == 'operator':
        return ('Apply the typed operator overload shown in this signature.', 'İmzada gösterilen tür denetimli operatör overload\'ını uygular.')
    if name in {'OnConstruct', 'OnDestruct'}:
        return ('Initialize/release the owning type according to its lifecycle contract.', 'Sahip türü yaşam döngüsü sözleşmesiyle başlatır/bırakır.')
    if module == 'json' and re.fullmatch(r'[IU](8|16|32|64|Size)', name):
        return (f'Convert the JSON number to {name.lower()} with the declared range/type check.',
                f'JSON sayısını aralık/tür denetimiyle {name.lower()} türüne çevirir.')
    numeric = re.fullmatch(r'(?:Try)?(?:Parse|To)(I8|I16|I32|I64|U8|U16|U32|U64|ISize|USize|F32|F64|Bool)(?:Native)?', name)
    if numeric:
        target = numeric[1].lower()
        return (f'Parse/convert the declared input to {target}; preserve the exact direct, status or Result return contract below.',
                f'Girdiyi {target} türüne ayrıştırır/çevirir; aşağıdaki doğrudan, status veya Result sözleşmesini korur.')
    binary = re.fullmatch(r'(Read|Write)U(8|16|32|64)(LE|BE)?', name)
    if binary:
        operation, bits, order = binary.groups()
        endian = {'LE': 'little-endian', 'BE': 'big-endian', None: 'single-byte'}[order]
        return (f'{operation} an unsigned {bits}-bit value using {endian} representation.',
                f'İşaretsiz {bits} bit değeri {endian} gösterimle ' + ('okur.' if operation == 'Read' else 'yazar.'))
    if name.endswith(('Native', 'Raw', 'Result')):
        base = re.sub(r'(Native|Raw|Result)$', '', name)
        value = describe(module, base, signature)
        if value:
            return value
    aliases = {
        'FileErrorName': 'ErrorName', 'ReadErrorName': 'ErrorName', 'WriteErrorName': 'ErrorName',
        'FileErrorCode': 'ErrorCode', 'ReadErrorCode': 'ErrorCode', 'WriteErrorCode': 'ErrorCode',
        'RunCapture': 'Capture', 'FindAllDetailed': 'FindAllMatches', 'DecodeUtf16': 'FromUtf16',
        'OkResultValue': 'Ok', 'ErrResultValue': 'Err', 'FirstValue': 'First',
        'Join3': 'Join', 'Join4': 'Join', 'Join5': 'Join',
    }
    if name in aliases:
        return describe(module, aliases[name], signature)
    if name.startswith('Try'):
        value = describe(module, name[3:], signature)
        if value:
            return ('Attempt the operation: ' + value[0] + ' Inspect status and output parameters.',
                    'İşlemi dener: ' + value[1] + ' Status ve çıktı parametrelerini inceleyin.')
    if name.endswith('Async'):
        value = describe(module, name[:-5], signature)
        if value:
            return ('Asynchronous form: ' + value[0], 'Asenkron biçim: ' + value[1])
    for suffix in ('Ensured', 'Trimmed', 'OrEmpty', 'Or', 'Option'):
        if name.endswith(suffix):
            value = describe(module, name[:-len(suffix)], signature)
            if value:
                extra = {
                    'Ensured': (' Ensure the required destination directories.', ' Gerekli hedef dizinlerini sağlar.'),
                    'Trimmed': (' Trim the resulting text.', ' Sonuç metnini kırpar.'),
                    'OrEmpty': (' Use the helper\'s empty fallback on its declared failure path.', ' Hata yolunda boş yedeği kullanır.'),
                    'Or': (' Use the supplied fallback under the declared failure/absence policy.', ' Hata/yokluk politikasında verilen yedeği kullanır.'),
                    'Option': (' Preserve the explicit optional outcome.', ' Açık isteğe bağlı sonucu korur.'),
                }[suffix]
                return (value[0] + extra[0], value[1] + extra[1])
    native_prefix = re.fullmatch(r'(Mutex|Condition|Atomic|Thread|Process|Udp|Scope)(.+)', name)
    if native_prefix:
        base = native_prefix[2]
        base = {'Bind': 'BindUdp', 'Deadline': 'SetDeadline', 'Closed': 'IsClosed'}.get(base, base)
        value = describe(module, base, signature)
        if value:
            return (f'{native_prefix[1]} operation. ' + value[0], f'{native_prefix[1]} işlemi. ' + value[1])
    if re.fullmatch(r'(AwaitCancellable|DecodeAsync|FinishAsync|DecodeStreamAsync|DecodeWriteAsync).+', name):
        return ('Adapt the declared async/native payload while preserving completion, cancellation and ownership.',
                'Tamamlanma, iptal ve sahipliği koruyarak bildirilen async/native payload\'ı uyarlar.')
    if name.startswith('Decode') and name.endswith('Async'):
        return ('Decode the native asynchronous completion into its declared outcome.', 'Native asenkron tamamlanmayı bildirilen sonuca çözer.')
    if module == 'traits' and name.startswith('Is'):
        label = re.sub(r'Type$', '', name[2:])
        return (f'Query the compiler-supported {label} type fact for the generic argument.',
                f'Generic argüman için derleyicinin desteklediği {label} tür bilgisini sorgular.')
    if module == 'console':
        property_match = re.fullmatch(r'(?:Try)?(Get|Set)(.+?)(?:Info)?', name)
        if property_match:
            operation, property_name = property_match.groups()
            return (f'{"Query" if operation == "Get" else "Set"} console {property_name}; preserve this overload\'s capability/status/Result contract.',
                    f'Konsol {property_name} özelliğini ' + ('sorgular' if operation == 'Get' else 'ayarlar') + '; capability/status/Result sözleşmesini korur.')
    rng = re.fullmatch(r'(Mt|Xoroshiro|Lxm|WichmannHill)(Seed|Next|NextF64|NextI32|NextBounded)', name)
    if rng:
        action = 'Seed' if rng[2] == 'Seed' else 'Next'
        value = DESCRIPTIONS[action]
        return (rng[1] + ': ' + value[0], rng[1] + ': ' + value[1])
    if name.endswith('Json') and name[:-4] in {'Summary', 'Report', 'Memory', 'Allocation'}:
        return ('Serialize the declared benchmark observation/report as JSON.', 'Benchmark gözlem/raporunu JSON olarak yazar.')
    if name.startswith('Expect'):
        condition = name[len('Expect'):]
        return (f'Assert the declared {condition} condition and report the supplied diagnostic on failure.',
                f'Bildirilen {condition} koşulunu assertion ile denetler; hatada verilen tanıyı bildirir.')
    if name.endswith('Cancellable'):
        value = describe(module, name[:-11], signature)
        if value:
            return (value[0] + ' Observe the cancellation token.', value[1] + ' İptal token\'ını izler.')
    if name in {'Cleared', 'Extended', 'Filled', 'Inserted', 'Pushed', 'PushedFront', 'Removed', 'RemovedAt', 'Erased'}:
        base = {'Cleared': 'Clear', 'Extended': 'Extend', 'Filled': 'Fill', 'Inserted': 'Insert',
                'Pushed': 'Push', 'PushedFront': 'PushFront', 'Removed': 'Remove',
                'RemovedAt': 'RemoveAt', 'Erased': 'RemoveAt'}[name]
        value = DESCRIPTIONS[base]
        return ('Copy-producing operation. ' + value[0], 'Kopya üreten işlem. ' + value[1])
    if name in {'SumI64', 'SumU64', 'SumF32', 'SumF64'}:
        return DESCRIPTIONS['Sum']
    if name in {'AnyBy', 'AllBy', 'NoneBy', 'FindIndexBy'}:
        return DESCRIPTIONS[name[:-2]]
    return None
