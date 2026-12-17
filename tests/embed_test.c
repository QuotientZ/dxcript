#include "dxc.h"

#include <stdio.h>
#include <string.h>

typedef struct HostState {
    int64_t offset;
    int call_count;
    char greet_buf[128];
} HostState;

static int host_add(
    dx_context* ctx,
    int argc,
    const dx_value* argv,
    dx_value* out_result,
    void* user_data
) {
    HostState* state = (HostState*)user_data;
    if (argc != 2 || argv[0].type != DX_VAL_INT || argv[1].type != DX_VAL_INT) {
        dx_set_error(ctx, "host_add expects 2 ints");
        return 1;
    }
    state->call_count += 1;
    *out_result = dx_val_int(argv[0].int_val + argv[1].int_val + state->offset);
    return 0;
}

static int host_greet(
    dx_context* ctx,
    int argc,
    const dx_value* argv,
    dx_value* out_result,
    void* user_data
) {
    HostState* state = (HostState*)user_data;
    if (argc != 1 || argv[0].type != DX_VAL_STR || !argv[0].str_val) {
        dx_set_error(ctx, "host_greet expects 1 str");
        return 1;
    }
    snprintf(state->greet_buf, sizeof(state->greet_buf), "Hello, %s!", argv[0].str_val);
    *out_result = dx_val_str(state->greet_buf);
    return 0;
}

static int fail(const char* msg, const dx_context* ctx) {
    fprintf(stderr, "FAIL: %s", msg);
    if (ctx && dx_has_error(ctx)) {
        fprintf(stderr, " (dx_error: %s)", dx_error(ctx));
    }
    fprintf(stderr, "\n");
    return 1;
}

int main(void) {
    dx_context* ctx = dx_create();
    if (!ctx) return fail("dx_create returned NULL", NULL);

    /* 1. Verify existing lexer C ABI remains intact */
    {
        const char* lex_src = "int x = 1;";
        dx_token tok;
        dx_lex_begin(ctx, lex_src, strlen(lex_src));
        if (dx_lex_next(ctx, &tok) != 1 || tok.type != DX_TOK_KW_INT ||
            strcmp(dx_token_type_name(tok.type), "KW_INT") != 0) {
            dx_destroy(ctx);
            return fail("lexer C ABI check failed", NULL);
        }
    }

    /* 2. Register native C callbacks and run multi-eval inline scripts */
    HostState state = {2, 0, ""};
    if (dx_register_fn(ctx, "host_add", host_add, &state) != 0 ||
        dx_register_fn(ctx, "host_greet", host_greet, &state) != 0) {
        int rc = fail("dx_register_fn failed", ctx);
        dx_destroy(ctx);
        return rc;
    }

    const char* script1 = "func compute(int x) [ return host_add(x, 10); ]";
    if (dx_eval(ctx, script1, strlen(script1)) != 0) {
        int rc = fail("dx_eval script1 failed", ctx);
        dx_destroy(ctx);
        return rc;
    }

    const char* script2 =
        "int r = compute(30);\n"
        "str msg = host_greet(\"DXcript\");\n"
        "out(\"embed:\", r, msg.upper());\n"
        "if (r != 42 || msg != \"Hello, DXcript!\") [\n"
        "    host_add(1);\n"
        "]\n";
    if (dx_eval(ctx, script2, strlen(script2)) != 0) {
        int rc = fail("dx_eval script2 failed", ctx);
        dx_destroy(ctx);
        return rc;
    }
    if (state.call_count != 1) {
        dx_destroy(ctx);
        return fail("unexpected host_add call_count", NULL);
    }

    /* 3. Verify native error propagation */
    const char* bad_call = "host_add(1);";
    if (dx_eval(ctx, bad_call, strlen(bad_call)) == 0 || !dx_has_error(ctx) ||
        strstr(dx_error(ctx), "host_add expects 2 ints") == NULL) {
        dx_destroy(ctx);
        return fail("expected native error propagation", NULL);
    }

    /* 4. Verify dx_reset clears state and error cleanly */
    dx_reset(ctx);
    if (dx_has_error(ctx)) {
        dx_destroy(ctx);
        return fail("dx_reset did not clear error", NULL);
    }
    const char* after_reset_missing = "compute(1);";
    if (dx_eval(ctx, after_reset_missing, strlen(after_reset_missing)) == 0) {
        dx_destroy(ctx);
        return fail("compute() should not exist after dx_reset", NULL);
    }
    const char* after_reset_ok = "int ok = 1; out(\"reset ok:\", ok);";
    if (dx_eval(ctx, after_reset_ok, strlen(after_reset_ok)) != 0) {
        int rc = fail("fresh eval after dx_reset failed", ctx);
        dx_destroy(ctx);
        return rc;
    }

    dx_destroy(ctx);
    printf("dxc_embed_test: ALL PASSED\n");
    return 0;
}
