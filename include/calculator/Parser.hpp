#pragma once

#include "calculator/Lexer.hpp"
#include "calculator/PluginManager.hpp"

namespace calculator
{

class Parser
{
public:
    Parser(std::string const& input, PluginManager const& plugins);
    double evaluate();

private:
    Lexer _lexer;
    Token _current;
    PluginManager const& _plugins;

    void readNextToken()
    {
        _current = _lexer.next(); // Получить следующий токен
    }
    void expect(TokenType kind, std::string const& message);
    double parseExpression(int minPriority = 0, unsigned depth = 1);
    double parseValue(unsigned depth);
};

}
