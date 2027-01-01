#include <stdio.h>
#include "frontend/token.h"
#include "frontend/ast.h"
#include "frontend/parser.h"
#include "runtime/bytecode.h"
#include "backend/bcc.h"



static constexpr uint32_t file_chomp_size = 64;

static const JSLexical js_special_lexicals[] = {
    (JSLexical) {.cstr = "var", .n = 3, .tag = cora_tk_kw_var},
    (JSLexical) {.cstr = "function", .n = 8, .tag = cora_tk_kw_function},
    (JSLexical) {.cstr = "if", .n = 2, .tag = cora_tk_kw_if},
    (JSLexical) {.cstr = "else", .n = 4, .tag = cora_tk_kw_else},
    (JSLexical) {.cstr = "switch", .n = 6, .tag = cora_tk_kw_switch},
    (JSLexical) {.cstr = "case", .n = 4, .tag = cora_tk_kw_case},
    (JSLexical) {.cstr = "while", .n = 5, .tag = cora_tk_kw_while},
    (JSLexical) {.cstr = "for", .n = 3, .tag = cora_tk_kw_for},
    (JSLexical) {.cstr = "return", .n = 6, .tag = cora_tk_kw_return},
    (JSLexical) {.cstr = "void", .n = 4, .tag = cora_tk_kw_void},
    (JSLexical) {.cstr = "typeof", .n = 6, .tag = cora_tk_kw_typeof},
    (JSLexical) {.cstr = "new", .n = 3, .tag = cora_tk_kw_new},
    (JSLexical) {.cstr = "delete", .n = 6, .tag = cora_tk_kw_delete},
    (JSLexical) {.cstr = "undefined", .n = 9, .tag = cora_tk_kw_undefined},
    (JSLexical) {.cstr = "null", .n = 4, .tag = cora_tk_kw_null},
    (JSLexical) {.cstr = "true", .n = 4, .tag = cora_tk_kw_true},
    (JSLexical) {.cstr = "false", .n = 5, .tag = cora_tk_kw_false},
    (JSLexical) {.cstr = "this", .n = 4, .tag = cora_tk_kw_this},
    (JSLexical) {.cstr = "instanceof", .n = 10, .tag = cora_tk_kw_instanceof},
    (JSLexical) {.cstr = "%", .n = 1, .tag = cora_tk_op_mod},
    (JSLexical) {.cstr = "*", .n = 1, .tag = cora_tk_op_mul},
    (JSLexical) {.cstr = "/", .n = 1, .tag = cora_tk_op_div},
    (JSLexical) {.cstr = "+", .n = 1, .tag = cora_tk_op_add},
    (JSLexical) {.cstr = "-", .n = 1, .tag = cora_tk_op_sub},
    (JSLexical) {.cstr = "<<", .n = 2, .tag = cora_tk_op_bit_shl},
    (JSLexical) {.cstr = ">>", .n = 2, .tag = cora_tk_op_bit_shr},
    (JSLexical) {.cstr = "<", .n = 1, .tag = cora_tk_op_lt},
    (JSLexical) {.cstr = "<=", .n = 2, .tag = cora_tk_op_lte},
    (JSLexical) {.cstr = ">", .n = 1, .tag = cora_tk_op_gt},
    (JSLexical) {.cstr = ">=", .n = 2, .tag = cora_tk_op_gte},
    (JSLexical) {.cstr = "==", .n = 2, .tag = cora_tk_op_eq},
    (JSLexical) {.cstr = "!=", .n = 2, .tag = cora_tk_op_ne},
    (JSLexical) {.cstr = "&", .n = 1, .tag = cora_tk_op_bit_and},
    (JSLexical) {.cstr = "^", .n = 1, .tag = cora_tk_op_bit_xor},
    (JSLexical) {.cstr = "|", .n = 1, .tag = cora_tk_op_bit_or},
    (JSLexical) {.cstr = "&&", .n = 2, .tag = cora_tk_op_log_and},
    (JSLexical) {.cstr = "||", .n = 2, .tag = cora_tk_op_log_or},
    (JSLexical) {.cstr = "=", .n = 1, .tag = cora_tk_op_assign},
    (JSLexical) {.cstr = "%=", .n = 2, .tag = cora_tk_op_comp_mod},
    (JSLexical) {.cstr = "*=", .n = 2, .tag = cora_tk_op_comp_mul},
    (JSLexical) {.cstr = "/=", .n = 2, .tag = cora_tk_op_comp_div},
    (JSLexical) {.cstr = "+=", .n = 2, .tag = cora_tk_op_comp_add},
    (JSLexical) {.cstr = "-=", .n = 2, .tag = cora_tk_op_comp_sub},
};

[[nodiscard]]
String read_js_source(const char* filename) {
    FILE* fs = fopen(filename, "r");

    if (!fs) {
        return (String) {.s = nullptr, .n = 0, .cap = 0};
    }

    char buf[file_chomp_size + 1] = {0};
    auto src = String_new(file_chomp_size);

    while (!feof(fs)) {
        auto rc = fread(buf, sizeof(char), file_chomp_size, fs);

        if (rc < 1 || ferror(fs)) {
            break;
        }

        buf[rc] = '\0';

        String_append_raw(&src, buf, rc);
        memset(buf, '\0', file_chomp_size);
    }

    return src;
}

int main(int argc, const char* argv[]) {
    auto show_help = false;
    auto show_version = false;
    auto run_file = false;
    auto args_ok = true;
    const char* filename = nullptr;

    for (int arg_off = 0; arg_off < argc - 1; arg_off++) {
        const auto arg_s = Str_from_raw(argv[1 + arg_off]);

        if (Str_eq_raw(&arg_s, "-h")) {
            show_help = true;
            break;
        } else if (Str_eq_raw(&arg_s, "-v")) {
            show_version = true;
            break;
        } else if (Str_eq_raw(&arg_s, "-r")) {
            run_file = true;
        } else if (run_file && !filename) {
            filename = arg_s.s;
            break;
        } else {
            args_ok = false;
            break;
        }
    }

    if (show_help || !args_ok) {
        puts("\x1b[1;33mUSAGE:\x1b[0m\n\t-h: show usage info\n\t-v: show version\n\t-r <file-path>: run JS source\n");
        return 0;
    } else if (show_version) {
        puts("\x1b[1;32mCora\x1b[1;33mJS\x1b[0m v0.0.1 -- By: DrkWithT\n");
        return 0;
    } else if (!filename && run_file) {
        puts("\x1b[1;33mUSAGE:\x1b[0m\n\t-h: show usage info\n\t-v: show version\n\t-r <file-path>: run JS source\n");
        return 1;
    } else if (argc < 2) {
        puts("\x1b[1;33mUSAGE:\x1b[0m\n\t-h: show usage info\n\t-v: show version\n\t-r <file-path>: run JS source\n");
        return 1;
    }

    auto js_source = read_js_source(filename);
    Str js_source_view = Str_from_String(&js_source);

    Parser parser = cora_parser_new(js_special_lexicals);
    auto ast = cora_parse_js_source(&parser, &js_source_view, filename);
    int exit_status = 0;

    if (!ast.roots.data) {
        puts("Parse of JS source FAILED.");
        exit_status = 1;
    } else {
        puts("Parse of JS source OK.");
        exit_status = 0;
    }

    JSResPool pool_s = res_pool_new(1024, sizeof(JSString), (size_t[]) { 2, 3 });
    JSResPool pool_o = res_pool_new(512, sizeof(JSObject), (size_t[]) { 2, 3 });
    JSResPool pool_c = res_pool_new(256, sizeof(JSClosure), (size_t[]) { 2, 3 });
    auto js_gvals = DynArr_new(1024, sizeof(JSValue));

    JSBcc bcc = cora_js_bcc_new(&pool_s, &pool_o, &pool_c, &js_gvals, js_source_view, filename);
    auto prgm = cora_js_bcc_compile(&bcc, &ast);

    if (prgm.preload_globals != nullptr) {
        cora_prog_print(stdout, &prgm);
    }

    cora_prog_del(&prgm);
    cora_js_bcc_del(&bcc);
    cora_jstu_del(&ast);
    String_del(&js_source);

    return exit_status;
}
