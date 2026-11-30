#include "detail/sha256_state.h"
#include "std_hash.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string>

namespace
{
    thread_local std::size_t largestAllocation = 0;
}

void* operator new(std::size_t size)
{
    largestAllocation = std::max(largestAllocation, size);
    if (auto* value = std::malloc(size ? size : 1))
        return value;
    throw std::bad_alloc();
}

void operator delete(void* value) noexcept
{
    std::free(value);
}

void operator delete(void* value, std::size_t) noexcept
{
    std::free(value);
}

int main()
{
    try
    {
        using wio::runtime::std_hash::detail::Sha256State;
        const std::string input = []
        {
            std::string bytes(1024 * 1024, '\0');
            for (std::size_t i = 0; i < bytes.size(); ++i)
                bytes[i] = static_cast<char>(i * 37u + 11u);
            return bytes;
        }();
        for (const std::size_t size : {0u, 1u, 55u, 56u, 63u, 64u, 65u, 119u, 120u, 127u, 128u, 129u, 1048576u})
        {
            const std::string_view value(input.data(), size);
            const auto expected = wio::runtime::std_hash::Sha256(value);
            for (const std::size_t chunk : {1u, 7u, 31u, 55u, 56u, 63u, 64u, 65u, 4093u, 65536u})
            {
                Sha256State state;
                largestAllocation = 0;
                for (std::size_t offset = 0; offset < size; offset += std::min(chunk, size - offset))
                {
                    state.update({});
                    state.update(value.substr(offset, std::min(chunk, size - offset)));
                }
                const auto raw = state.finish();
                if (largestAllocation != 0 || raw.size() != 32)
                    throw std::runtime_error("stream update/finalization allocated storage");
                if (state.hexDigest() != expected || state.hexDigest() != expected)
                    throw std::runtime_error("partitioned digest or repeated finalization mismatch");
            }
        }
        Sha256State continuation;
        continuation.update("a");
        if (continuation.hexDigest() != wio::runtime::std_hash::Sha256("a"))
            throw std::runtime_error("prefix digest mismatch");
        continuation.update("bc");
        if (continuation.hexDigest() != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
            throw std::runtime_error("finalization mutated the reusable state");
        Sha256State million;
        const std::string block(1000, 'a');
        for (std::size_t i = 0; i < 1000; ++i)
            million.update(block);
        if (million.hexDigest() != "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0")
            throw std::runtime_error("million-a known vector mismatch");
        std::cout << "Streaming SHA-256 boundaries, binary partitions and zero-allocation updates passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
