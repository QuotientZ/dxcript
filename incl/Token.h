#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dx {

enum class TokenType : std::uint8_t {
    EndOfFile = 0,
    Invalid,

    KwUtil,
    KwStr,
    KwInt,
    KwLoop,
    KwTo,
    KwFunc,
    KwIf,
    KwElse,
    KwReturn,

    Identifier,
    IntLiteral,
    StringLiteral,

    LBracket,
    RBracket,
    LParen,
    RParen,
    Colon,
    Semicolon,
    Equal,
    Dot,
    Comma
};

struct Token {
    TokenType type = TokenType::EndOfFile;
    std::string_view lexeme{};
    std::size_t line = 1;
    std::size_t column = 1;
};

constexpr const char* tokenTypeName(TokenType type) noexcept {
    switch (type) {
        case TokenType::EndOfFile:     return "EOF";
        case TokenType::Invalid:       return "INVALID";
        case TokenType::KwUtil:        return "KW_UTIL";
        case TokenType::KwStr:         return "KW_STR";
        case TokenType::KwInt:         return "KW_INT";
        case TokenType::KwLoop:        return "KW_LOOP";
        case TokenType::KwTo:          return "KW_TO";
        case TokenType::KwFunc:        return "KW_FUNC";
        case TokenType::KwIf:          return "KW_IF";
        case TokenType::KwElse:        return "KW_ELSE";
        case TokenType::KwReturn:      return "KW_RETURN";
        case TokenType::Identifier:    return "IDENT";
        case TokenType::IntLiteral:    return "INT";
        case TokenType::StringLiteral: return "STRING";
        case TokenType::LBracket:      return "LBRACKET";
        case TokenType::RBracket:      return "RBRACKET";
        case TokenType::LParen:        return "LPAREN";
        case TokenType::RParen:        return "RPAREN";
        case TokenType::Colon:         return "COLON";
        case TokenType::Semicolon:     return "SEMICOLON";
        case TokenType::Equal:         return "EQUAL";
        case TokenType::Dot:           return "DOT";
        case TokenType::Comma:         return "COMMA";
    }
    return "UNKNOWN";
}

} // namespace dx
