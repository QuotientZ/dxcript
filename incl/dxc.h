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
    DX_TOK_KW_BOOL,
    DX_TOK_KW_TRUE,
    DX_TOK_KW_FALSE,
    DX_TOK_KW_LOOP,
    DX_TOK_KW_WHILE,
    DX_TOK_KW_TO,
    DX_TOK_KW_BREAK,
    DX_TOK_KW_CONTINUE,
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
    DX_TOK_COMMA,

    DX_TOK_PLUS,
    DX_TOK_MINUS,
    DX_TOK_STAR,
    DX_TOK_SLASH,
    DX_TOK_PERCENT,
    DX_TOK_BANG,
    DX_TOK_LESS,
    DX_TOK_GREATER,

    DX_TOK_EQUAL_EQUAL,
    DX_TOK_BANG_EQUAL,
    DX_TOK_LESS_EQUAL,
    DX_TOK_GREATER_EQUAL,
    DX_TOK_AMP_AMP,
    DX_TOK_PIPE_PIPE
} dx_token_type;


typedef struct dx_token {
    dx_token_type type;
    const char* lexeme;
    size_t length;
    size_t line;
    size_t column;
} dx_token;

typedef enum dx_value_type {
    DX_VAL_NONE = 0,
    DX_VAL_INT,
    DX_VAL_STR,
    DX_VAL_BOOL
} dx_value_type;

typedef struct dx_value {
    dx_value_type type;
    int64_t int_val;
    const char* str_val;
    int bool_val;
} dx_value;

typedef int (*dx_native_fn)(
    dx_context* ctx,
    int argc,
    const dx_value* argv,
    dx_value* out_result,
    void* user_data
);

dx_context* dx_create(void);
void dx_destroy(dx_context* ctx);

void dx_lex_begin(dx_context* ctx, const char* source, size_t length);
int dx_lex_next(dx_context* ctx, dx_token* out_token);
int dx_lex_has_error(const dx_context* ctx);
const char* dx_lex_error(const dx_context* ctx);
const char* dx_token_type_name(dx_token_type type);

dx_value dx_val_none(void);
dx_value dx_val_int(int64_t value);
dx_value dx_val_str(const char* value);
dx_value dx_val_bool(int value);

int dx_eval(dx_context* ctx, const char* source, size_t length);
int dx_run_file(dx_context* ctx, const char* path);
int dx_has_error(const dx_context* ctx);
const char* dx_error(const dx_context* ctx);
void dx_set_error(dx_context* ctx, const char* message);
void dx_reset(dx_context* ctx);
int dx_register_fn(dx_context* ctx, const char* name, dx_native_fn fn, void* user_data);

#ifdef __cplusplus
}
#endif
