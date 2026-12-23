#pragma once

#if _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#if _WIN32
using Handle = HMODULE;
#else
using Handle = void*;
#endif

namespace DisasterServer
{
    class DynamicLibLoader {
        Handle handle = nullptr;
    public:
        DynamicLibLoader(const std::string &name);
        ~DynamicLibLoader();

        static std::string getError();

        template<typename T>
        T getSymbol(std::string symbol) {
            return reinterpret_cast<T>(getSymbol(std::move(symbol)));
        }

        bool isValid() const {
            return handle != nullptr;
        }
    private:
        void *getSymbol(const std::string &symbol);
#if _WIN32
        static std::string getLastErrorAsString();
#endif
    };
}
