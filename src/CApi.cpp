#include "dxc.h"
#include "Interpreter.h"
#include "Lexer.h"

#include <filesystem>
#include <new>
#include <string>
#include <string_view>
#include <utility>

struct dx_context {
    dx::Lexer lexer;
    dx::Interpreter interpreter;
    std::string error;

    dx_context() {
        interpreter.setHostContext(this);
    }
};

extern "C" {

dx_context* dx_create(void) {
    return new (std::nothrow) dx_context();
}

void dx_destroy(dx_context* ctx) {
    delete ctx;
}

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

int dx_lex_has_error(const dx_context* ctx) {
    return (ctx && ctx->lexer.hasError()) ? 1 : 0;
}

const char* dx_lex_error(const dx_context* ctx) {
    return (ctx && ctx->lexer.hasError()) ? ctx->lexer.lastError().c_str() : "";
}

const char* dx_token_type_name(dx_token_type type) {
    return dx::tokenTypeName(static_cast<dx::TokenType>(type));
}

dx_value dx_val_none(void) {
    return dx_value{DX_VAL_NONE, 0, nullptr, 0};
}

dx_value dx_val_int(int64_t value) {
    return dx_value{DX_VAL_INT, value, nullptr, 0};
}

dx_value dx_val_str(const char* value) {
    return dx_value{DX_VAL_STR, 0, value, 0};
}

dx_value dx_val_bool(int value) {
    return dx_value{DX_VAL_BOOL, 0, nullptr, value ? 1 : 0};
}

int dx_eval(dx_context* ctx, const char* source, size_t length) {
    if (!ctx) return -1;
    if (!source && length > 0) {
        ctx->error = "null source passed to dx_eval";
        return -1;
    }
    ctx->error.clear();
    std::string src = (source && length > 0) ? std::string(source, length) : std::string();
    if (!ctx->interpreter.evalSource(std::move(src))) {
        ctx->error = ctx->interpreter.error();
        return 1;
    }
    return 0;
}

int dx_run_file(dx_context* ctx, const char* path) {
    if (!ctx) return -1;
    if (!path || !path[0]) {
        ctx->error = "invalid file path passed to dx_run_file";
        return -1;
    }
    ctx->error.clear();
    if (!ctx->interpreter.runFile(std::filesystem::path(path))) {
        ctx->error = ctx->interpreter.error();
        return 1;
    }
    return 0;
}

int dx_has_error(const dx_context* ctx) {
    return (ctx && !ctx->error.empty()) ? 1 : 0;
}

const char* dx_error(const dx_context* ctx) {
    return (ctx && !ctx->error.empty()) ? ctx->error.c_str() : "";
}

void dx_set_error(dx_context* ctx, const char* message) {
    if (!ctx) return;
    const char* msg = message ? message : "";
    ctx->error = msg;
    ctx->interpreter.setNativeError(msg);
}

void dx_reset(dx_context* ctx) {
    if (!ctx) return;
    ctx->lexer.reset({});
    ctx->interpreter.reset();
    ctx->error.clear();
}

int dx_register_fn(dx_context* ctx, const char* name, dx_native_fn fn, void* user_data) {
    if (!ctx) return -1;
    if (!name || !name[0] || !fn) {
        ctx->error = "invalid arguments to dx_register_fn";
        return -1;
    }
    ctx->interpreter.registerNative(std::string(name), fn, user_data);
    return 0;
}

} // extern "C"
