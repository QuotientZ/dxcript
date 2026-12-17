#include "Interpreter.h"

#include <cstdint>
#include <string>
#include <utility>

namespace dx {

bool Interpreter::matchesType(TypeKind expected, const Value& val) noexcept {
    switch (expected) {
        case TypeKind::Str:  return val.isStr();
        case TypeKind::Int:  return val.isInt();
        case TypeKind::Bool: return val.isBool();
    }
    return false;
}

Value Interpreter::fail(std::size_t line, std::size_t col, const std::string& message) {
    if (!hasError_) {
        hasError_ = true;
        error_ = std::to_string(line) + ":" + std::to_string(col) + ": " + message;
    }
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
        if (raw[i] == '\\' && i + 1 < raw.size()) {
            const char next = raw[++i];
            out.push_back(next == 'n' ? '\n' : next);
        } else {
            out.push_back(raw[i]);
        }
    }
    return out;
}

void Interpreter::execBlock(const std::vector<StmtPtr>& stmts) {
    for (const auto& stmt : stmts) {
        execStmt(*stmt);
        if (hasError_ || returning_ || breaking_ || continuing_) break;
    }
}

void Interpreter::execStmt(const Stmt& stmt) {
    switch (stmt.kind) {
        case StmtKind::Import: execImport(static_cast<const ImportStmt&>(stmt)); break;
        case StmtKind::VarDecl: {
            const auto& v = static_cast<const VarDeclStmt&>(stmt);
            Value val;
            switch (v.type) {
                case TypeKind::Int:  val = Value::fromInt(0); break;
                case TypeKind::Str:  val = Value::fromStr(""); break;
                case TypeKind::Bool: val = Value::fromBool(false); break;
            }
            if (v.initializer) {
                val = evalExpr(*v.initializer);
                if (hasError_) break;
                if (!matchesType(v.type, val)) {
                    fail(v.line, v.column, std::string("type mismatch initializing ") + typeKindName(v.type) + " with " + val.typeName());
                    break;
                }
            }
            frames_.back().back()[v.name] = std::move(val);
            break;
        }
        case StmtKind::Assign: execAssign(static_cast<const AssignStmt&>(stmt)); break;
        case StmtKind::LoopRepeat: execLoopRepeat(static_cast<const LoopRepeatStmt&>(stmt)); break;
        case StmtKind::LoopRange: execLoopRange(static_cast<const LoopRangeStmt&>(stmt)); break;
        case StmtKind::While: execWhile(static_cast<const WhileStmt&>(stmt)); break;
        case StmtKind::FuncDecl: {
            const auto& fn = static_cast<const FuncDeclStmt&>(stmt);
            functions_[fn.name] = &fn;
            break;
        }
        case StmtKind::If: execIf(static_cast<const IfStmt&>(stmt)); break;
        case StmtKind::Return: execReturn(static_cast<const ReturnStmt&>(stmt)); break;
        case StmtKind::Break: execBreak(static_cast<const BreakStmt&>(stmt)); break;
        case StmtKind::Continue: execContinue(static_cast<const ContinueStmt&>(stmt)); break;
        case StmtKind::Expr: (void)evalExpr(*static_cast<const ExprStmt&>(stmt).expr); break;
    }
}

void Interpreter::execAssign(const AssignStmt& stmt) {
    Value val = evalExpr(*stmt.value);
    if (hasError_) return;
    Value* slot = findVar(stmt.name);
    if (!slot) {
        fail(stmt.line, stmt.column, "undefined variable '" + std::string(stmt.name) + "'");
        return;
    }
    if (slot->kind() != val.kind()) {
        fail(stmt.line, stmt.column, std::string("type mismatch assigning ") + val.typeName() + " to " + slot->typeName());
        return;
    }
    *slot = std::move(val);
}

void Interpreter::execLoopRepeat(const LoopRepeatStmt& stmt) {
    const Value countVal = evalExpr(*stmt.count);
    if (hasError_) return;
    if (!countVal.isInt()) {
        fail(stmt.line, stmt.column, "loop count must be an int");
        return;
    }
    ++loopDepth_;
    for (std::int64_t i = 0; i < countVal.asInt(); ++i) {
        execScopedBlock(stmt.body);
        if (continuing_) continuing_ = false;
        if (breaking_) {
            breaking_ = false;
            break;
        }
        if (hasError_ || returning_) break;
    }
    --loopDepth_;
}

void Interpreter::execLoopRange(const LoopRangeStmt& stmt) {
    const Value startVal = evalExpr(*stmt.start);
    if (hasError_) return;
    const Value endVal = evalExpr(*stmt.end);
    if (hasError_) return;
    if (!startVal.isInt() || !endVal.isInt()) {
        fail(stmt.line, stmt.column, "loop range bounds must be int");
        return;
    }
    const std::int64_t start = startVal.asInt();
    const std::int64_t end = endVal.asInt();
    const std::int64_t step = (start <= end) ? 1 : -1;
    frames_.back().emplace_back();
    ++loopDepth_;
    for (std::int64_t i = start; ; i += step) {
        frames_.back().back()[stmt.varName] = Value::fromInt(i);
        execBlock(stmt.body);
        if (continuing_) continuing_ = false;
        if (breaking_) {
            breaking_ = false;
            break;
        }
        if (hasError_ || returning_ || i == end) break;
    }
    --loopDepth_;
    frames_.back().pop_back();
}

void Interpreter::execWhile(const WhileStmt& stmt) {
    ++loopDepth_;
    while (true) {
        const Value cond = evalExpr(*stmt.condition);
        if (hasError_) break;
        if (!cond.isBool()) {
            fail(stmt.line, stmt.column, "while condition must evaluate to bool");
            break;
        }
        if (!cond.asBool()) break;
        execScopedBlock(stmt.body);
        if (continuing_) continuing_ = false;
        if (breaking_) {
            breaking_ = false;
            break;
        }
        if (hasError_ || returning_) break;
    }
    --loopDepth_;
}

void Interpreter::execIf(const IfStmt& stmt) {
    const Value cond = evalExpr(*stmt.condition);
    if (hasError_) return;
    if (!cond.isBool()) {
        fail(stmt.line, stmt.column, "if condition must evaluate to bool");
        return;
    }
    if (cond.asBool()) execScopedBlock(stmt.thenBranch);
    else if (stmt.hasElse) execScopedBlock(stmt.elseBranch);
}

void Interpreter::execReturn(const ReturnStmt& stmt) {
    if (frames_.size() <= 1) {
        fail(stmt.line, stmt.column, "'return' outside of function");
        return;
    }
    if (!stmt.value) {
        returnValue_ = Value::none();
        returning_ = true;
        return;
    }
    Value val = evalExpr(*stmt.value);
    if (hasError_) return;
    returnValue_ = std::move(val);
    returning_ = true;
}

void Interpreter::execBreak(const BreakStmt& stmt) {
    if (loopDepth_ == 0) {
        fail(stmt.line, stmt.column, "'break' outside of loop");
        return;
    }
    breaking_ = true;
}

void Interpreter::execContinue(const ContinueStmt& stmt) {
    if (loopDepth_ == 0) {
        fail(stmt.line, stmt.column, "'continue' outside of loop");
        return;
    }
    continuing_ = true;
}

} // namespace dx
