#pragma once

#include "Token.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace dx {

class Lexer {
public:
    explicit Lexer(std::string_view source = {}) noexcept;

    void reset(std::string_view source) noexcept;
    Token nextToken();

    bool hasError() const noexcept;
    const std::string& lastError() const noexcept;

private:
    bool isAtEnd() const noexcept;
    char peek() const noexcept;
    char advance() noexcept;

    void skipWhitespaceAndComments() noexcept;
    Token lexString();
    Token lexNumber() noexcept;
    Token lexIdentifierOrKeyword() noexcept;
    Token makeError(std::size_t startIndex, std::size_t startLine, std::size_t startCol, const char* message);

    static bool isDigit(char c) noexcept;
    static bool isIdentStart(char c) noexcept;
    static bool isIdentContinue(char c) noexcept;
    static TokenType keywordOrIdent(std::string_view lexeme) noexcept;

    std::string_view source_;
    std::size_t index_ = 0;
    std::size_t line_ = 1;
    std::size_t column_ = 1;
    bool hasError_ = false;
    std::string lastError_;
};

} // namespace dx
