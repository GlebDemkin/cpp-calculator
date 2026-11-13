#include "calculator/plugin_api.hpp"

#include <cmath>
#include <numbers>

namespace 
{

double evaluateSin(double degrees) 
{
    return std::sin(std::remainder(degrees, 360.0) * std::numbers::pi / 180.0); // Стандартная std::sin() принимает радианы, поэтому мы переводим градусы
}

CalculatorPlugin const plugin{"sin", evaluateSin};

}

extern "C" __declspec(dllexport) CalculatorPlugin const* calculator_plugin() noexcept 
{
    return &plugin;
}
