
## File: `./incl/Ast.h`

```cpp
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace dx {

enum class TypeKind : std::uint8_t {
    Str,
    Int
};

constexpr const char* typeKindName(TypeKind kind) noexcept {
    switch (kind) {
        case TypeKind::Str: return "str";
        case TypeKind::Int: return "int";
    }
    return "unknown";
}

enum class ExprKind : std::uint8_t {
    IntLiteral,
    StringLiteral,
    Identifier,
    Unary,
    Binary,
    Call,
    MemberCall
};

enum class UnaryOp : std::uint8_t {
    Neg,
    Not
};

enum class BinaryOp : std::uint8_t {
    Add, Sub, Mul, Div, Mod,
    Eq, Ne, Lt, Le, Gt, Ge,
    And, Or
};

struct Expr {
    ExprKind kind;
    std::size_t line;
    std::size_t column;

    Expr(ExprKind k, std::size_t l, std::size_t c) noexcept : kind(k), line(l), column(c) {}
    virtual ~Expr() = default;
};

using ExprPtr = std::unique_ptr<Expr>;

struct IntExpr final : Expr {
    std::string_view value;

    IntExpr(std::string_view v, std::size_t l, std::size_t c) noexcept
        : Expr(ExprKind::IntLiteral, l, c), value(v) {}
};

struct StringExpr final : Expr {
    std::string_view value;

    StringExpr(std::string_view v, std::size_t l, std::size_t c) noexcept
        : Expr(ExprKind::StringLiteral, l, c), value(v) {}
};

struct IdentExpr final : Expr {
    std::string_view name;

    IdentExpr(std::string_view n, std::size_t l, std::size_t c) noexcept
        : Expr(ExprKind::Identifier, l, c), name(n) {}
};

struct UnaryExpr final : Expr {
    UnaryOp op;
    ExprPtr operand;

    UnaryExpr(UnaryOp o, ExprPtr expr, std::size_t l, std::size_t c) noexcept
        : Expr(ExprKind::Unary, l, c), op(o), operand(std::move(expr)) {}
};

struct BinaryExpr final : Expr {
    BinaryOp op;
    ExprPtr left;
    ExprPtr right;

    BinaryExpr(BinaryOp o, ExprPtr lhs, ExprPtr rhs, std::size_t l, std::size_t c) noexcept
        : Expr(ExprKind::Binary, l, c), op(o), left(std::move(lhs)), right(std::move(rhs)) {}
};

struct CallExpr final : Expr {
    ExprPtr callee;
    std::vector<ExprPtr> args;

    CallExpr(ExprPtr cal, std::vector<ExprPtr> a, std::size_t l, std::size_t c) noexcept
        : Expr(ExprKind::Call, l, c), callee(std::move(cal)), args(std::move(a)) {}
};

struct MemberCallExpr final : Expr {
    ExprPtr object;
    std::string_view method;
    std::vector<ExprPtr> args;

    MemberCallExpr(ExprPtr obj, std::string_view m, std::vector<ExprPtr> a, std::size_t l, std::size_t c) noexcept
        : Expr(ExprKind::MemberCall, l, c), object(std::move(obj)), method(m), args(std::move(a)) {}
};

enum class StmtKind : std::uint8_t {
    Import,
    VarDecl,
    Assign,
    LoopRepeat,
    LoopRange,
    FuncDecl,
    If,
    Return,
    Expr
};

struct Stmt {
    StmtKind kind;
    std::size_t line;
    std::size_t column;

    Stmt(StmtKind k, std::size_t l, std::size_t c) noexcept : kind(k), line(l), column(c) {}
    virtual ~Stmt() = default;
};

using StmtPtr = std::unique_ptr<Stmt>;

struct Param {
    TypeKind type;
    std::string_view name;
    std::size_t line;
    std::size_t column;
};

struct ImportStmt final : Stmt {
    std::vector<std::string_view> modules;

    ImportStmt(std::vector<std::string_view> mods, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::Import, l, c), modules(std::move(mods)) {}
};

struct VarDeclStmt final : Stmt {
    TypeKind type;
    std::string_view name;

    VarDeclStmt(TypeKind t, std::string_view n, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::VarDecl, l, c), type(t), name(n) {}
};

struct AssignStmt final : Stmt {
    std::string_view name;
    ExprPtr value;

    AssignStmt(std::string_view n, ExprPtr v, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::Assign, l, c), name(n), value(std::move(v)) {}
};

struct LoopRepeatStmt final : Stmt {
    ExprPtr count;
    std::vector<StmtPtr> body;

    LoopRepeatStmt(ExprPtr cnt, std::vector<StmtPtr> b, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::LoopRepeat, l, c), count(std::move(cnt)), body(std::move(b)) {}
};

struct LoopRangeStmt final : Stmt {
    std::string_view varName;
    ExprPtr start;
    ExprPtr end;
    std::vector<StmtPtr> body;

    LoopRangeStmt(std::string_view var, ExprPtr s, ExprPtr e, std::vector<StmtPtr> b, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::LoopRange, l, c), varName(var), start(std::move(s)), end(std::move(e)), body(std::move(b)) {}
};

struct FuncDeclStmt final : Stmt {
    std::string_view name;
    std::vector<Param> params;
    std::vector<StmtPtr> body;

    FuncDeclStmt(std::string_view n, std::vector<Param> p, std::vector<StmtPtr> b, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::FuncDecl, l, c), name(n), params(std::move(p)), body(std::move(b)) {}
};

struct IfStmt final : Stmt {
    ExprPtr condition;
    std::vector<StmtPtr> thenBranch;
    std::vector<StmtPtr> elseBranch;
    bool hasElse = false;

    IfStmt(ExprPtr cond, std::vector<StmtPtr> thenB, std::vector<StmtPtr> elseB, bool hasE, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::If, l, c), condition(std::move(cond)), thenBranch(std::move(thenB)), elseBranch(std::move(elseB)), hasElse(hasE) {}
};

struct ReturnStmt final : Stmt {
    ExprPtr value;

    ReturnStmt(ExprPtr v, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::Return, l, c), value(std::move(v)) {}
};

struct ExprStmt final : Stmt {
    ExprPtr expr;

    ExprStmt(ExprPtr e, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::Expr, l, c), expr(std::move(e)) {}
};

struct Program {
    std::vector<StmtPtr> statements;
};

} // namespace dx

```
---

## File: `./incl/Lexer.h`

```cpp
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

```
---

## File: `./incl/Parser.h`

```cpp
#pragma once

#include "Ast.h"
#include "Lexer.h"

#include <string>
#include <vector>

namespace dx {

class Parser {
public:
    explicit Parser(Lexer& lexer);

    Program parseProgram();

    bool hasError() const noexcept { return hasError_; }
    const std::string& error() const noexcept { return error_; }

private:
    bool check(TokenType type) const noexcept { return current_.type == type; }
    bool checkNext(TokenType type) const noexcept { return next_.type == type; }
    Token advance();
    bool match(TokenType type) { if (!check(type)) return false; advance(); return true; }
    Token expect(TokenType type, const char* expectedDesc);
    void setError(const Token& tok, const std::string& message);

    StmtPtr parseStatement();
    StmtPtr parseImport();
    StmtPtr parseVarDecl();
    StmtPtr parseAssign();
    StmtPtr parseLoop();
    StmtPtr parseFuncDecl();
    StmtPtr parseIf();
    StmtPtr parseReturn();
    StmtPtr parseExprStmt();

    std::vector<StmtPtr> parseBlock();
    std::vector<Param> parseParamList();
    std::vector<ExprPtr> parseArgList();
    bool parseType(TypeKind& outType);

    ExprPtr parseExpr() { return parseBinary(1); }
    ExprPtr parseBinary(int minPrec);
    ExprPtr parseUnary();
    ExprPtr parsePostfix();
    ExprPtr parsePrimary();

    Lexer& lexer_;
    Token current_;
    Token next_;
    std::string currentLexErr_;
    std::string nextLexErr_;
    bool hasError_ = false;
    std::string error_;
};

} // namespace dx

```
---

## File: `./incl/Token.h`

```cpp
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

```
---

## File: `./incl/Value.h`

```cpp
#pragma once

#include <cstdint>
#include <ostream>
#include <string>
#include <utility>
#include <variant>

namespace dx {

enum class ValueKind : std::uint8_t {
    None = 0,
    Int,
    Str,
    Bool
};

class Value {
public:
    Value() noexcept : data_(std::monostate{}) {}

    static Value none() noexcept { return Value(); }
    static Value fromInt(std::int64_t v) noexcept { return Value(v); }
    static Value fromStr(std::string v) noexcept { return Value(std::move(v)); }
    static Value fromBool(bool v) noexcept { return Value(v); }

    ValueKind kind() const noexcept {
        return static_cast<ValueKind>(data_.index());
    }

    bool isNone() const noexcept { return kind() == ValueKind::None; }
    bool isInt() const noexcept { return kind() == ValueKind::Int; }
    bool isStr() const noexcept { return kind() == ValueKind::Str; }
    bool isBool() const noexcept { return kind() == ValueKind::Bool; }

    std::int64_t asInt() const { return std::get<std::int64_t>(data_); }
    const std::string& asStr() const { return std::get<std::string>(data_); }
    std::string& asStr() { return std::get<std::string>(data_); }
    bool asBool() const { return std::get<bool>(data_); }

    const char* typeName() const noexcept {
        switch (kind()) {
            case ValueKind::None: return "none";
            case ValueKind::Int:  return "int";
            case ValueKind::Str:  return "str";
            case ValueKind::Bool: return "bool";
        }
        return "unknown";
    }

    void print(std::ostream& os) const {
        switch (kind()) {
            case ValueKind::None: os << "none"; break;
            case ValueKind::Int:  os << asInt(); break;
            case ValueKind::Str:  os << asStr(); break;
            case ValueKind::Bool: os << (asBool() ? "true" : "false"); break;
        }
    }

private:
    explicit Value(std::int64_t v) noexcept : data_(v) {}
    explicit Value(std::string v) noexcept : data_(std::move(v)) {}
    explicit Value(bool v) noexcept : data_(v) {}

    std::variant<std::monostate, std::int64_t, std::string, bool> data_;
};

} // namespace dx

```
---

## File: `./incl/dxc.h`

```cpp
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dx_context dx_context;

typedef enum dx_token_type {
    DX_TOK_EOF = 0,
    DX_TOK_INVALID,

    DX_TOK_KW_UTIL,
    DX_TOK_KW_STR,
    DX_TOK_KW_INT,
    DX_TOK_KW_LOOP,
    DX_TOK_KW_TO,
    DX_TOK_KW_FUNC,
    DX_TOK_KW_IF,
    DX_TOK_KW_ELSE,
    DX_TOK_KW_RETURN,

    DX_TOK_IDENT,
    DX_TOK_INT,
    DX_TOK_STRING,

    DX_TOK_LBRACKET,
    DX_TOK_RBRACKET,
    DX_TOK_LPAREN,
    DX_TOK_RPAREN,
    DX_TOK_COLON,
    DX_TOK_SEMICOLON,
    DX_TOK_EQUAL,
    DX_TOK_DOT,
    DX_TOK_COMMA
} dx_token_type;

typedef struct dx_token {
    dx_token_type type;
    const char* lexeme;
    size_t length;
    size_t line;
    size_t column;
} dx_token;

dx_context* dx_create(void);
void dx_destroy(dx_context* ctx);

void dx_lex_begin(dx_context* ctx, const char* source, size_t length);
int dx_lex_next(dx_context* ctx, dx_token* out_token);
int dx_lex_has_error(const dx_context* ctx);
const char* dx_lex_error(const dx_context* ctx);
const char* dx_token_type_name(dx_token_type type);

#ifdef __cplusplus
}
#endif

```
---

## File: `./src/Interpreter.cpp`

```cpp
#include "Interpreter.h"

#include <charconv>
#include <cstdint>
#include <iostream>
#include <limits>
#include <utility>

namespace dx {

namespace {
constexpr std::size_t kMaxCallDepth = 1024;

bool matchesType(TypeKind expected, const Value& val) noexcept {
    return (expected == TypeKind::Str && val.isStr()) || (expected == TypeKind::Int && val.isInt());
}

void stripOccurrences(std::string& target, const std::string& needle) {
    if (needle.empty()) return;
    for (std::size_t pos = 0; (pos = target.find(needle, pos)) != std::string::npos;) target.erase(pos, needle.size());
}
} // namespace

Value Interpreter::fail(std::size_t line, std::size_t col, const std::string& message) {
    if (!hasError_) { hasError_ = true; error_ = std::to_string(line) + ":" + std::to_string(col) + ": " + message; }
    return Value::none();
}

Value* Interpreter::findVar(std::string_view name) noexcept {
    auto& frame = frames_.back();
    for (auto it = frame.rbegin(); it != frame.rend(); ++it) {
        if (auto found = it->find(name); found != it->end()) return &found->second;
    }
    if (frames_.size() > 1) {
        auto& globals = frames_.front().front();
        if (auto found = globals.find(name); found != globals.end()) return &found->second;
    }
    return nullptr;
}

std::string Interpreter::unescapeString(std::string_view raw) {
    if (raw.size() >= 2 && raw.front() == '"' && raw.back() == '"') raw = raw.substr(1, raw.size() - 2);
    std::string out;
    out.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 1 < raw.size()) { const char next = raw[++i]; out.push_back(next == 'n' ? '\n' : next); }
        else { out.push_back(raw[i]); }
    }
    return out;
}

void Interpreter::execBlock(const std::vector<StmtPtr>& stmts) {
    for (const auto& stmt : stmts) { execStmt(*stmt); if (hasError_ || returning_) break; }
}

void Interpreter::execStmt(const Stmt& stmt) {
    switch (stmt.kind) {
        case StmtKind::Import: break;
        case StmtKind::VarDecl: {
            const auto& v = static_cast<const VarDeclStmt&>(stmt);
            frames_.back().back()[v.name] = (v.type == TypeKind::Int) ? Value::fromInt(0) : Value::fromStr("");
            break;
        }
        case StmtKind::Assign: execAssign(static_cast<const AssignStmt&>(stmt)); break;
        case StmtKind::LoopRepeat: execLoopRepeat(static_cast<const LoopRepeatStmt&>(stmt)); break;
        case StmtKind::LoopRange: execLoopRange(static_cast<const LoopRangeStmt&>(stmt)); break;
        case StmtKind::FuncDecl: { const auto& fn = static_cast<const FuncDeclStmt&>(stmt); functions_[fn.name] = &fn; break; }
        case StmtKind::If: execIf(static_cast<const IfStmt&>(stmt)); break;
        case StmtKind::Return: execReturn(static_cast<const ReturnStmt&>(stmt)); break;
        case StmtKind::Expr: (void)evalExpr(*static_cast<const ExprStmt&>(stmt).expr); break;
    }
}

void Interpreter::execAssign(const AssignStmt& stmt) {
    Value val = evalExpr(*stmt.value);
    if (hasError_) return;
    Value* slot = findVar(stmt.name);
    if (!slot) { fail(stmt.line, stmt.column, "undefined variable '" + std::string(stmt.name) + "'"); return; }
    if (slot->kind() != val.kind()) { fail(stmt.line, stmt.column, std::string("type mismatch assigning ") + val.typeName() + " to " + slot->typeName()); return; }
    *slot = std::move(val);
}

void Interpreter::execLoopRepeat(const LoopRepeatStmt& stmt) {
    const Value countVal = evalExpr(*stmt.count);
    if (hasError_) return;
    if (!countVal.isInt()) { fail(stmt.line, stmt.column, "loop count must be an int"); return; }
    for (std::int64_t i = 0; i < countVal.asInt(); ++i) { execScopedBlock(stmt.body); if (hasError_ || returning_) break; }
}

void Interpreter::execLoopRange(const LoopRangeStmt& stmt) {
    const Value startVal = evalExpr(*stmt.start);
    if (hasError_) return;
    const Value endVal = evalExpr(*stmt.end);
    if (hasError_) return;
    if (!startVal.isInt() || !endVal.isInt()) { fail(stmt.line, stmt.column, "loop range bounds must be int"); return; }
    const std::int64_t start = startVal.asInt(), end = endVal.asInt(), step = (start <= end) ? 1 : -1;
    frames_.back().emplace_back();
    for (std::int64_t i = start; ; i += step) {
        frames_.back().back()[stmt.varName] = Value::fromInt(i);
        execBlock(stmt.body);
        if (hasError_ || returning_ || i == end) break;
    }
    frames_.back().pop_back();
}

void Interpreter::execIf(const IfStmt& stmt) {
    const Value cond = evalExpr(*stmt.condition);
    if (hasError_) return;
    if (!cond.isBool()) { fail(stmt.line, stmt.column, "if condition must evaluate to bool"); return; }
    if (cond.asBool()) execScopedBlock(stmt.thenBranch);
    else if (stmt.hasElse) execScopedBlock(stmt.elseBranch);
}

void Interpreter::execReturn(const ReturnStmt& stmt) {
    if (frames_.size() <= 1) { fail(stmt.line, stmt.column, "'return' outside of function"); return; }
    Value val = evalExpr(*stmt.value);
    if (hasError_) return;
    returnValue_ = std::move(val); returning_ = true;
}

Value Interpreter::evalExpr(const Expr& expr) {
    switch (expr.kind) {
        case ExprKind::IntLiteral: {
            const auto& e = static_cast<const IntExpr&>(expr);
            std::int64_t num = 0;
            const char* end = e.value.data() + e.value.size();
            const auto res = std::from_chars(e.value.data(), end, num);
            return (res.ec == std::errc{} && res.ptr == end) ? Value::fromInt(num) : fail(e.line, e.column, "invalid integer literal '" + std::string(e.value) + "'");
        }
        case ExprKind::StringLiteral: return Value::fromStr(unescapeString(static_cast<const StringExpr&>(expr).value));
        case ExprKind::Identifier: {
            const auto& e = static_cast<const IdentExpr&>(expr);
            const Value* slot = findVar(e.name);
            return slot ? *slot : fail(e.line, e.column, "undefined variable '" + std::string(e.name) + "'");
        }
        case ExprKind::Unary: return evalUnary(static_cast<const UnaryExpr&>(expr));
        case ExprKind::Binary: return evalBinary(static_cast<const BinaryExpr&>(expr));
        case ExprKind::Call: return evalCall(static_cast<const CallExpr&>(expr));
        case ExprKind::MemberCall: return evalMemberCall(static_cast<const MemberCallExpr&>(expr));
    }
    return Value::none();
}

Value Interpreter::evalUnary(const UnaryExpr& expr) {
    const Value val = evalExpr(*expr.operand);
    if (hasError_) return Value::none();
    if (expr.op == UnaryOp::Not) {
        return val.isBool() ? Value::fromBool(!val.asBool()) : fail(expr.line, expr.column, std::string("unary '!' requires bool, got ") + val.typeName());
    }
    if (!val.isInt()) return fail(expr.line, expr.column, std::string("unary '-' requires int, got ") + val.typeName());
    if (val.asInt() == std::numeric_limits<std::int64_t>::min()) return fail(expr.line, expr.column, "integer overflow");
    return Value::fromInt(-val.asInt());
}

Value Interpreter::evalBinary(const BinaryExpr& expr) {
    const Value lhs = evalExpr(*expr.left);
    if (hasError_) return Value::none();
    if (expr.op == BinaryOp::And || expr.op == BinaryOp::Or) {
        if (!lhs.isBool()) return fail(expr.line, expr.column, std::string("logical operator requires bool, got ") + lhs.typeName());
        if (expr.op == BinaryOp::And && !lhs.asBool()) return Value::fromBool(false);
        if (expr.op == BinaryOp::Or && lhs.asBool()) return Value::fromBool(true);
        const Value rhs = evalExpr(*expr.right);
        if (hasError_) return Value::none();
        return rhs.isBool() ? Value::fromBool(rhs.asBool()) : fail(expr.line, expr.column, std::string("logical operator requires bool, got ") + rhs.typeName());
    }
    const Value rhs = evalExpr(*expr.right);
    if (hasError_) return Value::none();
    if (expr.op == BinaryOp::Eq || expr.op == BinaryOp::Ne) {
        if (lhs.kind() != rhs.kind() || lhs.isNone()) return fail(expr.line, expr.column, std::string("cannot compare ") + lhs.typeName() + " and " + rhs.typeName());
        const bool eq = lhs.isInt() ? (lhs.asInt() == rhs.asInt()) : lhs.isStr() ? (lhs.asStr() == rhs.asStr()) : (lhs.asBool() == rhs.asBool());
        return Value::fromBool(expr.op == BinaryOp::Eq ? eq : !eq);
    }
    if (expr.op == BinaryOp::Add && lhs.isStr() && rhs.isStr()) return Value::fromStr(lhs.asStr() + rhs.asStr());
    if (!lhs.isInt() || !rhs.isInt()) return fail(expr.line, expr.column, std::string("type mismatch: ") + lhs.typeName() + " and " + rhs.typeName());
    const std::int64_t a = lhs.asInt(), b = rhs.asInt();
    switch (expr.op) {
        case BinaryOp::Add: return Value::fromInt(a + b);
        case BinaryOp::Sub: return Value::fromInt(a - b);
        case BinaryOp::Mul: return Value::fromInt(a * b);
        case BinaryOp::Div:
            if (b == 0) return fail(expr.line, expr.column, "division by zero");
            if (a == std::numeric_limits<std::int64_t>::min() && b == -1) return fail(expr.line, expr.column, "integer overflow");
            return Value::fromInt(a / b);
        case BinaryOp::Mod:
            if (b == 0) return fail(expr.line, expr.column, "modulo by zero");
            return Value::fromInt((a == std::numeric_limits<std::int64_t>::min() && b == -1) ? 0 : (a % b));
        case BinaryOp::Lt: return Value::fromBool(a < b);
        case BinaryOp::Le: return Value::fromBool(a <= b);
        case BinaryOp::Gt: return Value::fromBool(a > b);
        case BinaryOp::Ge: return Value::fromBool(a >= b);
        case BinaryOp::Eq: case BinaryOp::Ne: case BinaryOp::And: case BinaryOp::Or: break;
    }
    return Value::none();
}

Value Interpreter::evalCall(const CallExpr& expr) {
    if (expr.callee->kind != ExprKind::Identifier) return fail(expr.line, expr.column, "callee must be a function identifier");
    const std::string_view name = static_cast<const IdentExpr&>(*expr.callee).name;
    if (name == "out") {
        if (expr.args.size() != 1) return fail(expr.line, expr.column, "out() expects 1 argument");
        const Value val = evalExpr(*expr.args[0]);
        if (hasError_) return Value::none();
        if (val.isNone()) return fail(expr.line, expr.column, "out() cannot print none");
        val.print(std::cout); std::cout << '\n'; return Value::none();
    }
    const auto it = functions_.find(name);
    if (it == functions_.end()) return fail(expr.line, expr.column, "undefined function '" + std::string(name) + "'");
    const FuncDeclStmt* fn = it->second;
    if (expr.args.size() != fn->params.size()) return fail(expr.line, expr.column, "argument count mismatch calling '" + std::string(name) + "'");
    std::vector<Value> argVals; argVals.reserve(expr.args.size());
    for (std::size_t i = 0; i < expr.args.size(); ++i) {
        Value arg = evalExpr(*expr.args[i]);
        if (hasError_) return Value::none();
        if (!matchesType(fn->params[i].type, arg)) return fail(expr.line, expr.column, std::string("argument type mismatch: expected ") + typeKindName(fn->params[i].type));
        argVals.push_back(std::move(arg));
    }
    if (frames_.size() >= kMaxCallDepth) return fail(expr.line, expr.column, "maximum call depth exceeded");
    auto& local = frames_.emplace_back().emplace_back();
    for (std::size_t i = 0; i < fn->params.size(); ++i) local[fn->params[i].name] = std::move(argVals[i]);
    execBlock(fn->body);
    frames_.pop_back();
    if (!returning_) return Value::none();
    returning_ = false;
    Value res = std::move(returnValue_); returnValue_ = Value::none();
    return res;
}

Value Interpreter::evalMemberCall(const MemberCallExpr& expr) {
    if (expr.method != "contains" && expr.method != "strip") return fail(expr.line, expr.column, "unknown method '" + std::string(expr.method) + "'");
    if (expr.args.size() != 1) return fail(expr.line, expr.column, "method '" + std::string(expr.method) + "' expects 1 argument");
    const Value arg = evalExpr(*expr.args[0]);
    if (hasError_) return Value::none();
    if (!arg.isStr()) return fail(expr.line, expr.column, "string method argument must be str");
    Value temp; Value* target = nullptr;
    if (expr.object->kind == ExprKind::Identifier) {
        const auto& id = static_cast<const IdentExpr&>(*expr.object);
        target = findVar(id.name);
        if (!target) return fail(expr.line, expr.column, "undefined variable '" + std::string(id.name) + "'");
    } else {
        temp = evalExpr(*expr.object); if (hasError_) return Value::none(); target = &temp;
    }
    if (!target->isStr()) return fail(expr.line, expr.column, "method '" + std::string(expr.method) + "' receiver must be str");
    if (expr.method == "contains") return Value::fromBool(target->asStr().find(arg.asStr()) != std::string::npos);
    stripOccurrences(target->asStr(), arg.asStr());
    return Value::fromStr(target->asStr());
}

} // namespace dx

```
---

## File: `./src/Interpreter.h`

```cpp
#pragma once

#include "Ast.h"
#include "Value.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dx {

class Interpreter {
public:
    Interpreter() { frames_.emplace_back().emplace_back(); }

    bool execute(const Program& program) { execBlock(program.statements); return !hasError_; }

    bool hasError() const noexcept { return hasError_; }
    const std::string& error() const noexcept { return error_; }

private:
    using Scope = std::unordered_map<std::string_view, Value>;

    void execBlock(const std::vector<StmtPtr>& stmts);
    void execScopedBlock(const std::vector<StmtPtr>& stmts) { frames_.back().emplace_back(); execBlock(stmts); frames_.back().pop_back(); }
    void execStmt(const Stmt& stmt);
    void execAssign(const AssignStmt& stmt);
    void execLoopRepeat(const LoopRepeatStmt& stmt);
    void execLoopRange(const LoopRangeStmt& stmt);
    void execIf(const IfStmt& stmt);
    void execReturn(const ReturnStmt& stmt);

    Value evalExpr(const Expr& expr);
    Value evalUnary(const UnaryExpr& expr);
    Value evalBinary(const BinaryExpr& expr);
    Value evalCall(const CallExpr& expr);
    Value evalMemberCall(const MemberCallExpr& expr);

    Value* findVar(std::string_view name) noexcept;
    Value fail(std::size_t line, std::size_t col, const std::string& message);

    static std::string unescapeString(std::string_view raw);

    std::vector<std::vector<Scope>> frames_;
    std::unordered_map<std::string_view, const FuncDeclStmt*> functions_;
    bool returning_ = false;
    Value returnValue_;
    bool hasError_ = false;
    std::string error_;
};

} // namespace dx

```
---

## File: `./src/Lexer.cpp`

```cpp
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
    if (lexeme == "util")   return TokenType::KwUtil;
    if (lexeme == "str")    return TokenType::KwStr;
    if (lexeme == "int")    return TokenType::KwInt;
    if (lexeme == "loop")   return TokenType::KwLoop;
    if (lexeme == "to")     return TokenType::KwTo;
    if (lexeme == "func")   return TokenType::KwFunc;
    if (lexeme == "if")     return TokenType::KwIf;
    if (lexeme == "else")   return TokenType::KwElse;
    if (lexeme == "return") return TokenType::KwReturn;
    return TokenType::Identifier;
}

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

```
---

## File: `./src/Parser.cpp`

```cpp
#include "Parser.h"

#include <utility>

namespace dx {

namespace {
constexpr struct BinOp { TokenType tok; BinaryOp op; int prec; } kBinOps[] = {
    {TokenType::PipePipe, BinaryOp::Or, 1}, {TokenType::AmpAmp, BinaryOp::And, 2},
    {TokenType::EqualEqual, BinaryOp::Eq, 3}, {TokenType::BangEqual, BinaryOp::Ne, 3},
    {TokenType::Less, BinaryOp::Lt, 4}, {TokenType::LessEqual, BinaryOp::Le, 4},
    {TokenType::Greater, BinaryOp::Gt, 4}, {TokenType::GreaterEqual, BinaryOp::Ge, 4},
    {TokenType::Plus, BinaryOp::Add, 5}, {TokenType::Minus, BinaryOp::Sub, 5},
    {TokenType::Star, BinaryOp::Mul, 6}, {TokenType::Slash, BinaryOp::Div, 6}, {TokenType::Percent, BinaryOp::Mod, 6}
};
} // namespace

Parser::Parser(Lexer& lexer) : lexer_(lexer) {
    current_ = lexer_.nextToken();
    if (current_.type == TokenType::Invalid) currentLexErr_ = lexer_.lastError();
    next_ = lexer_.nextToken();
    if (next_.type == TokenType::Invalid) nextLexErr_ = lexer_.lastError();
}

Token Parser::advance() {
    Token prev = current_;
    current_ = next_;
    currentLexErr_ = std::move(nextLexErr_);
    nextLexErr_.clear();
    if (current_.type != TokenType::EndOfFile) {
        next_ = lexer_.nextToken();
        if (next_.type == TokenType::Invalid) nextLexErr_ = lexer_.lastError();
    }
    return prev;
}

void Parser::setError(const Token& tok, const std::string& message) {
    if (hasError_) return;
    hasError_ = true;
    error_ = (tok.type == TokenType::Invalid && !currentLexErr_.empty()) ? currentLexErr_
        : std::to_string(tok.line) + ":" + std::to_string(tok.column) + ": " + message;
}

Token Parser::expect(TokenType type, const char* expectedDesc) {
    if (check(type)) return advance();
    setError(current_, std::string("expected ") + expectedDesc + ", found " + tokenTypeName(current_.type));
    return current_;
}

Program Parser::parseProgram() {
    Program prog;
    while (!hasError_ && !check(TokenType::EndOfFile))
        if (StmtPtr stmt = parseStatement()) prog.statements.push_back(std::move(stmt));
    return prog;
}

StmtPtr Parser::parseStatement() {
    if (check(TokenType::Invalid)) { setError(current_, "invalid token"); return nullptr; }
    if (check(TokenType::KwUtil)) return parseImport();
    if (check(TokenType::KwStr) || check(TokenType::KwInt)) return parseVarDecl();
    if (check(TokenType::KwLoop)) return parseLoop();
    if (check(TokenType::KwFunc)) return parseFuncDecl();
    if (check(TokenType::KwIf)) return parseIf();
    if (check(TokenType::KwReturn)) return parseReturn();
    if (check(TokenType::Identifier) && checkNext(TokenType::Equal)) return parseAssign();
    return parseExprStmt();
}

StmtPtr Parser::parseImport() {
    const Token kw = expect(TokenType::KwUtil, "'util'");
    expect(TokenType::LBracket, "'['");
    std::vector<std::string_view> modules;
    while (!hasError_ && !check(TokenType::RBracket) && !check(TokenType::EndOfFile)) {
        const Token mod = expect(TokenType::Identifier, "module identifier");
        if (!hasError_) modules.push_back(mod.lexeme);
    }
    expect(TokenType::RBracket, "']'");
    return hasError_ ? nullptr : std::make_unique<ImportStmt>(std::move(modules), kw.line, kw.column);
}

bool Parser::parseType(TypeKind& outType) {
    if (match(TokenType::KwStr)) { outType = TypeKind::Str; return true; }
    if (match(TokenType::KwInt)) { outType = TypeKind::Int; return true; }
    setError(current_, "expected type ('str' or 'int')");
    return false;
}

StmtPtr Parser::parseVarDecl() {
    const Token start = current_;
    TypeKind type = TypeKind::Str;
    if (!parseType(type)) return nullptr;
    const Token name = expect(TokenType::Identifier, "variable name");
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<VarDeclStmt>(type, name.lexeme, start.line, start.column);
}

StmtPtr Parser::parseAssign() {
    const Token name = expect(TokenType::Identifier, "identifier");
    expect(TokenType::Equal, "'='");
    ExprPtr val = parseExpr();
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<AssignStmt>(name.lexeme, std::move(val), name.line, name.column);
}

StmtPtr Parser::parseLoop() {
    const Token kw = expect(TokenType::KwLoop, "'loop'");
    if (check(TokenType::Identifier) && checkNext(TokenType::Colon)) {
        const Token var = advance(); advance();
        ExprPtr start = parseExpr();
        expect(TokenType::KwTo, "'to'");
        ExprPtr end = parseExpr();
        std::vector<StmtPtr> body = parseBlock();
        return hasError_ ? nullptr : std::make_unique<LoopRangeStmt>(var.lexeme, std::move(start), std::move(end), std::move(body), kw.line, kw.column);
    }
    ExprPtr count = parseExpr();
    std::vector<StmtPtr> body = parseBlock();
    return hasError_ ? nullptr : std::make_unique<LoopRepeatStmt>(std::move(count), std::move(body), kw.line, kw.column);
}

StmtPtr Parser::parseFuncDecl() {
    const Token kw = expect(TokenType::KwFunc, "'func'");
    const Token name = expect(TokenType::Identifier, "function name");
    expect(TokenType::LParen, "'('");
    std::vector<Param> params = parseParamList();
    expect(TokenType::RParen, "')'");
    std::vector<StmtPtr> body = parseBlock();
    return hasError_ ? nullptr : std::make_unique<FuncDeclStmt>(name.lexeme, std::move(params), std::move(body), kw.line, kw.column);
}

StmtPtr Parser::parseIf() {
    const Token kw = expect(TokenType::KwIf, "'if'");
    expect(TokenType::LParen, "'('");
    ExprPtr cond = parseExpr();
    expect(TokenType::RParen, "')'");
    std::vector<StmtPtr> thenBranch = parseBlock(), elseBranch;
    bool hasElse = false;
    if (!hasError_ && match(TokenType::KwElse)) {
        hasElse = true;
        if (check(TokenType::LBracket)) elseBranch = parseBlock();
        else if (StmtPtr single = parseStatement()) elseBranch.push_back(std::move(single));
    }
    return hasError_ ? nullptr : std::make_unique<IfStmt>(std::move(cond), std::move(thenBranch), std::move(elseBranch), hasElse, kw.line, kw.column);
}

StmtPtr Parser::parseReturn() {
    const Token kw = expect(TokenType::KwReturn, "'return'");
    ExprPtr val = parseExpr();
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<ReturnStmt>(std::move(val), kw.line, kw.column);
}

StmtPtr Parser::parseExprStmt() {
    const Token start = current_;
    ExprPtr expr = parseExpr();
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<ExprStmt>(std::move(expr), start.line, start.column);
}

std::vector<StmtPtr> Parser::parseBlock() {
    std::vector<StmtPtr> stmts;
    expect(TokenType::LBracket, "'['");
    while (!hasError_ && !check(TokenType::RBracket) && !check(TokenType::EndOfFile))
        if (StmtPtr stmt = parseStatement()) stmts.push_back(std::move(stmt));
    expect(TokenType::RBracket, "']'");
    return stmts;
}

std::vector<Param> Parser::parseParamList() {
    std::vector<Param> params;
    if (hasError_ || check(TokenType::RParen)) return params;
    do {
        const Token start = current_;
        TypeKind type = TypeKind::Str;
        if (!parseType(type)) break;
        const Token name = expect(TokenType::Identifier, "parameter name");
        if (!hasError_) params.push_back(Param{type, name.lexeme, start.line, start.column});
    } while (!hasError_ && match(TokenType::Comma));
    return params;
}

std::vector<ExprPtr> Parser::parseArgList() {
    std::vector<ExprPtr> args;
    if (hasError_ || check(TokenType::RParen)) return args;
    do if (ExprPtr arg = parseExpr()) args.push_back(std::move(arg));
    while (!hasError_ && match(TokenType::Comma));
    return args;
}

ExprPtr Parser::parseBinary(int minPrec) {
    ExprPtr lhs = parseUnary();
    while (!hasError_ && lhs) {
        BinaryOp op = BinaryOp::Add; int prec = 0;
        for (const auto& e : kBinOps) { if (e.tok == current_.type) { op = e.op; prec = e.prec; break; } }
        if (prec < minPrec) break;
        const Token opTok = advance();
        ExprPtr rhs = parseBinary(prec + 1);
        if (hasError_ || !rhs) return nullptr;
        lhs = std::make_unique<BinaryExpr>(op, std::move(lhs), std::move(rhs), opTok.line, opTok.column);
    }
    return lhs;
}

ExprPtr Parser::parseUnary() {
    if (check(TokenType::Bang) || check(TokenType::Minus)) {
        const Token opTok = advance();
        const UnaryOp op = (opTok.type == TokenType::Bang) ? UnaryOp::Not : UnaryOp::Neg;
        ExprPtr operand = parseUnary();
        return hasError_ ? nullptr : std::make_unique<UnaryExpr>(op, std::move(operand), opTok.line, opTok.column);
    }
    return parsePostfix();
}

ExprPtr Parser::parsePostfix() {
    ExprPtr expr = parsePrimary();
    while (!hasError_ && expr) {
        const std::size_t l = expr->line, c = expr->column;
        if (match(TokenType::Dot)) {
            const Token method = expect(TokenType::Identifier, "member name");
            expect(TokenType::LParen, "'('");
            std::vector<ExprPtr> args = parseArgList();
            expect(TokenType::RParen, "')'");
            if (hasError_) return nullptr;
            expr = std::make_unique<MemberCallExpr>(std::move(expr), method.lexeme, std::move(args), l, c);
        } else if (match(TokenType::LParen)) {
            std::vector<ExprPtr> args = parseArgList();
            expect(TokenType::RParen, "')'");
            if (hasError_) return nullptr;
            expr = std::make_unique<CallExpr>(std::move(expr), std::move(args), l, c);
        } else break;
    }
    return expr;
}

ExprPtr Parser::parsePrimary() {
    const Token tok = current_;
    if (tok.type == TokenType::IntLiteral) { advance(); return std::make_unique<IntExpr>(tok.lexeme, tok.line, tok.column); }
    if (tok.type == TokenType::StringLiteral) { advance(); return std::make_unique<StringExpr>(tok.lexeme, tok.line, tok.column); }
    if (tok.type == TokenType::Identifier) { advance(); return std::make_unique<IdentExpr>(tok.lexeme, tok.line, tok.column); }
    if (tok.type == TokenType::LParen) {
        advance();
        ExprPtr inner = parseExpr();
        if (!hasError_) expect(TokenType::RParen, "')'");
        return hasError_ ? nullptr : std::move(inner);
    }
    setError(tok, std::string("expected expression, found ") + tokenTypeName(tok.type));
    return nullptr;
}

} // namespace dx

```
---

## File: `./src/main.cpp`

```cpp
#include "Interpreter.h"
#include "Parser.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: dxc <file.dx>\n";
        return 1;
    }

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) {
        std::cerr << "Error: could not open file '" << argv[1] << "'\n";
        return 1;
    }

    const std::string source(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    if (file.bad()) {
        std::cerr << "Error: failed while reading file '" << argv[1] << "'\n";
        return 1;
    }

    dx::Lexer lexer(source);
    dx::Parser parser(lexer);
    const dx::Program program = parser.parseProgram();
    if (parser.hasError()) {
        std::cerr << "Parse error: " << parser.error() << '\n';
        return 1;
    }

    dx::Interpreter interpreter;
    if (!interpreter.execute(program)) {
        std::cerr << "Runtime error: " << interpreter.error() << '\n';
        return 1;
    }

    return 0;
}

```
---
