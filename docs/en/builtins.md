# Built-in members

These are current compiler-provided members; their method bodies need not appear in std source. Parameter names in a signature are descriptive labels, not a claim of named-argument support. T/K/V are element/key/value; A/D are exact receiver types; E/F are concrete enum/flagset; U is the underlying integer type. Void means no payload return. Ref/view does not create another member set; narrow nullable receivers first.

Result-first standard retrieval migration is `*`. Do not replace these real Option/direct returns with fictional Result signatures. Get/At/GetOr have different missing-value behavior. Load the corresponding std modules where Option/async declarations are required.

## Byte strings

Count and indices are bytes. Slice uses start/count, not start/end, and clamps to available contents. Reversing/splitting bytes can break UTF-8. Get returns the current Option contract; At/First/Last require a value. Integer parsing defaults to base 10 and returns a direct value; invalid input/range is a runtime failure, not Result. String has no built-in Reserve/Capacity.

### Reading and searching — no mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Count() -> usize` | Number of bytes.  |
| `Empty() -> bool` | Whether the string is empty.  |
| `Contains(value: string) -> bool` | Whether a substring exists.  |
| `Contains(value: char) -> bool` | Whether a byte/char exists.  |
| `ContainsChar(value: char) -> bool` | Explicitly named char search.  |
| `StartsWith(prefix: string) -> bool` | Prefix check.  |
| `EndsWith(suffix: string) -> bool` | Suffix check.  |
| `IndexOf(value: string) -> isize` | Byte index of the first match, or `-1`.  |
| `IndexOf(value: char) -> isize` | Index of the first char match, or `-1`.  |
| `LastIndexOf(value: string) -> isize` | Byte index of the last match, or `-1`.  |
| `LastIndexOf(value: char) -> isize` | Index of the last char match, or `-1`.  |
| `IndexOfChar(value: char) -> isize` | First char index, or `-1`.  |
| `LastIndexOfChar(value: char) -> isize` | Last char index, or `-1`.  |
| `First() -> char` | First byte; an empty string is an error.  |
| `Last() -> char` | Last byte; an empty string is an error.  |
| `Get(index: usize) -> std::Option<char>` | `Some` for a valid index, otherwise `None`.  |
| `At(index: usize) -> char` | Direct byte access; an invalid index is an error.  |
| `GetOr(index: usize, fallback: char) -> char` | Fallback char for an invalid index.  |
### Operations producing new values — no mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Slice(start: usize) -> string` | From the starting index to the end.  |
| `Slice(start: usize, count: usize) -> string` | At most `count` bytes; the second argument is not an end index.  |
| `SliceFrom(start: usize) -> string` | From the starting index to the end.  |
| `Take(count: usize) -> string` | At most `count` bytes from the beginning.  |
| `Skip(count: usize) -> string` | Skips bytes at the beginning.  |
| `Left(count: usize) -> string` | At most `count` bytes from the left.  |
| `Right(count: usize) -> string` | At most `count` bytes from the right.  |
| `Trim() -> string` | Removes whitespace at both ends.  |
| `TrimStart() -> string` | Removes leading whitespace.  |
| `TrimEnd() -> string` | Removes trailing whitespace.  |
| `ToLower() -> string` | Byte-based lowercase conversion, not full Unicode case folding.  |
| `ToUpper() -> string` | Byte-based uppercase conversion.  |
| `Replace(oldValue: string, newValue: string) -> string` | Replaces matching substrings.  |
| `ReplaceFirst(oldValue: string, newValue: string) -> string` | Replaces the first match.  |
| `Repeat(count: usize) -> string` | Repeated string.  |
| `Split(separator: string) -> string[]` | Splits on the separator.  |
| `Lines() -> string[]` | Splits into lines.  |
| `PadLeft(width: usize) -> string` | Pads with spaces on the left to at least the requested byte width.  |
| `PadLeft(width: usize, fill: char) -> string` | Pads on the left with the supplied char.  |
| `PadRight(width: usize) -> string` | Pads with spaces on the right.  |
| `PadRight(width: usize, fill: char) -> string` | Pads on the right with the supplied char.  |
| `Reversed() -> string` | New string with its byte order reversed.  |
### Type conversions — no mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `ToI8() -> i8` | `ToI8(base: i32) -> i8`  |
| `ToI16() -> i16` | `ToI16(base: i32) -> i16`  |
| `ToI32() -> i32` | `ToI32(base: i32) -> i32`  |
| `ToI64() -> i64` | `ToI64(base: i32) -> i64`  |
| `ToU8() -> u8` | `ToU8(base: i32) -> u8`  |
| `ToU16() -> u16` | `ToU16(base: i32) -> u16`  |
| `ToU32() -> u32` | `ToU32(base: i32) -> u32`  |
| `ToU64() -> u64` | `ToU64(base: i32) -> u64`  |
| `ToISize() -> isize` | `ToISize(base: i32) -> isize`  |
| `ToUSize() -> usize` | `ToUSize(base: i32) -> usize`  |
| `ToF32() -> f32` | Floating-point parsing.  |
| `ToF64() -> f64` | Floating-point parsing.  |
| `ToBool() -> bool` | Boolean parsing.  |
### In-place mutation — mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Append(value: string) -> void` | Appends a string.  |
| `Push(value: char) -> void` | Appends one byte.  |
| `Insert(index: usize, value: string) -> void` | Inserts at the supplied position.  |
| `Erase(start: usize, count: usize) -> void` | Removes the supplied range.  |
| `Clear() -> void` | Empties the string.  |
| `Reverse() -> void` | Reverses byte order in place.  |
| `ReplaceInPlace(oldValue: string, newValue: string) -> void` | Replaces matches in place.  |
| `TrimInPlace() -> void` | Removes whitespace at both ends in place.  |
| `ToLowerInPlace() -> void` | Lowercase conversion in place.  |
| `ToUpperInPlace() -> void` | Uppercase conversion in place.  |

## Unicode text

Count/Slice use Unicode code points. ByteCount explicitly reports UTF-8 size. Indexing returns a read-only one-code-point text, not char/u32. Use CodePoints for numeric scalars; grapheme clusters and display columns are different units. No listed operation requires a mutable receiver. Text does not inherit string Get/At/Append/Trim/ToLower automatically.

| Signature | Behavior and return |
| --- | --- |
| `Count() -> usize` | Number of Unicode code points.  |
| `ByteCount() -> usize` | UTF-8 storage size.  |
| `Empty() -> bool` | Whether the text is empty.  |
| `Slice(start: usize) -> text` | From the code-point index to the end.  |
| `Slice(start: usize, count: usize) -> text` | Slice by code-point index and count.  |
| `ToString() -> string` | Produces a UTF-8 byte string.  |
| `Utf8() -> string` | Same built-in conversion as `ToString`.  |
| `Contains(value: text) -> bool` | Subtext search.  |
| `StartsWith(prefix: text) -> bool` | Prefix check.  |
| `EndsWith(suffix: text) -> bool` | Suffix check.  |
| `GraphemeCount() -> usize` | Number of grapheme clusters.  |
| `SliceGraphemes(start: usize, count: usize) -> text` | Slice by grapheme index and count.  |
| `DisplayWidth() -> usize` | Display-column calculation using Unicode width rules, not font pixel width.  |
| `CaseFold() -> text` | Unicode case folding.  |
| `CodePoints() -> u32[]` | Numeric code-point values.  |
| `Graphemes() -> text[]` | Grapheme fragments.  |

## Arrays

A is the exact receiver type: Clone/Sorted/Reversed preserve a fixed extent; Slice/Take/Skip return dynamic arrays, not borrowed spans. Concat requires the other exact array type. Only dynamic arrays resize. Equality/ordering intrinsics have their own supported-type restrictions; a user comparison overload does not automatically admit every component/object. Sort has no built-in comparator overload.

### Shared by both array types — no mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Count() -> usize` | Number of elements.  |
| `Empty() -> bool` | Whether the array is empty.  |
| `Capacity() -> usize` | Dynamic capacity; `N` for a fixed-size array.  |
| `Contains(value: T) -> bool` | Requires intrinsic equality support for `T`.  |
| `IndexOf(value: T) -> isize` | Requires equality support; first index, or `-1`.  |
| `LastIndexOf(value: T) -> isize` | Requires equality support; last index, or `-1`.  |
| `First() -> T` | First element; an empty array is an error.  |
| `Last() -> T` | Last element; an empty array is an error.  |
| `Get(index: usize) -> std::Option<T>` | `Some` for a valid index, otherwise `None`, including an empty array. Returned components/arrays are value snapshots; object payloads retain their identity. `At` remains strict and is not the same absence contract. * Chained object-return member access still has the separate VM cleanup gap KI-031; bind the payload to a variable first.  |
| `At(index: usize) -> T` | An invalid index is an error.  |
| `GetOr(index: usize, fallback: T) -> T` | Fallback value for an invalid index.  |
| `Clone() -> A` | Copies the array value; does not automatically deep-clone elements.  |
| `Slice(start: usize) -> T[]` | Dynamic array from the starting index to the end.  |
| `Slice(start: usize, count: usize) -> T[]` | At most `count` elements.  |
| `Take(count: usize) -> T[]` | Elements from the beginning.  |
| `Skip(count: usize) -> T[]` | Skips elements at the beginning.  |
| `Concat(other: A) -> T[]` | Concatenated dynamic array.  |
| `Reversed() -> A` | New array with reversed order.  |
| `Join(separator: string) -> string` | Only for `T = string`.  |
| `Sorted() -> A` | Requires intrinsic ordering support; sorted copy.  |
### Shared by both array types — mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Fill(value: T) -> void` | Changes the values of existing elements.  |
| `Reverse() -> void` | Reverses in place.  |
| `Sort() -> void` | Requires intrinsic ordering support; sorts in place.  |
### Dynamic T[] only — mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Push(value: T) -> void` | Appends an element.  |
| `PushFront(value: T) -> void` | Prepends an element.  |
| `Pop() -> T` | Removes and returns the last element; an empty array is an error.  |
| `PopFront() -> T` | Removes and returns the first element; an empty array is an error.  |
| `Insert(index: usize, value: T) -> void` | Inserts an element at a position.  |
| `RemoveAt(index: usize) -> void` | Removes the element at a position.  |
| `Remove(value: T) -> bool` | Requires equality support; removes the first match and reports whether removal occurred.  |
| `Clear() -> void` | Empties the array.  |
| `Extend(other: T[]) -> void` | Appends the other array's elements.  |
| `Reserve(capacity: usize) -> void` | Reserves capacity without changing the element count.  |
| `ShrinkToFit() -> void` | Requests a reduction of excess capacity.  |

## Dictionaries

Dict traversal is unordered; Tree traversal follows key order. D is the exact receiver dictionary type. TryGet does not mutate the dictionary, but writes its ref output only when found. Merge/Extend take the same dictionary type and the other value wins duplicate keys. Object handles stored as values keep shared identity when a dictionary is copied.

### Shared — no mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Count() -> usize` | Number of entries.  |
| `Empty() -> bool` | Whether the dictionary is empty.  |
| `ContainsKey(key: K) -> bool` | Whether the key exists.  |
| `ContainsValue(value: V) -> bool` | Requires intrinsic equality support for `V`.  |
| `Get(key: K) -> std::Option<V>` | `Some` if the key exists, otherwise `None`.  |
| `At(key: K) -> V` | A missing key is an error.  |
| `GetOr(key: K, fallback: V) -> V` | Fallback value for a missing key.  |
| `TryGet(key: K, outValue: ref V) -> bool` | Writes to the output and returns `true` if found; otherwise leaves the output unchanged.  |
| `Keys() -> K[]` | Dynamic array of keys.  |
| `Values() -> V[]` | Dynamic array of values.  |
| `Clone() -> D` | Dictionary copy; does not deep-clone object handles stored as values.  |
| `Merge(other: D) -> D` | Merged copy; `other` wins on duplicate keys.  |
### Shared — mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `Set(key: K, value: V) -> void` | Inserts or replaces a value.  |
| `GetOrAdd(key: K, fallback: V) -> V` | Returns an existing value, or inserts and returns the fallback.  |
| `Extend(other: D) -> void` | Merges in place; the other value wins on duplicate keys.  |
| `Clear() -> void` | Removes all entries.  |
| `Remove(key: K) -> bool` | Removes the key and reports whether removal occurred.  |
### Tree<K, V> only — no mutable receiver required

| Signature | Behavior and return |
| --- | --- |
| `FirstKey() -> K` | Smallest key; an empty Tree is an error.  |
| `FirstValue() -> V` | Value of the smallest key; an empty Tree is an error.  |
| `LastKey() -> K` | Largest key; an empty Tree is an error.  |
| `LastValue() -> V` | Value of the largest key; an empty Tree is an error.  |
| `FloorKeyOr(key: K, fallback: K) -> K` | Largest key less than or equal to the supplied key, or the fallback.  |
| `CeilKeyOr(key: K, fallback: K) -> K` | Smallest key greater than or equal to the supplied key, or the fallback.  |

## Enum values

U is the declared underlying integer type, not always i32. These are instance methods. Type-level enum reflection is a separate std API.

| Signature | Behavior and return |
| --- | --- |
| `Name() -> string` | Name of the enum value.  |
| `Value() -> U` | Value in the enum's underlying integer type.  |
| `IsValid() -> bool` | Whether this is one of the declared enum values.  |

## Flagset values

F is the concrete flagset type. All listed operations return a value or observation without requiring mut. Clear does not mutate: assign its returned F back to change a variable. Enum Value/IsValid are not automatically flagset members.

| Signature | Behavior and return |
| --- | --- |
| `Name() -> string` | Name representation of the flagset.  |
| `Has(flags: F) -> bool` | Whether all supplied bits are present.  |
| `HasAny(flags: F) -> bool` | Whether at least one supplied bit is present.  |
| `With(flags: F) -> F` | New value with the bits added.  |
| `Without(flags: F) -> F` | New value with the bits removed.  |
| `Toggle(flags: F) -> F` | New value with the supplied bits toggled.  |
| `Clear() -> F` | New value with all bits cleared.  |

## Coroutine members

Timeout arguments are milliseconds. No mut requirement does not mean purity: handles share task state. WaitFor/Block synchronously wait on the calling thread; Poll does not. Within returns a task, uses Option for a value result, and requests source cancellation on timeout. Failure/cancellation is not successful None. Poll/Within require their std::async declarations, and value Within also requires Option. Coroutine<void> overrides the listed result signatures; other members match the value task.

| Signature | Behavior and return |
| --- | --- |
| `Start() -> coroutine<T>` | Starts the task and returns the task handle.  |
| `Cancel() -> void` | Requests cancellation; does not forcibly terminate a thread.  |
| `IsReady() -> bool` | Whether the task has completed.  |
| `IsCancelled() -> bool` | Cancellation state.  |
| `IsFaulted() -> bool` | Whether the task completed with a failure.  |
| `WaitFor(milliseconds: u64) -> bool` | Timed wait on the calling thread; `true` if ready.  |
| `Block() -> T` | Blocks the calling thread until the result is available.  |
| `Poll() -> std::async::TaskPoll<T>` | Retrieves status, optional result and failure information without waiting.  |
| `Within(milliseconds: u64) -> coroutine<std::Option<T>>` | Async operation producing `Some` on success or `None` on timeout.  |
| `CancelAfter(milliseconds: u64) -> coroutine<void>` | Async operation requesting cancellation after the delay if the task is still incomplete.  |
| `Detach() -> void` | Leaves the task running detached.  |
| `Start() -> coroutine<void>` | Starts the void task.  |
| `Block() -> void` | Blocks until completion without producing a value.  |
| `Poll() -> std::async::VoidTaskPoll` | Status and failure information without a result value.  |
| `Within(milliseconds: u64) -> coroutine<bool>` | `true` if completed within the timeout, otherwise `false`.  |

## Pack members

Use args.size and args.array as properties, not calls. A heterogeneous pack view is not automatically T[]. ToStaticArray<T> takes exactly one generic type argument and no runtime arguments; N is the pack count. Type-pack to runtime-array conversion is unsupported; values must match the chosen element type.

| Signature | Behavior and return |
| --- | --- |
| `size` | No arguments; `usize`. Generic/value/type packs and pack storage. |
| `array` | No arguments; a value-pack view or type-pack view. Value view for value packs, type view for type packs. |
| `ToStaticArray<T>() -> [T; N]` | One explicit generic element type; no runtime arguments. Value packs/views/storage; `N` is the pack element count. |

## Example

```wio
fn Entry() -> i32 {
    mut values: i32[] = [3, 1, 2];
    values.Sort();
    let first = values.At(0usize);
    mut title = "  Wio  ";
    title.TrimInPlace();
    let unicode: text = u"Merhaba 🌍";
    return first == 1 and title == "Wio" and unicode.Count() == 9usize ? 0 : 1;
}
```

[Text guide](text.md) · [Containers](containers.md) · [Async](async.md)
