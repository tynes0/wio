#include <wio_native_sdk.h>
#include <wio_sdk.h>
#include <wio_module_globals.h>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace
{
    void require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    class RawModule
    {
    public:
        explicit RawModule(const std::filesystem::path& path)
        {
#if defined(_WIN32)
            handle_ = LoadLibraryW(path.c_str());
#else
            handle_ = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
            require(handle_ != nullptr, "raw OS module load failed");
        }

        ~RawModule()
        {
#if defined(_WIN32)
            FreeLibrary(handle_);
#else
            dlclose(handle_);
#endif
        }

        template <class T> T symbol(const char* name)
        {
#if defined(_WIN32)
            auto result = reinterpret_cast<T>(GetProcAddress(handle_, name));
#else
            auto result = reinterpret_cast<T>(dlsym(handle_, name));
#endif
            require(result != nullptr, name);
            return result;
        }

    private:
#if defined(_WIN32)
        HMODULE handle_ = nullptr;
#else
        void* handle_ = nullptr;
#endif
    };
} // namespace

int main(int argc, char** argv)
{
    if (argc != 3)
        return 2;
    try
    {
        const auto path = std::filesystem::absolute(std::filesystem::u8path(argv[1]));
        const std::string mode = argv[2];
        RawModule raw{path};
        auto count = raw.symbol<std::int32_t (*)()>("WioGlobalProbeCount");
        auto event = raw.symbol<std::int32_t (*)(std::int32_t)>("WioGlobalProbeEvent");
        auto get = raw.symbol<WioGetModuleGlobalsApiFn>("WioGetModuleGlobalsApi");
        require(count() == 0, "OS loading executed Wio global initializers");
        auto* api = get();
        require(api && api->version == WIO_MODULE_GLOBALS_API_VERSION && count() == 0,
                "metadata lookup executed Wio global initializers");
        if (mode == "failure")
        {
            bool rejected = false;
            try
            {
                auto module = wio::sdk::NativeModule::open(path);
            }
            catch (const std::exception& error)
            {
                rejected = std::string{error.what()}.find("probe initializer failure") != std::string::npos;
            }
            require(rejected, "initializer failure did not cross the host boundary safely");
            require(count() == 3 && event(0) == 1 && event(1) == 2 && event(2) == 3,
                    "failed initialization did not roll back completed global resources");
        }
        else
        {
            auto classic = wio::sdk::Module::open(path);
            require(count() == 2, "classic SDK did not initialize exactly once");
            auto canonical = wio::sdk::NativeModule::open(path);
            require(count() == 2, "canonical SDK initialized globals twice");
            require(classic.load_function<std::int32_t()>("Read")() == 30, "classic SDK global read failed");
            require(canonical.invoke("Read").asInteger() == 30, "canonical SDK global read failed");
            classic.close();
            require(count() == 2, "one host closed another host's globals");
            require(canonical.invoke("Read").asInteger() == 30, "remaining host lost its global lease");
            canonical.close();
            require(count() == 3 && event(0) == 1 && event(1) == 2 && event(2) == 3,
                    "last host did not destroy globals exactly once outside loader lock");
            require(api->release(nullptr) == WIO_NATIVE_ABI_OK && count() == 3,
                    "duplicate close repeated resource teardown");
            bool rejected = false;
            try
            {
                auto finalized = wio::sdk::Module::open(path);
            }
            catch (const std::exception& error)
            {
                rejected = std::string{error.what()}.find("finalized") != std::string::npos;
            }
            require(rejected && count() == 3, "finalized pinned image was silently reinitialized");
        }
        std::cout << "module globals " << mode << " passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
