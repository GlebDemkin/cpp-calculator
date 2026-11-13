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
    Lexer lexer_;
    Token current_;
    PluginManager const& plugins_;

    void readNextToken() 
    { 
        current_ = lexer_.next();  // Получить следующий токен
    }
    void expect(TokenType kind, std::string const& message);
    double parseExpression(int minPriority = 0, unsigned depth = 1);
    double parseOperand(unsigned depth);
    double parsePrimary(unsigned depth);
};

}
