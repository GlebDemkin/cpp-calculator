#pragma once

#include <cstddef>
#include <string>

namespace calculator 
{

enum class TokenType
{
    Number, Identifier, Plus, Minus, Multiply, Divide, Power,
    LeftParenthesis, RightParenthesis, End
};

struct Token 
{
    TokenType kind = TokenType::End;
    double number  = 0;
    std::string text;
    std::size_t position = 0;
};

class Lexer 
{
public:
    explicit Lexer(std::string const& input);
    Token next();

private:
    void skipWhitespace();
    Token readNumberToken();
    Token readIdentifierToken();
    Token readSymbolToken();

    std::string _input;
    std::size_t _position = 0;
};

}
