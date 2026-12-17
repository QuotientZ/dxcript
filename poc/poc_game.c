#include "dxc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define GRID_W 12
#define GRID_H 8

static char grid[GRID_H][GRID_W];
static char input_buf[128];

static int host_clear(dx_context* ctx, int argc, const dx_value* argv, dx_value* out, void* ud) {
    (void)ctx; (void)argc; (void)argv; (void)ud;
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            grid[y][x] = (x == 0 || y == 0 || x == GRID_W - 1 || y == GRID_H - 1) ? '#' : '.';
        }
    }
    *out = dx_val_none();
    return 0;
}

static int host_set_cell(dx_context* ctx, int argc, const dx_value* argv, dx_value* out, void* ud) {
    (void)ud;
    if (argc != 3 || argv[0].type != DX_VAL_INT || argv[1].type != DX_VAL_INT || argv[2].type != DX_VAL_STR) {
        dx_set_error(ctx, "host_set_cell expects (int x, int y, str ch)");
        return 1;
    }
    int x = (int)argv[0].int_val;
    int y = (int)argv[1].int_val;
    if (x >= 0 && x < GRID_W && y >= 0 && y < GRID_H && argv[2].str_val && argv[2].str_val[0] != '\0') {
        grid[y][x] = argv[2].str_val[0];
    }
    *out = dx_val_none();
    return 0;
}

static int host_draw(dx_context* ctx, int argc, const dx_value* argv, dx_value* out, void* ud) {
    (void)ctx; (void)argc; (void)argv; (void)ud;
    printf("\n");
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            putchar(grid[y][x]);
            putchar(' ');
        }
        putchar('\n');
    }
    *out = dx_val_none();
    return 0;
}

static int host_rand(dx_context* ctx, int argc, const dx_value* argv, dx_value* out, void* ud) {
    (void)ud;
    if (argc != 2 || argv[0].type != DX_VAL_INT || argv[1].type != DX_VAL_INT) {
        dx_set_error(ctx, "host_rand expects (int min, int max)");
        return 1;
    }
    int lo = (int)argv[0].int_val;
    int hi = (int)argv[1].int_val;
    if (hi < lo) hi = lo;
    *out = dx_val_int(lo + (rand() % (hi - lo + 1)));
    return 0;
}

static int host_input(dx_context* ctx, int argc, const dx_value* argv, dx_value* out, void* ud) {
    (void)ctx; (void)argc; (void)argv; (void)ud;
    if (!fgets(input_buf, sizeof(input_buf), stdin)) {
        input_buf[0] = '\0';
    }
    size_t n = strlen(input_buf);
    while (n > 0 && (input_buf[n - 1] == '\n' || input_buf[n - 1] == '\r')) {
        input_buf[--n] = '\0';
    }
    *out = dx_val_str(input_buf);
    return 0;
}

int main(int argc, char** argv) {
    srand((unsigned int)time(NULL));
    const char* script = (argc > 1) ? argv[1] : "poc/main.dx";

    dx_context* ctx = dx_create();
    dx_register_fn(ctx, "host_clear", host_clear, NULL);
    dx_register_fn(ctx, "host_set_cell", host_set_cell, NULL);
    dx_register_fn(ctx, "host_draw", host_draw, NULL);
    dx_register_fn(ctx, "host_rand", host_rand, NULL);
    dx_register_fn(ctx, "host_input", host_input, NULL);

    if (dx_run_file(ctx, script) != 0) {
        fprintf(stderr, "DXcript error: %s\n", dx_error(ctx));
        dx_destroy(ctx);
        return 1;
    }

    dx_destroy(ctx);
    return 0;
}
