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
