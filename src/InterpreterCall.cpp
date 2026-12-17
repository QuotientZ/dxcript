#include "Interpreter.h"

#include <cctype>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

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

void Interpreter::registerNative(std::string name, dx_native_fn fn, void* userData) {
    nativeFunctions_[std::move(name)] = NativeEntry{fn, userData};
}

bool Interpreter::evalBuiltin(std::string_view name, const CallExpr& expr, Value& out) {
    if (name == "out") {
        if (expr.args.empty()) { out = fail(expr.line, expr.column, "out() expects at least 1 argument"); return true; }
        std::vector<Value> vals;
        vals.reserve(expr.args.size());
        for (const auto& argExpr : expr.args) {
            Value val = evalExpr(*argExpr);
            if (hasError_) { out = Value::none(); return true; }
            if (val.isNone()) { out = fail(expr.line, expr.column, "out() cannot print none"); return true; }
            vals.push_back(std::move(val));
        }
        for (std::size_t i = 0; i < vals.size(); ++i) {
            if (i > 0) std::cout << ' ';
            vals[i].print(std::cout);
        }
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

Value Interpreter::evalNativeCall(std::string_view name, const NativeEntry& entry, const CallExpr& expr) {
    std::vector<Value> argVals;
    argVals.reserve(expr.args.size());
    for (const auto& argExpr : expr.args) {
        Value arg = evalExpr(*argExpr);
        if (hasError_) return Value::none();
        argVals.push_back(std::move(arg));
    }

    std::vector<dx_value> cArgs;
    cArgs.reserve(argVals.size());
    for (const Value& v : argVals) {
        dx_value cv{DX_VAL_NONE, 0, nullptr, 0};
        switch (v.kind()) {
            case ValueKind::None: cv.type = DX_VAL_NONE; break;
            case ValueKind::Int:  cv.type = DX_VAL_INT; cv.int_val = v.asInt(); break;
            case ValueKind::Str:  cv.type = DX_VAL_STR; cv.str_val = v.asStr().c_str(); break;
            case ValueKind::Bool: cv.type = DX_VAL_BOOL; cv.bool_val = v.asBool() ? 1 : 0; break;
        }
        cArgs.push_back(cv);
    }

    dx_value cResult{DX_VAL_NONE, 0, nullptr, 0};
    nativeError_.clear();
    const int rc = entry.fn(
        hostCtx_,
        static_cast<int>(cArgs.size()),
        cArgs.empty() ? nullptr : cArgs.data(),
        &cResult,
        entry.userData
    );
    if (rc != 0) {
        return fail(expr.line, expr.column, nativeError_.empty()
            ? ("native function '" + std::string(name) + "' failed")
            : nativeError_);
    }

    switch (cResult.type) {
        case DX_VAL_NONE: return Value::none();
        case DX_VAL_INT:  return Value::fromInt(cResult.int_val);
        case DX_VAL_STR:  return Value::fromStr(cResult.str_val ? std::string(cResult.str_val) : std::string());
        case DX_VAL_BOOL: return Value::fromBool(cResult.bool_val != 0);
    }
    return fail(expr.line, expr.column, "native function '" + std::string(name) + "' returned invalid value type");
}

Value Interpreter::evalCall(const CallExpr& expr) {
    if (expr.callee->kind != ExprKind::Identifier) return fail(expr.line, expr.column, "callee must be a function identifier");
    const std::string_view name = static_cast<const IdentExpr&>(*expr.callee).name;
    Value builtinOut;
    if (evalBuiltin(name, expr, builtinOut)) return builtinOut;

    if (!nativeFunctions_.empty()) {
        if (const auto nit = nativeFunctions_.find(std::string(name)); nit != nativeFunctions_.end()) {
            return evalNativeCall(name, nit->second, expr);
        }
    }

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
    if (expr.method == "len" || expr.method == "upper" || expr.method == "lower") {
        if (!expr.args.empty()) {
            return fail(expr.line, expr.column, "method '" + std::string(expr.method) + "' expects 0 arguments");
        }
        const Value target = evalExpr(*expr.object);
        if (hasError_) return Value::none();
        if (!target.isStr()) {
            return fail(expr.line, expr.column, "method '" + std::string(expr.method) + "' receiver must be str");
        }
        if (expr.method == "len") return Value::fromInt(static_cast<std::int64_t>(target.asStr().size()));
        std::string out = target.asStr();
        const bool toUpper = (expr.method == "upper");
        for (char& ch : out) {
            const unsigned char uch = static_cast<unsigned char>(ch);
            ch = static_cast<char>(toUpper ? std::toupper(uch) : std::tolower(uch));
        }
        return Value::fromStr(std::move(out));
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
