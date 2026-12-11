#include "wir_abi.h"

#include <iostream>

int main()
{
    using namespace wio::wir_backend::abi;
    constexpr std::uint64_t placeId = 17;
    constexpr std::uint64_t payloadId = 23;
    int seed = 0;
    for (bool present : {false, true})
    {
        auto payload = Codec<void*, payloadId>::write(present ? &seed : nullptr);
        if (!present)
        {
            payload = {};
            payload.kind = WIO_NATIVE_ABI_VOID;
            payload.flags = WIO_NATIVE_ABI_VALUE_NULLABLE;
        }
        WioNativeAbiValue wire;
        wire.kind = WIO_NATIVE_ABI_REFERENCE;
        wire.typeId = placeId;
        wire.flags = WIO_NATIVE_ABI_VALUE_BORROWED | WIO_NATIVE_ABI_VALUE_MUTABLE;
        wire.payload.mutableSlice = {&payload, sizeof(payload)};
        Frame frame;
        auto& value = frame.borrow<void*, placeId, payloadId>(wire, true);
        if (!frame.aliasesLiveBorrow<void*, placeId, payloadId>(wire, &value))
            return 1;
        bool rejected = false;
        try
        {
            (void)frame.aliasesLiveBorrow<void*, placeId>(wire, &value);
        }
        catch (const Error&)
        {
            rejected = true;
        }
        if (!rejected)
            return 2;
        value = present ? nullptr : &seed;
        frame.commit();
        if (payload.typeId != payloadId || payload.payload.opaque != value)
            return 3;
    }
    return 0;
}
