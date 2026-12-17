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
    KwBool,
    KwTrue,
    KwFalse,
    KwLoop,
    KwWhile,
    KwTo,
    KwBreak,
    KwContinue,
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
    Comma,

    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Bang,
    Less,
    Greater,

    EqualEqual,
    BangEqual,
    LessEqual,
    GreaterEqual,
    AmpAmp,
    PipePipe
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
        case TokenType::KwBool:        return "KW_BOOL";
        case TokenType::KwTrue:        return "KW_TRUE";
        case TokenType::KwFalse:       return "KW_FALSE";
        case TokenType::KwLoop:        return "KW_LOOP";
        case TokenType::KwWhile:       return "KW_WHILE";
        case TokenType::KwTo:          return "KW_TO";
        case TokenType::KwBreak:       return "KW_BREAK";
        case TokenType::KwContinue:    return "KW_CONTINUE";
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
        case TokenType::Plus:          return "PLUS";
        case TokenType::Minus:         return "MINUS";
        case TokenType::Star:          return "STAR";
        case TokenType::Slash:         return "SLASH";
        case TokenType::Percent:       return "PERCENT";
        case TokenType::Bang:          return "BANG";
        case TokenType::Less:          return "LESS";
        case TokenType::Greater:       return "GREATER";
        case TokenType::EqualEqual:    return "EQUAL_EQUAL";
        case TokenType::BangEqual:     return "BANG_EQUAL";
        case TokenType::LessEqual:     return "LESS_EQUAL";
        case TokenType::GreaterEqual:  return "GREATER_EQUAL";
        case TokenType::AmpAmp:        return "AMP_AMP";
        case TokenType::PipePipe:      return "PIPE_PIPE";
    }
    return "UNKNOWN";
}

} // namespace dx
