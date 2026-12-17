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
            Value val = (v.type == TypeKind::Int) ? Value::fromInt(0) : Value::fromStr("");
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
    const Value target = evalExpr(*expr.object);
    if (hasError_) return Value::none();
    if (!target.isStr()) return fail(expr.line, expr.column, "method '" + std::string(expr.method) + "' receiver must be str");
    if (expr.method == "contains") return Value::fromBool(target.asStr().find(arg.asStr()) != std::string::npos);
    std::string out = target.asStr();
    stripOccurrences(out, arg.asStr());
    return Value::fromStr(std::move(out));
}


} // namespace dx
