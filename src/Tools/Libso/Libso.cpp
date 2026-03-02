// src/Tools/Libso/Libso.cpp

#include "Libso.hpp"

#ifdef _WIN32
    #include <windows.h>
#else
    #include <dlfcn.h>
#endif

using namespace Utils;

Libso::LibsoError::LibsoError(std::string message)
    : _message(std::move(message)) {}

const char *Libso::LibsoError::what() const noexcept {
    return _message.c_str();
}

Libso::~Libso()
{
    while (!_handlers.empty()) {

#ifdef _WIN32
        if (_handlers.back())
            FreeLibrary(_handlers.back());
#else
        if (_handlers.back())
            dlclose(_handlers.back());
#endif

        _handlers.pop_back();
    }
}

int Libso::openLibso(const std::string &libso)
{
#ifdef _WIN32
    HMODULE handle = LoadLibraryA(libso.c_str());
    _handlers.push_back(handle);

    if (!handle) {
        DWORD err = GetLastError();
        throw LibsoError("Failed to load DLL: error code " + std::to_string(err));
    }

#else
    void *handle = dlopen(libso.c_str(), RTLD_LAZY);
    _handlers.push_back(handle);

    if (!handle) {
        const char *err = dlerror();
        throw LibsoError(err ? err : "Unknown dlopen error");
    }
#endif

    return 0;
}
