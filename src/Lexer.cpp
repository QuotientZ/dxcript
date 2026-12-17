#include "Lexer.h"
#include "dxc.h"

#include <new>

namespace dx {

Lexer::Lexer(std::string_view source) noexcept : source_(source) {}

void Lexer::reset(std::string_view source) noexcept {
    source_ = source;
    index_ = 0;
    line_ = 1;
    column_ = 1;
    hasError_ = false;
    lastError_.clear();
}

bool Lexer::hasError() const noexcept { return hasError_; }
const std::string& Lexer::lastError() const noexcept { return lastError_; }
bool Lexer::isAtEnd() const noexcept { return index_ >= source_.size(); }
char Lexer::peek() const noexcept { return isAtEnd() ? '\0' : source_[index_]; }

char Lexer::advance() noexcept {
    const char c = source_[index_++];
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else if (c == '\r') {
        if (peek() != '\n') {
            ++line_;
            column_ = 1;
        }
    } else {
        ++column_;
    }
    return c;
}

void Lexer::skipWhitespaceAndComments() noexcept {
    while (!isAtEnd()) {
        const char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else if (c == '@') {
            while (!isAtEnd() && peek() != '\n' && peek() != '\r') {
                advance();
            }
        } else {
            break;
        }
    }
}

Token Lexer::makeError(std::size_t startIndex, std::size_t startLine, std::size_t startCol, const char* message) {
    hasError_ = true;
    lastError_ = std::to_string(startLine) + ":" + std::to_string(startCol) + ": " + message;
    return Token{TokenType::Invalid, source_.substr(startIndex, index_ - startIndex), startLine, startCol};
}

Token Lexer::lexString() {
    const std::size_t startIndex = index_;
    const std::size_t startLine = line_;
    const std::size_t startCol = column_;
    advance(); // consume opening '"'

    bool badEscape = false;
    while (!isAtEnd()) {
        const char c = peek();
        if (c == '"') {
            advance();
            if (badEscape) {
                return makeError(startIndex, startLine, startCol, "Unknown escape sequence in string literal");
            }
            return Token{TokenType::StringLiteral, source_.substr(startIndex, index_ - startIndex), startLine, startCol};
        }
        if (c == '\n' || c == '\r') {
            return makeError(startIndex, startLine, startCol, "Unterminated string literal");
        }
        if (c == '\\') {
            advance();
            if (isAtEnd() || peek() == '\n' || peek() == '\r') {
                return makeError(startIndex, startLine, startCol, "Unterminated string literal");
            }
            const char esc = advance();
            if (esc != '"' && esc != 'n' && esc != '\\') {
                badEscape = true;
            }
        } else {
            advance();
        }
    }
    return makeError(startIndex, startLine, startCol, "Unterminated string literal");
}

Token Lexer::lexNumber() noexcept {
    const std::size_t startIndex = index_;
    const std::size_t startLine = line_;
    const std::size_t startCol = column_;
    while (!isAtEnd() && isDigit(peek())) {
        advance();
    }
    return Token{TokenType::IntLiteral, source_.substr(startIndex, index_ - startIndex), startLine, startCol};
}

Token Lexer::lexIdentifierOrKeyword() noexcept {
    const std::size_t startIndex = index_;
    const std::size_t startLine = line_;
    const std::size_t startCol = column_;
    while (!isAtEnd() && isIdentContinue(peek())) {
        advance();
    }
    const std::string_view lexeme = source_.substr(startIndex, index_ - startIndex);
    return Token{keywordOrIdent(lexeme), lexeme, startLine, startCol};
}

Token Lexer::nextToken() {
    skipWhitespaceAndComments();
    if (isAtEnd()) {
        return Token{TokenType::EndOfFile, {}, line_, column_};
    }

    const char c = peek();
    if (c == '"') {
        return lexString();
    }
    if (isDigit(c)) {
        return lexNumber();
    }
    if (isIdentStart(c)) {
        return lexIdentifierOrKeyword();
    }

    const std::size_t startIndex = index_;
    const std::size_t startLine = line_;
    const std::size_t startCol = column_;
    advance();

    TokenType type = TokenType::Invalid;
    switch (c) {
        case '[': type = TokenType::LBracket; break;
        case ']': type = TokenType::RBracket; break;
        case '(': type = TokenType::LParen; break;
        case ')': type = TokenType::RParen; break;
        case ':': type = TokenType::Colon; break;
        case ';': type = TokenType::Semicolon; break;
        case '.': type = TokenType::Dot; break;
        case ',': type = TokenType::Comma; break;
        case '+': type = TokenType::Plus; break;
        case '-': type = TokenType::Minus; break;
        case '*': type = TokenType::Star; break;
        case '/': type = TokenType::Slash; break;
        case '%': type = TokenType::Percent; break;
        case '=':
            if (peek() == '=') { advance(); type = TokenType::EqualEqual; }
            else { type = TokenType::Equal; }
            break;
        case '!':
            if (peek() == '=') { advance(); type = TokenType::BangEqual; }
            else { type = TokenType::Bang; }
            break;
        case '<':
            if (peek() == '=') { advance(); type = TokenType::LessEqual; }
            else { type = TokenType::Less; }
            break;
        case '>':
            if (peek() == '=') { advance(); type = TokenType::GreaterEqual; }
            else { type = TokenType::Greater; }
            break;
        case '&':
            if (peek() == '&') { advance(); type = TokenType::AmpAmp; break; }
            return makeError(startIndex, startLine, startCol, "Unexpected character");
        case '|':
            if (peek() == '|') { advance(); type = TokenType::PipePipe; break; }
            return makeError(startIndex, startLine, startCol, "Unexpected character");
        default:
            return makeError(startIndex, startLine, startCol, "Unexpected character");
    }

    return Token{type, source_.substr(startIndex, index_ - startIndex), startLine, startCol};
}

bool Lexer::isDigit(char c) noexcept { return c >= '0' && c <= '9'; }
bool Lexer::isIdentStart(char c) noexcept { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
bool Lexer::isIdentContinue(char c) noexcept { return isIdentStart(c) || isDigit(c); }

TokenType Lexer::keywordOrIdent(std::string_view lexeme) noexcept {
    if (lexeme == "util")     return TokenType::KwUtil;
    if (lexeme == "str")      return TokenType::KwStr;
    if (lexeme == "int")      return TokenType::KwInt;
    if (lexeme == "bool")     return TokenType::KwBool;
    if (lexeme == "true")     return TokenType::KwTrue;
    if (lexeme == "false")    return TokenType::KwFalse;
    if (lexeme == "loop")     return TokenType::KwLoop;
    if (lexeme == "while")    return TokenType::KwWhile;
    if (lexeme == "to")       return TokenType::KwTo;
    if (lexeme == "break")    return TokenType::KwBreak;
    if (lexeme == "continue") return TokenType::KwContinue;
    if (lexeme == "func")     return TokenType::KwFunc;
    if (lexeme == "if")       return TokenType::KwIf;
    if (lexeme == "else")     return TokenType::KwElse;
    if (lexeme == "return")   return TokenType::KwReturn;
    return TokenType::Identifier;
}

static_assert(static_cast<int>(TokenType::KwWhile) == static_cast<int>(DX_TOK_KW_WHILE));
static_assert(static_cast<int>(TokenType::KwReturn) == static_cast<int>(DX_TOK_KW_RETURN));
static_assert(static_cast<int>(TokenType::PipePipe) == static_cast<int>(DX_TOK_PIPE_PIPE));

} // namespace dx

struct dx_context {
    dx::Lexer lexer;
};

extern "C" {

dx_context* dx_create(void) { return new (std::nothrow) dx_context(); }
void dx_destroy(dx_context* ctx) { delete ctx; }

void dx_lex_begin(dx_context* ctx, const char* source, size_t length) {
    if (!ctx) return;
    const std::string_view view = (source && length > 0) ? std::string_view(source, length) : std::string_view{};
    ctx->lexer.reset(view);
}

int dx_lex_next(dx_context* ctx, dx_token* out_token) {
    if (!ctx || !out_token) return -1;
    const dx::Token tok = ctx->lexer.nextToken();
    out_token->type = static_cast<dx_token_type>(tok.type);
    out_token->lexeme = tok.lexeme.data();
    out_token->length = tok.lexeme.size();
    out_token->line = tok.line;
    out_token->column = tok.column;
    return tok.type == dx::TokenType::EndOfFile ? 0 : 1;
}

int dx_lex_has_error(const dx_context* ctx) { return (ctx && ctx->lexer.hasError()) ? 1 : 0; }
const char* dx_lex_error(const dx_context* ctx) { return (ctx && ctx->lexer.hasError()) ? ctx->lexer.lastError().c_str() : ""; }
const char* dx_token_type_name(dx_token_type type) { return dx::tokenTypeName(static_cast<dx::TokenType>(type)); }

} // extern "C"
