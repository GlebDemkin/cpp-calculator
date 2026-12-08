#pragma once

#include <cmath>
#include <stdexcept>

namespace calculator::operators
{

enum class Associativity
{
    Left, Right
};

struct BinaryOperator
{
    char symbol;
    int priority;
    Associativity associativity;
    double (*evaluate)(double, double);
};

inline double divide(double left, double right)
{
    if (right == 0)
    {
        throw std::runtime_error("Деление на ноль");
    }
    return left / right;
}

inline double power(double base, double exponent)
{
    if (std::trunc(exponent) != exponent)
    {
        throw std::runtime_error("Показатель степени должен быть целым");
    }
    if (base == 0 && exponent <= 0)
    {
        throw std::runtime_error("Нельзя вычислить 0^0 или ноль в отрицательной степени");
    }
    return std::pow(base, exponent);
}

// Знак связывает сильнее умножения, но слабее степени: -2^2 = -(2^2).
inline constexpr int unaryPriority = 30;

inline constexpr BinaryOperator binaryOperators[] =
{
    {'+', 10, Associativity::Left,  [](double left, double right) { return left + right; }},
    {'-', 10, Associativity::Left,  [](double left, double right) { return left - right; }},
    {'*', 20, Associativity::Left,  [](double left, double right) { return left * right; }},
    {'/', 20, Associativity::Left,  divide},
    {'^', 40, Associativity::Right, power}
};

inline BinaryOperator const* findBinaryOperator(char symbol)
{
    for (auto const& operation : binaryOperators)
    {
        if (operation.symbol == symbol)
        {
            return &operation;
        }
    }
    return nullptr;
}

}
