#include "calculator/Parser.hpp"
#include "calculator/Operators.hpp"

#include <cmath>
#include <stdexcept>

namespace calculator
{
namespace
{

std::runtime_error error(std::string const& message, std::size_t position)
{
    // В сообщении позиции начинаются с единицы.
    return std::runtime_error(message + " (позиция " + std::to_string(position + 1) + ")");
}

constexpr unsigned maxExpressionDepth = 256;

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
        // Указываем, на каком операторе произошла ошибка.
        throw error(failure.what(), position);
    }
}

}

Parser::Parser(std::string const& input, PluginManager const& plugins) : _lexer(input), _plugins(plugins)
{
    readNextToken(); // К началу вычисления _current уже содержит первый токен.
}

// expect() используется там, где парсер ждёт конкретный токен.
// Если токен совпал, сразу переходим к следующему.
void Parser::expect(TokenType kind, std::string const& message)
{
    if (_current.kind != kind)
    {
        throw error(message, _current.position);
    }
    readNextToken();
}

double Parser::evaluate()
{
    // Первый вызов начинает с порога 0 и глубины 1.
    double result = parseExpression();
    if (_current.kind != TokenType::End)
    {
        throw error("Лишние символы или пропущен знак операции", _current.position);
    }
    return result;
}

// Разбираем выражение, пока приоритет операторов не ниже порога.
// В 2 + 3 * 4 + 1 вызов справа от первого плюса вернёт 12
// и оставит _current на втором плюсе.
double Parser::parseExpression(int minPriority, unsigned depth)
{
    // Вложенные вызовы увеличивают depth. Итерации цикла ниже идут на одной глубине.
    if (depth > maxExpressionDepth)
    {
        throw error("Слишком большая вложенность выражения", _current.position);
    }

    // У каждого вызова свой left. Все вызовы читают токены через общее поле _current.
    double left = parseValue(depth);
    while (_current.kind == TokenType::Operator)
    {
        const auto* operation = operators::findBinaryOperator(_current.symbol);
        if (operation == nullptr || operation->priority < minPriority)
        {
            // Оставляем текущий токен для внешнего вызова.
            // Вызов уже накопил свой результат в left, поэтому дальше просто вернёт его.
            break;
        }

        // Сохраняем позицию оператора для ошибки, пока _current указывает на него.
        const std::size_t position = _current.position;
        // Для левой группировки оператор того же приоритета остаётся внешнему вызову.
        int rightMinPriority;
        if (operation->associativity == operators::Associativity::Left)
        {
            rightMinPriority = operation->priority + 1;
        }
        else
        {
            // При правой группировке равный приоритет подходит: 2^3^2 = 2^(3^2).
            rightMinPriority = operation->priority;
        }
        readNextToken();
        // Рекурсия: parseExpression() вызывает себя, чтобы получить число справа.
        // Вложенный вызов читает правую часть и сдвигает общий _current.
        const double right = parseExpression(rightMinPriority, depth + 1);
        // Как только right готов, сразу считаем операцию и обновляем left.
        left = applyOperator(*operation, left, right, position);
    }
    return left;
}

double Parser::parseValue(unsigned depth)
{
    // Когда ждём операнд, + и - означают знак.
    if (_current.kind == TokenType::Operator && (_current.symbol == '+' || _current.symbol == '-'))
    {
        const char sign = _current.symbol;
        readNextToken();
        // Рекурсия через унарный знак. В -2^2 вложенный вызов сначала считает 2^2.
        const double operand = parseExpression(operators::unaryPriority, depth + 1);
        if (sign == '-')
        {
            return -operand;
        }
        else
        {
            return operand;
        }
    }

    if (_current.kind == TokenType::Number)
    {
        double value = _current.number;
        readNextToken();
        return value;
    }
    if (_current.kind == TokenType::LeftParenthesis)
    {
        readNextToken();
        // Рекурсивно разбираем новое выражение после открывающей скобки.
        // Внутри скобок разрешены операторы любого приоритета.
        double value = parseExpression(0, depth + 1);
        expect(TokenType::RightParenthesis, "Ожидалась закрывающая скобка ')'");
        return value;
    }
    if (_current.kind == TokenType::Identifier)
    {
        // После чтения следующего токена имя из _current исчезнет.
        std::string name = _current.text;
        readNextToken();
        expect(TokenType::LeftParenthesis, "После имени функции ожидалась скобка '('");
        // Аргумент тоже разбираем рекурсивно. В sin(30 + 60) получаем 90.
        double argument = parseExpression(0, depth + 1);
        expect(TokenType::RightParenthesis, "После аргумента ожидалась скобка ')'");
        return _plugins.call(name, argument);
    }
    throw error("Ожидалось число, функция или выражение в скобках", _current.position);
}

}
