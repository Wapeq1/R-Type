// src/Tools/Libso/Libso.hpp

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <exception>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <dlfcn.h>
#endif

namespace Utils {

    class Libso
    {
    private:
#ifdef _WIN32
        std::vector<HMODULE> _handlers;
#else
        std::vector<void*> _handlers;
#endif

    public:
        Libso() = default;
        ~Libso();

        int openLibso(const std::string &libso);

        template <typename Type>
        Type getFuncFromLibso(const std::string &func) {

#ifdef _WIN32
            FARPROC symbol = GetProcAddress(_handlers.back(), func.c_str());
            if (!symbol)
                throw LibsoError("Function " + func + " not found in DLL");
            return reinterpret_cast<Type>(symbol);
#else
            void *symbol = dlsym(_handlers.back(), func.c_str());
            if (!symbol)
                throw LibsoError("Function " + func + " not found in shared library");
            return reinterpret_cast<Type>(symbol);
#endif
        }

        template <typename Type>
        Type getClass(const std::string &libso) {
            openLibso(libso);
            std::string funcName = "create_" + libso;

            using func_t = std::unique_ptr<Type>(*)();
            func_t creator = getFuncFromLibso<func_t>(funcName);

            return creator();
        }

        class LibsoError : public std::exception
        {
        private:
            std::string _message;

        public:
            explicit LibsoError(std::string message);
            const char *what() const noexcept override;
        };
    };

}
