#include "std_hash.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string_view>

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

int main(int argc, char** argv)
{
    try
    {
        using namespace wio::runtime::std_hash;
        const std::pair<std::size_t, std::string_view> vectors[] = {
            {0, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
            {1, "e7cf46a078fed4fafd0b5e3aff144802b853f8ae459a4f0c14add3314b7cc3a6"},
            {55, "2900465fcb533e05a158fd2b3be0e5e3b03740d83060aa3580e0d98a96bf2384"},
            {56, "31454ff48ef36af2f08fd511bdc37d9d5855ac23e992e5ff5445cb6b7674a674"},
            {63, "5f6401b96532c36de4e65beec0409b69b1d181864c8009b7a04f43e5d56350d1"},
            {64, "94eb5de4943613fd048dc93393ab06877405faa39c11f53e9386083339833e7e"},
            {65, "fc518669b6eb4b4dd91827ecacef86689c725bd5bab888fd3b26dbb196eec954"},
            {119, "b0dc41b1a384e2f1203f0351b38fbeaafceef577ce1191d5bfc25da39f721eae"},
            {120, "5df24dd802ac26132ce608dcb5f09841eef039ee0f152acf98d26d17fe4e88e6"},
            {127, "0fe729ff19257bd6fec853acc2ea355f6b34b58e6c0f684c3e188fcdfcd9baae"},
            {128, "0aedd4856f8eba0963627336ad5144a9a7dbe12498e6066f0165fc97d8ddee4c"},
            {129, "4f1757ae4bffbae86d775b831765b75af154d52f7deaa46dd378051a2d3ad57f"},
            {1024, "ffbad8f947474cfdd5b2bb22d7e0bf5ee8ba2b7af859d0c2bb28622db6a4be47"},
            {1048576, "3a814d27145f9540c495715da2f85208f3805c323d7da3e9867df2992be4432d"},
            {8388608, "f28704964dadd8720c3d10f1daa5c242bdddf4b257baa08d100ddcee9c726aac"},
        };
        std::vector<std::uint8_t> input(8388608);
        for (std::size_t i = 0; i < input.size(); ++i)
            input[i] = static_cast<std::uint8_t>(i * 37 + 11);
        for (const auto& [size, expected] : vectors)
            if (Sha256(std::string_view(reinterpret_cast<const char*>(input.data()), size)) != expected)
                throw std::runtime_error("SHA-256 boundary/binary vector mismatch");
        if (Sha256("abc") != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
            throw std::runtime_error("SHA-256 abc mismatch");
        if (Sha256(std::string_view{}) != vectors[0].second || Sha256Bytes({}) != vectors[0].second)
            throw std::runtime_error("SHA-256 empty/null view mismatch");
        std::vector<double> timings;
        std::size_t workspace = 0;
        for (int sample = 0; sample < 7; ++sample)
        {
            largestAllocation = 0;
            const auto start = std::chrono::steady_clock::now();
            const auto digest = Sha256DigestBytes(input);
            const auto stop = std::chrono::steady_clock::now();
            workspace = std::max(workspace, largestAllocation);
            if (digest.size() != 32)
                throw std::runtime_error("SHA-256 digest size mismatch");
            timings.push_back(std::chrono::duration<double, std::milli>(stop - start).count());
        }
        std::ranges::sort(timings);
        std::cout << "8 MiB SHA-256 median_ms=" << timings[timings.size() / 2]
                  << " largest_allocation_bytes=" << workspace << '\n';
        if (!(argc == 2 && std::string_view(argv[1]) == "--benchmark") && workspace > 4096)
            throw std::runtime_error("SHA-256 allocates an input-sized temporary buffer");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
