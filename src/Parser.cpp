#include "calculator/Parser.hpp"
#include "BinaryOperators.hpp"

#include <cmath>
#include <stdexcept>

namespace calculator
{
namespace
{

std::runtime_error error(std::string const& message, std::size_t position)
{
    return std::runtime_error(message + " (позиция " + std::to_string(position + 1) + ")");
}

constexpr unsigned maxExpressionDepth = 256;
// Знак связывает сильнее умножения, но слабее степени: -2^2 = -(2^2).
constexpr int unaryPriority = 30;

double applyOperator(operators::BinaryOperator const& operation, double left, double right, std::size_t position)
{
    try
    {
        const double result = operation.evaluate(left, right);
        if (!std::isfinite(result))
        {
            throw std::runtime_error("Недопустимый результат или переполнение");
        }
        return result;
    }
    catch (std::runtime_error const& failure)
    {
        throw error(failure.what(), position);
    }
}

}

Parser::Parser(std::string const& input, PluginManager const& plugins) : lexer_(input), plugins_(plugins)
{
    readNextToken(); // К началу вычисления current_ уже содержит первый токен.
}

void Parser::expect(TokenType kind, std::string const& message)
{
    if (current_.kind != kind)
    {
        throw error(message, current_.position);
    }
    readNextToken();
}

double Parser::evaluate()
{
    double result = parseExpression();
    if (current_.kind != TokenType::End)
    {
        throw error("Лишние символы или пропущен знак операции", current_.position);
    }
    return result;
}

double Parser::parseExpression(int minPriority, unsigned depth)
{
    if (depth > maxExpressionDepth)
    {
        throw error("Слишком большая вложенность выражения", current_.position);
    }

    double left = parseOperand(depth);
    while (current_.kind == TokenType::Operator)
    {
        const auto* operation = operators::findBinaryOperator(current_.symbol);
        if (operation == nullptr || operation->priority < minPriority)
        {
            break;
        }

        const std::size_t position = current_.position;
        // Для левой группировки оператор того же приоритета остаётся внешнему вызову.
        const int rightMinPriority = operation->priority
            + (operation->associativity == operators::Associativity::Left ? 1 : 0);
        readNextToken();
        const double right = parseExpression(rightMinPriority, depth + 1);
        left = applyOperator(*operation, left, right, position);
    }
    return left;
}

double Parser::parseOperand(unsigned depth)
{
    if (current_.kind == TokenType::Operator && (current_.symbol == '+' || current_.symbol == '-'))
    {
        const char sign = current_.symbol;
        readNextToken();
        const double operand = parseExpression(unaryPriority, depth + 1);
        return sign == '-' ? -operand : operand;
    }
    return parsePrimary(depth);
}

double Parser::parsePrimary(unsigned depth)
{
    if (current_.kind == TokenType::Number)
    {
        double value = current_.number;
        readNextToken();
        return value;
    }
    if (current_.kind == TokenType::LeftParenthesis)
    {
        readNextToken();
        double value = parseExpression(0, depth + 1);
        expect(TokenType::RightParenthesis, "Ожидалась закрывающая скобка ')'");
        return value;
    }
    if (current_.kind == TokenType::Identifier)
    {
        std::string name = current_.text;
        readNextToken();
        expect(TokenType::LeftParenthesis, "После имени функции ожидалась скобка '('");
        double argument = parseExpression(0, depth + 1);
        expect(TokenType::RightParenthesis, "После аргумента ожидалась скобка ')'");
        return plugins_.call(name, argument);
    }
    throw error("Ожидалось число, функция или выражение в скобках", current_.position);
}

}
