#include "semantic.h"
#include "symtab.h"
#include "messages.h"
#include "keywords.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int in_function = 0;
static int loop_depth = 0;

void semantic_reset(void) {
    in_function = 0;
    loop_depth = 0;
}

static void walk_node(Node *node, ErrorList *errors);

static void report_undeclared(ErrorList *errors, int line, const char *name) {
    char msg[256];
    snprintf(msg, sizeof(msg), MSG_ERR_UNDECLARED, line, name);
    const char *hint = keyword_suggest(name);
    if (hint) {
        char hint_buf[256];
        snprintf(hint_buf, sizeof(hint_buf), MSG_SUGGEST_KEYWORD, hint);
        err_add_hint(errors, E_SEMANTIC, line, 0, msg, hint_buf);
    } else {
        err_add(errors, E_SEMANTIC, line, 0, msg);
    }
}

static void report_redeclared(ErrorList *errors, int line, const char *name, int orig_line) {
    char msg[256];
    snprintf(msg, sizeof(msg), MSG_ERR_REDECLARED, line, name, orig_line);
    err_add(errors, E_SEMANTIC, line, 0, msg);
}

static int is_comparison(Node *node) {
    if (!node) return 0;
    if (node->type == N_BINARY) {
        TokenType op = node->as.binary.op;
        if (op == T_EQ || op == T_NEQ || op == T_LT || op == T_LTE || op == T_GT || op == T_GTE) {
            return 1;
        }
    }
    return 0;
}

static void check_condition(Node *cond, const char *stmt_type, ErrorList *errors) {
    if (!cond) return;
    if (!is_comparison(cond)) {
        char msg[256];
        if (strcmp(stmt_type, "jodi") == 0) {
            snprintf(msg, sizeof(msg), MSG_WARN_COND_JODI, cond->line);
        } else if (strcmp(stmt_type, "jotokkhon") == 0) {
            snprintf(msg, sizeof(msg), MSG_WARN_COND_JOTOKKHON, cond->line);
        } else if (strcmp(stmt_type, "chalao") == 0) {
            snprintf(msg, sizeof(msg), MSG_WARN_COND_CHALAO, cond->line);
        }
        err_add(errors, E_SEMANTIC, cond->line, 0, msg);
    }
}

static const char *type_to_bangalish(DataType t) {
    switch (t) {
        case TYPE_INT: return "shongkha";
        case TYPE_FLOAT: return "doshomik";
        case TYPE_STR: return "lekha";
        default: return "ojana";
    }
}

static int has_return(Node *node) {
    if (!node) return 0;
    if (node->type == N_RETURN) return 1;
    if (node->type == N_BLOCK) {
        if (node->as.block.count == 0) return 0;
        return has_return(node->as.block.items[node->as.block.count - 1]);
    }
    if (node->type == N_IF) {
        if (!node->as.if_stmt.else_b) return 0;
        return has_return(node->as.if_stmt.then_b) && has_return(node->as.if_stmt.else_b);
    }
    return 0;
}

static void walk_block(Node **items, int count, ErrorList *errors) {
    st_push_scope();
    for (int i = 0; i < count; i++) {
        walk_node(items[i], errors);
    }
    st_pop_scope();
}

static void walk_node(Node *node, ErrorList *errors) {
    if (!node) return;

    switch (node->type) {
        case N_PROGRAM:
            for (int i = 0; i < node->as.program.count; i++) {
                walk_node(node->as.program.items[i], errors);
            }
            break;

        case N_VAR_DECL:
            if (!st_declare(node->as.var_decl.name, node->as.var_decl.t, node->line)) {
                Symbol *orig = st_lookup_current(node->as.var_decl.name);
                int orig_line = orig ? orig->declared_line : 0;
                report_redeclared(errors, node->line, node->as.var_decl.name, orig_line);
            }
            if (node->as.var_decl.init) {
                walk_node(node->as.var_decl.init, errors);
                DataType init_type = node->as.var_decl.init->inferred;
                if (init_type != TYPE_NONE) {
                    if (node->as.var_decl.t == TYPE_STR && init_type != TYPE_STR) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_ASSIGN_NUM_TO_STR, node->line);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                    } else if (node->as.var_decl.t != TYPE_STR && init_type == TYPE_STR) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_ASSIGN_STR_TO_NUM, node->line);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                    }
                }
            }
            break;

        case N_FUNC_DECL:
            st_push_scope();
            for (int i = 0; i < node->as.func_decl.param_count; i++) {
                Node *param = node->as.func_decl.params[i];
                if (!st_declare(param->as.var_decl.name, param->as.var_decl.t, param->line)) {
                    Symbol *orig = st_lookup_current(param->as.var_decl.name);
                    int orig_line = orig ? orig->declared_line : 0;
                    report_redeclared(errors, param->line, param->as.var_decl.name, orig_line);
                }
            }
            in_function = 1;
            walk_node(node->as.func_decl.body, errors);
            in_function = 0;
            if (!has_return(node->as.func_decl.body)) {
                char msg[256];
                snprintf(msg, sizeof(msg), MSG_ERR_MISSING_RETURN, node->line, node->as.func_decl.name);
                err_add(errors, E_SEMANTIC, node->line, 0, msg);
            }
            st_pop_scope();
            break;

        case N_BLOCK:
            walk_block(node->as.block.items, node->as.block.count, errors);
            break;

        case N_IF:
            walk_node(node->as.if_stmt.cond, errors);
            check_condition(node->as.if_stmt.cond, "jodi", errors);
            walk_node(node->as.if_stmt.then_b, errors);
            if (node->as.if_stmt.else_b) {
                walk_node(node->as.if_stmt.else_b, errors);
            }
            break;

        case N_WHILE:
            walk_node(node->as.while_stmt.cond, errors);
            check_condition(node->as.while_stmt.cond, "jotokkhon", errors);
            loop_depth++;
            walk_node(node->as.while_stmt.body, errors);
            loop_depth--;
            break;

        case N_FOR:
            st_push_scope();
            if (node->as.for_stmt.init) walk_node(node->as.for_stmt.init, errors);
            if (node->as.for_stmt.cond) {
                walk_node(node->as.for_stmt.cond, errors);
                check_condition(node->as.for_stmt.cond, "chalao", errors);
            }
            if (node->as.for_stmt.step) walk_node(node->as.for_stmt.step, errors);
            loop_depth++;
            if (node->as.for_stmt.body) walk_node(node->as.for_stmt.body, errors);
            loop_depth--;
            st_pop_scope();
            break;

        case N_RETURN:
            if (!in_function) {
                char msg[256];
                snprintf(msg, sizeof(msg), MSG_ERR_TOP_LEVEL_RETURN, node->line);
                err_add(errors, E_SEMANTIC, node->line, 0, msg);
            } else if (!node->as.return_stmt.expr) {
                char msg[256];
                snprintf(msg, sizeof(msg), MSG_ERR_EMPTY_RETURN, node->line);
                err_add(errors, E_SEMANTIC, node->line, 0, msg);
            }
            if (node->as.return_stmt.expr) {
                walk_node(node->as.return_stmt.expr, errors);
            }
            break;

        case N_BREAK:
            if (loop_depth == 0) {
                char msg[256];
                snprintf(msg, sizeof(msg), MSG_ERR_BREAK_OUTSIDE_LOOP, node->line);
                err_add(errors, E_SEMANTIC, node->line, 0, msg);
            }
            break;

        case N_PRINT:
            for (int i = 0; i < node->as.print_stmt.argc; i++) {
                walk_node(node->as.print_stmt.args[i], errors);
            }
            break;

        case N_INPUT:
            if (!st_lookup(node->as.input_stmt.name)) {
                report_undeclared(errors, node->line, node->as.input_stmt.name);
                node->inferred = TYPE_INT;
            } else {
                Symbol *sym = st_lookup(node->as.input_stmt.name);
                node->inferred = sym->type;
            }
            break;

        case N_EXPR_STMT:
            walk_node(node->as.expr_stmt.expr, errors);
            break;

        case N_BINARY:
            walk_node(node->as.binary.left, errors);
            walk_node(node->as.binary.right, errors);
            {
                DataType left = node->as.binary.left->inferred;
                DataType right = node->as.binary.right->inferred;
                TokenType op = node->as.binary.op;

                if (op == T_PLUS || op == T_MINUS || op == T_STAR || op == T_SLASH || op == T_MOD) {
                    if (left == TYPE_STR || right == TYPE_STR) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_TYPE_MIX_STR, node->line);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                        node->inferred = TYPE_FLOAT;
                    } else if (left == TYPE_FLOAT || right == TYPE_FLOAT) {
                        node->inferred = TYPE_FLOAT;
                    } else {
                        node->inferred = TYPE_INT;
                    }
                } else if (op == T_EQ || op == T_NEQ || op == T_LT || op == T_LTE || op == T_GT || op == T_GTE) {
                    if ((left == TYPE_STR && right != TYPE_STR) || (left != TYPE_STR && right == TYPE_STR)) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_TYPE_MIX_STR, node->line);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                    } else if (left == TYPE_STR && right == TYPE_STR) {
                        if (op != T_EQ && op != T_NEQ) {
                            char msg[256];
                            snprintf(msg, sizeof(msg), MSG_ERR_COMPARE_STR, node->line);
                            err_add(errors, E_SEMANTIC, node->line, 0, msg);
                        }
                    }
                    node->inferred = TYPE_INT;
                } else if (op == T_AND || op == T_OR) {
                    if (left == TYPE_STR || right == TYPE_STR) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_TYPE_MIX_STR, node->line);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                    }
                    node->inferred = TYPE_INT;
                }
            }
            break;

        case N_UNARY:
            walk_node(node->as.unary.operand, errors);
            if (node->as.unary.operand->inferred == TYPE_STR) {
                char msg[256];
                snprintf(msg, sizeof(msg), MSG_ERR_TYPE_MIX_STR, node->line);
                err_add(errors, E_SEMANTIC, node->line, 0, msg);
            }
            node->inferred = node->as.unary.operand->inferred == TYPE_STR ? TYPE_INT : node->as.unary.operand->inferred;
            break;

        case N_ASSIGN:
            if (!st_lookup(node->as.assign.name)) {
                report_undeclared(errors, node->line, node->as.assign.name);
                node->inferred = TYPE_INT;
            } else {
                Symbol *sym = st_lookup(node->as.assign.name);
                node->inferred = sym->type;
            }
            walk_node(node->as.assign.value, errors);
            if (node->as.assign.value) {
                DataType val_type = node->as.assign.value->inferred;
                if (val_type != TYPE_NONE) {
                    if (node->inferred == TYPE_STR && val_type != TYPE_STR) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_ASSIGN_NUM_TO_STR, node->line);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                    } else if (node->inferred != TYPE_STR && val_type == TYPE_STR) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_ASSIGN_STR_TO_NUM, node->line);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                    }
                }
            }
            break;

        case N_CALL:
            if (!st_lookup(node->as.call.name)) {
                char msg[256];
                snprintf(msg, sizeof(msg), MSG_ERR_UNDEF_FUNC, node->line, node->as.call.name);
                const char *hint = st_suggest_function(node->as.call.name);
                if (hint) {
                    char hint_buf[256];
                    snprintf(hint_buf, sizeof(hint_buf), MSG_SUGGEST_KEYWORD, hint);
                    err_add_hint(errors, E_SEMANTIC, node->line, 0, msg, hint_buf);
                } else {
                    err_add(errors, E_SEMANTIC, node->line, 0, msg);
                }
                node->inferred = TYPE_INT;
                for (int i = 0; i < node->as.call.argc; i++) {
                    walk_node(node->as.call.args[i], errors);
                }
            } else {
                Symbol *sym = st_lookup(node->as.call.name);
                node->inferred = sym->type;
                if (sym->is_function) {
                    if (sym->param_count != node->as.call.argc) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), MSG_ERR_ARG_COUNT, node->line, node->as.call.name, sym->param_count, node->as.call.argc);
                        err_add(errors, E_SEMANTIC, node->line, 0, msg);
                    }
                }
                for (int i = 0; i < node->as.call.argc; i++) {
                    walk_node(node->as.call.args[i], errors);
                    if (sym->is_function && sym->param_types && i < sym->param_count) {
                        DataType expected = sym->param_types[i];
                        DataType actual = node->as.call.args[i]->inferred;
                        if (expected != TYPE_NONE && actual != TYPE_NONE) {
                            int compatible = 1;
                            if (expected == TYPE_STR && actual != TYPE_STR) compatible = 0;
                            if (expected != TYPE_STR && actual == TYPE_STR) compatible = 0;
                            
                            if (!compatible) {
                                char msg[256];
                                snprintf(msg, sizeof(msg), MSG_ERR_ARG_TYPE, node->line, node->as.call.name, i + 1, type_to_bangalish(expected));
                                err_add(errors, E_SEMANTIC, node->line, 0, msg);
                            }
                        }
                    }
                }
            }
            break;

        case N_LITERAL_NUM:
            if (node->as.num.value == (long long)node->as.num.value) {
                node->inferred = TYPE_INT;
            } else {
                node->inferred = TYPE_FLOAT;
            }
            break;

        case N_LITERAL_STR:
            node->inferred = TYPE_STR;
            break;

        case N_VARIABLE:
            if (!st_lookup(node->as.variable.name)) {
                report_undeclared(errors, node->line, node->as.variable.name);
                node->inferred = TYPE_INT;
            } else {
                Symbol *sym = st_lookup(node->as.variable.name);
                node->inferred = sym->type;
            }
            break;

        default:
            break;
    }
}

static void first_pass_functions(Node *ast, ErrorList *errors) {
    if (!ast || ast->type != N_PROGRAM) return;

    for (int i = 0; i < ast->as.program.count; i++) {
        Node *decl = ast->as.program.items[i];
        if (decl->type == N_FUNC_DECL) {
            if (!st_declare(decl->as.func_decl.name, decl->as.func_decl.ret_type, decl->line)) {
                Symbol *orig = st_lookup_current(decl->as.func_decl.name);
                int orig_line = orig ? orig->declared_line : 0;
                report_redeclared(errors, decl->line, decl->as.func_decl.name, orig_line);
            } else {
                Symbol *sym = st_lookup_current(decl->as.func_decl.name);
                if (sym) {
                    sym->is_function = 1;
                    sym->param_count = decl->as.func_decl.param_count;
                    if (sym->param_count > 0) {
                        sym->param_types = malloc(sym->param_count * sizeof(DataType));
                        for (int p = 0; p < sym->param_count; p++) {
                            sym->param_types[p] = decl->as.func_decl.params[p]->as.var_decl.t;
                        }
                    } else {
                        sym->param_types = NULL;
                    }
                }
            }
        }
    }
}

void semantic_analyze(Node *ast, ErrorList *errors) {
    if (!ast) return;
    
    in_function = 0;
    loop_depth = 0;
    st_push_scope(); // Global scope
    first_pass_functions(ast, errors);
    walk_node(ast, errors);
    st_pop_scope();  // End Global scope
}
