#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace wio::runtime::std_hash::detail
{
    // Internal streaming state shared by one-shot std hashing and compiler
    // file observations. No input-sized storage and no new Wio-facing API.
    class Sha256State final
    {
    public:
        void update(std::string_view value) noexcept;
        [[nodiscard]] std::array<std::uint8_t, 32> finish() const noexcept;
        [[nodiscard]] std::string hexDigest() const;

    private:
        std::array<std::uint32_t, 8> state_{0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                                            0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
        std::array<std::uint8_t, 64> pending_{};
        std::uint64_t bytes_ = 0;
        std::size_t pendingBytes_ = 0;
    };
} // namespace wio::runtime::std_hash::detail
