#include "Interpreter.h"

#include <charconv>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <utility>

namespace dx {

namespace {
constexpr std::size_t kMaxCallDepth = 1024;

void stripOccurrences(std::string& target, const std::string& needle) {
    if (needle.empty()) return;
    for (std::size_t pos = 0; (pos = target.find(needle, pos)) != std::string::npos;) {
        target.erase(pos, needle.size());
    }
}

bool parseIntString(std::string_view text, std::int64_t& out) noexcept {
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t' || text.front() == '\r' || text.front() == '\n')) {
        text.remove_prefix(1);
    }
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r' || text.back() == '\n')) {
        text.remove_suffix(1);
    }
    if (text.empty()) return false;
    if (text.front() == '+') {
        text.remove_prefix(1);
        if (text.empty() || text.front() < '0' || text.front() > '9') return false;
    }
    const char* end = text.data() + text.size();
    const auto res = std::from_chars(text.data(), end, out);
    return res.ec == std::errc{} && res.ptr == end;
}
} // namespace

Value Interpreter::evalExpr(const Expr& expr) {
    switch (expr.kind) {
        case ExprKind::IntLiteral: {
            const auto& e = static_cast<const IntExpr&>(expr);
            std::int64_t num = 0;
            const char* end = e.value.data() + e.value.size();
            const auto res = std::from_chars(e.value.data(), end, num);
            return (res.ec == std::errc{} && res.ptr == end)
                ? Value::fromInt(num)
                : fail(e.line, e.column, "invalid integer literal '" + std::string(e.value) + "'");
        }
        case ExprKind::StringLiteral:
            return Value::fromStr(unescapeString(static_cast<const StringExpr&>(expr).value));
        case ExprKind::BoolLiteral:
            return Value::fromBool(static_cast<const BoolExpr&>(expr).value);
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
        return val.isBool()
            ? Value::fromBool(!val.asBool())
            : fail(expr.line, expr.column, std::string("unary '!' requires bool, got ") + val.typeName());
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
        const bool eq = lhs.isInt() ? (lhs.asInt() == rhs.asInt())
            : lhs.isStr() ? (lhs.asStr() == rhs.asStr())
            : (lhs.asBool() == rhs.asBool());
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

bool Interpreter::evalBuiltin(std::string_view name, const CallExpr& expr, Value& out) {
    if (name == "out") {
        if (expr.args.size() != 1) { out = fail(expr.line, expr.column, "out() expects 1 argument"); return true; }
        const Value val = evalExpr(*expr.args[0]);
        if (hasError_) { out = Value::none(); return true; }
        if (val.isNone()) { out = fail(expr.line, expr.column, "out() cannot print none"); return true; }
        val.print(std::cout);
        std::cout << '\n';
        out = Value::none();
        return true;
    }
    if (name == "str") {
        if (expr.args.size() != 1) { out = fail(expr.line, expr.column, "str() expects 1 argument"); return true; }
        const Value val = evalExpr(*expr.args[0]);
        if (hasError_) { out = Value::none(); return true; }
        if (val.isStr()) { out = val; return true; }
        if (val.isInt()) { out = Value::fromStr(std::to_string(val.asInt())); return true; }
        if (val.isBool()) { out = Value::fromStr(val.asBool() ? "true" : "false"); return true; }
        out = fail(expr.line, expr.column, "str() cannot convert none");
        return true;
    }
    if (name == "int") {
        if (expr.args.size() != 1) { out = fail(expr.line, expr.column, "int() expects 1 argument"); return true; }
        const Value val = evalExpr(*expr.args[0]);
        if (hasError_) { out = Value::none(); return true; }
        if (val.isInt()) { out = val; return true; }
        if (val.isStr()) {
            std::int64_t parsed = 0;
            if (!parseIntString(val.asStr(), parsed)) {
                out = fail(expr.line, expr.column, "int() invalid integer string '" + val.asStr() + "'");
                return true;
            }
            out = Value::fromInt(parsed);
            return true;
        }
        out = fail(expr.line, expr.column, std::string("int() expects str or int, got ") + val.typeName());
        return true;
    }
    return false;
}

Value Interpreter::evalCall(const CallExpr& expr) {
    if (expr.callee->kind != ExprKind::Identifier) return fail(expr.line, expr.column, "callee must be a function identifier");
    const std::string_view name = static_cast<const IdentExpr&>(*expr.callee).name;
    Value builtinOut;
    if (evalBuiltin(name, expr, builtinOut)) return builtinOut;

    const auto it = functions_.find(name);
    if (it == functions_.end()) return fail(expr.line, expr.column, "undefined function '" + std::string(name) + "'");
    const FuncDeclStmt* fn = it->second;
    if (expr.args.size() != fn->params.size()) return fail(expr.line, expr.column, "argument count mismatch calling '" + std::string(name) + "'");
    std::vector<Value> argVals;
    argVals.reserve(expr.args.size());
    for (std::size_t i = 0; i < expr.args.size(); ++i) {
        Value arg = evalExpr(*expr.args[i]);
        if (hasError_) return Value::none();
        if (!matchesType(fn->params[i].type, arg)) {
            return fail(expr.line, expr.column, std::string("argument type mismatch: expected ") + typeKindName(fn->params[i].type));
        }
        argVals.push_back(std::move(arg));
    }
    if (frames_.size() >= kMaxCallDepth) return fail(expr.line, expr.column, "maximum call depth exceeded");
    auto& local = frames_.emplace_back().emplace_back();
    for (std::size_t i = 0; i < fn->params.size(); ++i) local[fn->params[i].name] = std::move(argVals[i]);
    const std::size_t savedLoopDepth = loopDepth_;
    loopDepth_ = 0;
    execBlock(fn->body);
    loopDepth_ = savedLoopDepth;
    frames_.pop_back();
    if (!returning_) return Value::none();
    returning_ = false;
    Value res = std::move(returnValue_);
    returnValue_ = Value::none();
    return res;
}

Value Interpreter::evalMemberCall(const MemberCallExpr& expr) {
    if (expr.method == "len") {
        if (!expr.args.empty()) return fail(expr.line, expr.column, "method 'len' expects 0 arguments");
        const Value target = evalExpr(*expr.object);
        if (hasError_) return Value::none();
        if (!target.isStr()) return fail(expr.line, expr.column, "method 'len' receiver must be str");
        return Value::fromInt(static_cast<std::int64_t>(target.asStr().size()));
    }
    if (expr.method != "contains" && expr.method != "strip") {
        return fail(expr.line, expr.column, "unknown method '" + std::string(expr.method) + "'");
    }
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
