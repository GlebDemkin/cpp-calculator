#include "calculator/SharedLibrary.hpp"

#include <stdexcept>
#include <string>

namespace calculator
{

/*
LoadLibraryW() просит Windows загрузить DLL в процесс
Буква W обозначает вариант, работающий с широкими строками Unicode
Это позволяет использовать пути с кириллицей
*/

SharedLibrary::SharedLibrary(std::filesystem::path const& path) : _module(LoadLibraryW(path.c_str()))
{
    if (_module == nullptr)
    {
        throw std::runtime_error("Не удалось загрузить DLL");
    }
}

SharedLibrary::~SharedLibrary()
{
    if (_module != nullptr)
    {
        FreeLibrary(_module);
    }
}

// После передачи владения старый объект не должен освобождать DLL
SharedLibrary::SharedLibrary(SharedLibrary&& other) noexcept : _module(other._module)
{
    other._module = nullptr;
}

FARPROC SharedLibrary::symbol(char const* name) const
{
    auto address = GetProcAddress(_module, name);
    if (address == nullptr)
    {
        throw std::runtime_error(std::string("В DLL нет функции: ") + name);
    }
    return address;
}

}
