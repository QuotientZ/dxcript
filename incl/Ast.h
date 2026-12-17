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
    Int,
    Bool
};

constexpr const char* typeKindName(TypeKind kind) noexcept {
    switch (kind) {
        case TypeKind::Str:  return "str";
        case TypeKind::Int:  return "int";
        case TypeKind::Bool: return "bool";
    }
    return "unknown";
}

enum class ExprKind : std::uint8_t {
    IntLiteral,
    StringLiteral,
    BoolLiteral,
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
    IntExpr(std::string_view v, std::size_t l, std::size_t c) noexcept : Expr(ExprKind::IntLiteral, l, c), value(v) {}
};

struct StringExpr final : Expr {
    std::string_view value;
    StringExpr(std::string_view v, std::size_t l, std::size_t c) noexcept : Expr(ExprKind::StringLiteral, l, c), value(v) {}
};

struct BoolExpr final : Expr {
    bool value;
    BoolExpr(bool v, std::size_t l, std::size_t c) noexcept : Expr(ExprKind::BoolLiteral, l, c), value(v) {}
};

struct IdentExpr final : Expr {
    std::string_view name;
    IdentExpr(std::string_view n, std::size_t l, std::size_t c) noexcept : Expr(ExprKind::Identifier, l, c), name(n) {}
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
    While,
    FuncDecl,
    If,
    Return,
    Break,
    Continue,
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
    ExprPtr initializer;

    VarDeclStmt(TypeKind t, std::string_view n, ExprPtr init, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::VarDecl, l, c), type(t), name(n), initializer(std::move(init)) {}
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

struct WhileStmt final : Stmt {
    ExprPtr condition;
    std::vector<StmtPtr> body;

    WhileStmt(ExprPtr cond, std::vector<StmtPtr> b, std::size_t l, std::size_t c) noexcept
        : Stmt(StmtKind::While, l, c), condition(std::move(cond)), body(std::move(b)) {}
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

struct BreakStmt final : Stmt {
    BreakStmt(std::size_t l, std::size_t c) noexcept : Stmt(StmtKind::Break, l, c) {}
};

struct ContinueStmt final : Stmt {
    ContinueStmt(std::size_t l, std::size_t c) noexcept : Stmt(StmtKind::Continue, l, c) {}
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
