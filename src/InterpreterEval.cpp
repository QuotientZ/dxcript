#include "Interpreter.h"

#include <charconv>
#include <cstdint>
#include <limits>
#include <string>

namespace dx {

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

} // namespace dx
