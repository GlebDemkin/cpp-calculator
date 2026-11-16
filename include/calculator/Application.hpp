#pragma once

#include "calculator/PluginManager.hpp"

namespace calculator
{

class Application
{
public:
    int run();

private:
    PluginManager _plugins; // Отвечает за загрузку библиотек и поиск функций по имени
};

}
