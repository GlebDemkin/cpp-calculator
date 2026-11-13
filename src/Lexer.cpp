#include "calculator/Lexer.hpp"

#include <stdexcept>

namespace calculator 
{
namespace 
{

bool digit(char value) 
{ 
    return value >= '0' && value <= '9';  // Распознаёт цифры
}

bool letter(char value) 
{
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') || value == '_'; // Распознаёт буквы и нижнее подчёркивание
}

bool space(char value) 
{
    return value == ' ' || value == '\t' || value == '\r' || value == '\n'; // Распознаёт пробел, табуляцию и переводы строк
}

std::runtime_error error(std::string const& message, std::size_t position) 
{
    return std::runtime_error(message + " (позиция " + std::to_string(position + 1) + ")"); 
}

}

Lexer::Lexer(std::string const& input) : _input(input)
{
}

Token Lexer::next()
{
    skipWhitespace();

    if (_position == _input.size())
    {
        Token token;
        token.position = _position;
        return token;
    }

    const char value = _input[_position];
    if (digit(value) || value == '.')
    {
        return readNumberToken();
    }
    if (letter(value))
    {
        return readIdentifierToken();
    }
    return readSymbolToken();
}

void Lexer::skipWhitespace()
{
    while (_position < _input.size() && space(_input[_position]))
    {
        ++_position;
    }
}

Token Lexer::readNumberToken()
{
    Token token;
    token.position = _position;

    // Читаем цифры до и после точки. Хотя бы одна цифра обязательна.
    bool hasDigit = false;
    while (_position < _input.size() && digit(_input[_position]))
    {
        hasDigit = true;
        ++_position;
    }
    if (_position < _input.size() && _input[_position] == '.')
    {
        ++_position;
        while (_position < _input.size() && digit(_input[_position]))
        {
            hasDigit = true;
            ++_position;
        }
    }
    if (!hasDigit)
    {
        throw error("Ожидалось число", token.position);
    }

    // После выделения числа извлекаем часть строки
    token.kind = TokenType::Number;
    token.text = _input.substr(token.position, _position - token.position);
    try
    {
        token.number = std::stod(token.text); // Преобразуем строку в double
    }
    catch (std::exception const&)
    {
        throw error("Число выходит за допустимый диапазон", token.position);
    }
    return token;
}

Token Lexer::readIdentifierToken()
{
    Token token;
    token.position = _position;

    ++_position;
    while (_position < _input.size() && (letter(_input[_position]) || digit(_input[_position])))
    {
        ++_position;
    }
    token.kind = TokenType::Identifier;
    token.text = _input.substr(token.position, _position - token.position);
    return token;
}

Token Lexer::readSymbolToken()
{
    Token token;
    token.position = _position;

    // Операции и скобки
    const char value = _input[_position];
    ++_position;
    switch (value)
    {
    case '+': token.kind = TokenType::Plus; break;
    case '-': token.kind = TokenType::Minus; break;
    case '*': token.kind = TokenType::Multiply; break;
    case '/': token.kind = TokenType::Divide; break;
    case '^': token.kind = TokenType::Power; break;
    case '(': token.kind = TokenType::LeftParenthesis; break;
    case ')': token.kind = TokenType::RightParenthesis; break;
    default: throw error("Недопустимый символ", token.position);
    }
    return token;
}

}
