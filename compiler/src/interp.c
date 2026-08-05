#include "interp.h"
#include "messages.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* =========================================================================
 * Environment — linked list of scopes, each a flat array of name/Value pairs.
 * (Implemented in T-060; unchanged here except string ownership comments.)
 * ========================================================================= */

typedef struct {
    char *name;
    Value val;
} EnvEntry;

struct Env {
    Env      *parent;
    EnvEntry *entries;
    int       count;
    int       capacity;
};

Env *env_new(Env *parent) {
    Env *e = (Env *)malloc(sizeof(Env));
    e->parent   = parent;
    e->count    = 0;
    e->capacity = 8;
    e->entries  = (EnvEntry *)malloc(sizeof(EnvEntry) * e->capacity);
    return e;
}

static char *my_strdup(const char *s) {
    if (s == NULL) return NULL;
    char *copy = (char *)malloc(strlen(s) + 1);
    if (copy) strcpy(copy, s);
    return copy;
}

/* String values own their memory; clone on define/set, free on scope exit. */
static Value clone_value(Value v) {
    if (v.type == TYPE_STR && v.as.s != NULL) {
        Value cloned = v;
        cloned.as.s  = my_strdup(v.as.s);
        return cloned;
    }
    return v;
}

static void free_value(Value v) {
    if (v.type == TYPE_STR && v.as.s != NULL) {
        free(v.as.s);
    }
}

void env_define(Env *e, const char *name, Value v) {
    if (e->count == e->capacity) {
        e->capacity *= 2;
        e->entries = (EnvEntry *)realloc(e->entries,
                                         sizeof(EnvEntry) * e->capacity);
    }
    e->entries[e->count].name = my_strdup(name);
    e->entries[e->count].val  = clone_value(v);
    e->count++;
}

int env_get(Env *e, const char *name, Value *out) {
    while (e != NULL) {
        for (int i = e->count - 1; i >= 0; i--) {
            if (strcmp(e->entries[i].name, name) == 0) {
                *out = e->entries[i].val;
                return 1;
            }
        }
        e = e->parent;
    }
    return 0;
}

int env_set(Env *e, const char *name, Value v) {
    while (e != NULL) {
        for (int i = e->count - 1; i >= 0; i--) {
            if (strcmp(e->entries[i].name, name) == 0) {
                free_value(e->entries[i].val);
                e->entries[i].val = clone_value(v);
                return 1;
            }
        }
        e = e->parent;
    }
    return 0;
}

void env_free(Env *e) {
    if (e == NULL) return;
    for (int i = 0; i < e->count; i++) {
        free(e->entries[i].name);
        free_value(e->entries[i].val);
    }
    free(e->entries);
    free(e);
}

/* =========================================================================
 * Function table — maps function name to its N_FUNC_DECL AST node.
 *
 * Functions are declarations, not runtime values, so they live in a
 * separate flat table rather than polluting the Value union.  The table is
 * populated in a first pass before executing any top-level statement (T-051
 * style) so a function can call one declared later in the file.
 * ========================================================================= */

typedef struct {
    const char *name;  /* points into the AST node; do not free */
    Node       *node;  /* N_FUNC_DECL node owned by the arena   */
} FuncEntry;

#define FUNC_TABLE_MAX 256

static FuncEntry func_table[FUNC_TABLE_MAX];
static int       func_table_count = 0;

static void func_table_reset(void) {
    func_table_count = 0;
}

void interp_reset(void) {
    func_table_reset();
}

static void func_table_register(Node *fn_node) {
    if (func_table_count >= FUNC_TABLE_MAX) return;
    func_table[func_table_count].name = fn_node->as.func_decl.name;
    func_table[func_table_count].node = fn_node;
    func_table_count++;
}

/* Returns NULL if not found. */
static Node *func_table_lookup(const char *name) {
    for (int i = 0; i < func_table_count; i++) {
        if (strcmp(func_table[i].name, name) == 0) {
            return func_table[i].node;
        }
    }
    return NULL;
}

/* =========================================================================
 * Helpers
 * ========================================================================= */

static Value make_int(int i) {
    Value v; v.type = TYPE_INT; v.as.i = i; return v;
}
static Value make_float(double f) {
    Value v; v.type = TYPE_FLOAT; v.as.f = f; return v;
}
static Value make_str(const char *s) {
    Value v; v.type = TYPE_STR; v.as.s = my_strdup(s); return v;
}

/* =========================================================================
 * nao() input — reads the next whitespace-separated token from stdin_data.
 * Returns 1 on success (token written to buf), 0 if input is exhausted.
 * ========================================================================= */

#define INPUT_TOKEN_MAX 256

static int read_next_input_token(InterpState *state, char *buf) {
    if (state->stdin_data == NULL) return 0;

    /* Skip leading whitespace */
    while (state->stdin_data[state->stdin_pos] != '\0' &&
           isspace((unsigned char)state->stdin_data[state->stdin_pos])) {
        state->stdin_pos++;
    }

    if (state->stdin_data[state->stdin_pos] == '\0') return 0; /* exhausted */

    /* Copy non-whitespace characters into buf */
    int len = 0;
    while (state->stdin_data[state->stdin_pos] != '\0' &&
           !isspace((unsigned char)state->stdin_data[state->stdin_pos]) &&
           len < INPUT_TOKEN_MAX - 1) {
        buf[len++] = state->stdin_data[state->stdin_pos++];
    }
    buf[len] = '\0';
    return 1;
}

/* =========================================================================
 * Forward declarations
 * ========================================================================= */

static Value eval_expr(InterpState *state, Env *env, Node *expr);
static void  exec_stmt(InterpState *state, Env *env, Node *stmt);

/* =========================================================================
 * eval_expr — evaluates an expression node and returns its Value.
 *
 * Caller is responsible for free_value() on the returned Value when it
 * is a string and is no longer needed.
 * ========================================================================= */

static Value eval_expr(InterpState *state, Env *env, Node *expr) {
    Value dummy = {TYPE_NONE, {0}};
    if (state->halted || !expr) return dummy;

    switch (expr->type) {

        case N_LITERAL_NUM:
            if (expr->inferred == TYPE_FLOAT)
                return make_float(expr->as.num.value);
            return make_int((int)expr->as.num.value);

        case N_LITERAL_STR:
            return make_str(expr->as.str.value);

        case N_VARIABLE: {
            Value val;
            if (env_get(env, expr->as.variable.name, &val)) {
                return clone_value(val);
            }
            /* Semantic analysis should have caught undeclared variables;
             * returning dummy here avoids a crash if it somehow slips through. */
            return dummy;
        }

        case N_ASSIGN: {
            Value val = eval_expr(state, env, expr->as.assign.value);
            if (state->halted) { free_value(val); return dummy; }
            env_set(env, expr->as.assign.name, val);
            return val; /* ownership transfers to caller */
        }

        case N_BINARY: {
            Value left = eval_expr(state, env, expr->as.binary.left);
            if (state->halted) { free_value(left); return dummy; }
            Value right = eval_expr(state, env, expr->as.binary.right);
            if (state->halted) { free_value(left); free_value(right); return dummy; }

            Value result = dummy;
            TokenType op = expr->as.binary.op;

            /* Division-by-zero guard — checked before the arithmetic */
            if ((op == T_SLASH || op == T_MOD) && expr->inferred == TYPE_INT) {
                if (right.as.i == 0) {
                    err_addf(state->errors, E_RUNTIME, expr->line, 0,
                            MSG_ERR_DIV_ZERO, expr->line);
                    state->halted = 1;
                    free_value(left); free_value(right); return dummy;
                }
            } else if (op == T_SLASH && expr->inferred == TYPE_FLOAT) {
                if (right.as.f == 0.0) {
                    err_addf(state->errors, E_RUNTIME, expr->line, 0,
                            MSG_ERR_DIV_ZERO, expr->line);
                    state->halted = 1;
                    free_value(left); free_value(right); return dummy;
                }
            }

            if (expr->inferred == TYPE_INT) {
                int l = left.as.i, r = right.as.i;
                switch (op) {
                    case T_PLUS:  result = make_int(l + r);  break;
                    case T_MINUS: result = make_int(l - r);  break;
                    case T_STAR:  result = make_int(l * r);  break;
                    case T_SLASH: result = make_int(l / r);  break;
                    case T_MOD:   result = make_int(l % r);  break;
                    case T_EQ:    result = make_int(l == r); break;
                    case T_NEQ:   result = make_int(l != r); break;
                    case T_LT:    result = make_int(l < r);  break;
                    case T_LTE:   result = make_int(l <= r); break;
                    case T_GT:    result = make_int(l > r);  break;
                    case T_GTE:   result = make_int(l >= r); break;
                    case T_AND:   result = make_int(l && r); break;
                    case T_OR:    result = make_int(l || r); break;
                    default: break;
                }
            } else if (expr->inferred == TYPE_FLOAT) {
                double l = (left.type  == TYPE_INT) ? (double)left.as.i  : left.as.f;
                double r = (right.type == TYPE_INT) ? (double)right.as.i : right.as.f;
                switch (op) {
                    case T_PLUS:  result = make_float(l + r); break;
                    case T_MINUS: result = make_float(l - r); break;
                    case T_STAR:  result = make_float(l * r); break;
                    case T_SLASH: result = make_float(l / r); break;
                    case T_EQ:    result = make_int(l == r);  break;
                    case T_NEQ:   result = make_int(l != r);  break;
                    case T_LT:    result = make_int(l < r);   break;
                    case T_LTE:   result = make_int(l <= r);  break;
                    case T_GT:    result = make_int(l > r);   break;
                    case T_GTE:   result = make_int(l >= r);  break;
                    default: break;
                }
            } else if (left.type == TYPE_STR && right.type == TYPE_STR) {
                int cmp = strcmp(left.as.s, right.as.s);
                switch (op) {
                    case T_EQ:  result = make_int(cmp == 0); break;
                    case T_NEQ: result = make_int(cmp != 0); break;
                    default: break;
                }
            }

            free_value(left);
            free_value(right);
            return result;
        }

        case N_UNARY: {
            Value operand = eval_expr(state, env, expr->as.unary.operand);
            if (state->halted) { free_value(operand); return dummy; }
            Value result = dummy;
            if (expr->inferred == TYPE_INT) {
                int val = operand.as.i;
                if (expr->as.unary.op == T_MINUS) result = make_int(-val);
                else if (expr->as.unary.op == T_BANG) result = make_int(!val);
            } else if (expr->inferred == TYPE_FLOAT) {
                double val = operand.as.f;
                if (expr->as.unary.op == T_MINUS) result = make_float(-val);
            }
            free_value(operand);
            return result;
        }

        case N_CALL: {
            /* Look up the function in the global function table */
            Node *fn = func_table_lookup(expr->as.call.name);
            if (!fn) {
                /* Should have been caught by semantic analysis */
                return dummy;
            }

            /* Call-depth guard — prevents infinite recursion from freezing
             * the phone app (TRD section 8, T-061 requirement). */
            if (state->call_depth >= 200) {
                err_addf(state->errors, E_RUNTIME, expr->line, 0,
                        MSG_ERR_CALL_DEPTH, expr->line);
                state->halted = 1;
                return dummy;
            }

            /* Evaluate arguments before creating the new frame so that
             * argument expressions are evaluated in the caller's scope. */
            int argc = expr->as.call.argc;
            Value *arg_vals = (Value *)malloc(sizeof(Value) * (argc > 0 ? argc : 1));
            for (int i = 0; i < argc; i++) {
                arg_vals[i] = eval_expr(state, env, expr->as.call.args[i]);
                if (state->halted) {
                    for (int j = 0; j <= i; j++) free_value(arg_vals[j]);
                    free(arg_vals);
                    return dummy;
                }
            }

            /* New environment: parent is global (not the caller).
             * BNLang has no closures — TRD section 8. */
            Env *global_env = env;
            while (global_env->parent != NULL) global_env = global_env->parent;
            Env *frame = env_new(global_env);

            /* Bind parameters */
            int param_count = fn->as.func_decl.param_count;
            for (int i = 0; i < param_count && i < argc; i++) {
                /* Parameter nodes are var_decl nodes stored in params array */
                const char *pname = fn->as.func_decl.params[i]->as.var_decl.name;
                env_define(frame, pname, arg_vals[i]);
            }
            for (int i = 0; i < argc; i++) free_value(arg_vals[i]);
            free(arg_vals);

            /* Execute the function body */
            state->call_depth++;
            exec_stmt(state, frame, fn->as.func_decl.body);
            state->call_depth--;

            env_free(frame);

            /* Collect the return value; clear the returning signal */
            Value ret = dummy;
            if (state->returning) {
                ret = state->return_val;          /* take ownership */
                state->return_val = dummy;        /* clear to avoid double-free */
                state->returning  = 0;
            }
            return ret;
        }

        default:
            break;
    }
    return dummy;
}

/* =========================================================================
 * exec_stmt — executes a statement node.
 *
 * Control flow is signalled through InterpState flags:
 *   halted    — fatal error; unwind everything immediately.
 *   returning — ferot was hit; unwind until the function boundary clears it.
 *   breaking  — thamo was hit; unwind until the enclosing loop clears it.
 * ========================================================================= */

static void exec_stmt(InterpState *state, Env *env, Node *stmt) {
    if (state->halted || !stmt) return;

    /* returning and breaking are checked at the top of loops and between
     * statements, not here, so that the flag propagates out correctly. */

    switch (stmt->type) {

        case N_BLOCK: {
            Env *local_env = env_new(env);
            for (int i = 0; i < stmt->as.block.count; i++) {
                exec_stmt(state, local_env, stmt->as.block.items[i]);
                if (state->halted || state->returning || state->breaking) break;
            }
            env_free(local_env);
            break;
        }

        case N_VAR_DECL: {
            Value val = {TYPE_NONE, {0}};
            if (stmt->as.var_decl.init) {
                val = eval_expr(state, env, stmt->as.var_decl.init);
                if (state->halted) { free_value(val); return; }
            } else {
                /* Default-initialise to zero / empty string */
                if      (stmt->as.var_decl.t == TYPE_INT)   val = make_int(0);
                else if (stmt->as.var_decl.t == TYPE_FLOAT) val = make_float(0.0);
                else if (stmt->as.var_decl.t == TYPE_STR)   val = make_str("");
            }
            env_define(env, stmt->as.var_decl.name, val);
            free_value(val); /* env_define clones; we own our copy */
            break;
        }

        case N_EXPR_STMT: {
            Value val = eval_expr(state, env, stmt->as.expr_stmt.expr);
            free_value(val);
            break;
        }

        case N_PRINT: {
            for (int i = 0; i < stmt->as.print_stmt.argc; i++) {
                Value val = eval_expr(state, env, stmt->as.print_stmt.args[i]);
                if (state->halted) { free_value(val); return; }
                if      (val.type == TYPE_INT)   sb_appendf(state->out, "%d",   val.as.i);
                else if (val.type == TYPE_FLOAT) sb_appendf(state->out, "%.2f", val.as.f);
                else if (val.type == TYPE_STR)   sb_append (state->out, val.as.s);
                free_value(val);
            }
            break;
        }

        case N_INPUT: {
            /* nao(x) — read the next token from the supplied input string.
             * Numeric formatting: attempt atoi/atof based on the variable's
             * declared type in the environment.  For simplicity, store as a
             * string and convert — the declared type tells us the target. */
            char token_buf[INPUT_TOKEN_MAX];
            if (!read_next_input_token(state, token_buf)) {
                    err_addf(state->errors, E_RUNTIME, stmt->line, 0,
                            MSG_ERR_INPUT_EXHAUSTED, stmt->line);
                state->halted = 1;
                return;
            }

            /* Determine the variable's declared type to coerce correctly.
             * env_get gives us the current value; its type field tells us. */
            Value current;
            Value new_val = {TYPE_NONE, {0}};
            if (env_get(env, stmt->as.input_stmt.name, &current)) {
                if (current.type == TYPE_INT) {
                    new_val = make_int(atoi(token_buf));
                } else if (current.type == TYPE_FLOAT) {
                    new_val = make_float(atof(token_buf));
                } else {
                    /* TYPE_STR: store the raw token */
                    new_val = make_str(token_buf);
                }
            } else {
                /* Variable not found — store as int (safe fallback) */
                new_val = make_int(atoi(token_buf));
            }
            env_set(env, stmt->as.input_stmt.name, new_val);
            free_value(new_val);
            break;
        }

        case N_IF: {
            Value cond = eval_expr(state, env, stmt->as.if_stmt.cond);
            if (state->halted) { free_value(cond); return; }
            int is_true = (cond.type == TYPE_INT && cond.as.i != 0);
            free_value(cond);

            if (is_true) {
                exec_stmt(state, env, stmt->as.if_stmt.then_b);
            } else if (stmt->as.if_stmt.else_b) {
                exec_stmt(state, env, stmt->as.if_stmt.else_b);
            }
            break;
        }

        case N_WHILE: {
            while (1) {
                /* Loop-iteration guard (TRD section 8) */
                if (state->loop_count >= 1000000) {
                    err_addf(state->errors, E_RUNTIME, stmt->line, 0,
                            MSG_ERR_LOOP_LIMIT, stmt->line);
                    state->halted = 1;
                    return;
                }
                Value cond = eval_expr(state, env, stmt->as.while_stmt.cond);
                if (state->halted) { free_value(cond); return; }
                int is_true = (cond.type == TYPE_INT && cond.as.i != 0);
                free_value(cond);
                if (!is_true) break;

                state->loop_count++;
                exec_stmt(state, env, stmt->as.while_stmt.body);
                if (state->halted || state->returning) return;
                if (state->breaking) {
                    state->breaking = 0; /* thamo exits only the innermost loop */
                    break;
                }
            }
            break;
        }

        case N_FOR: {
            if (stmt->as.for_stmt.init) {
                exec_stmt(state, env, stmt->as.for_stmt.init);
                if (state->halted) return;
            }
            while (1) {
                if (state->loop_count >= 1000000) {
                    err_addf(state->errors, E_RUNTIME, stmt->line, 0,
                            MSG_ERR_LOOP_LIMIT, stmt->line);
                    state->halted = 1;
                    return;
                }
                if (stmt->as.for_stmt.cond) {
                    Value cond = eval_expr(state, env, stmt->as.for_stmt.cond);
                    if (state->halted) { free_value(cond); return; }
                    int is_true = (cond.type == TYPE_INT && cond.as.i != 0);
                    free_value(cond);
                    if (!is_true) break;
                }

                state->loop_count++;
                exec_stmt(state, env, stmt->as.for_stmt.body);
                if (state->halted || state->returning) return;
                if (state->breaking) {
                    state->breaking = 0; /* thamo exits only the innermost loop */
                    break;
                }

                if (stmt->as.for_stmt.step) {
                    Value step_val = eval_expr(state, env, stmt->as.for_stmt.step);
                    if (state->halted) { free_value(step_val); return; }
                    free_value(step_val);
                }
            }
            break;
        }

        case N_RETURN: {
            /* ferot — evaluate the optional expression and signal the caller */
            Value ret = {TYPE_NONE, {0}};
            if (stmt->as.return_stmt.expr) {
                ret = eval_expr(state, env, stmt->as.return_stmt.expr);
                if (state->halted) { free_value(ret); return; }
            }
            state->return_val = ret;  /* transfer ownership to state */
            state->returning  = 1;
            break;
        }

        case N_BREAK: {
            /* thamo — signal the enclosing while/for to exit */
            state->breaking = 1;
            break;
        }

        case N_FUNC_DECL: {
            /* Function declarations are registered in the first pass;
             * nothing to execute here at runtime. */
            break;
        }

        default:
            break;
    }
}

/* =========================================================================
 * interp_run — entry point called by the CLI (--run) and the API (T-071).
 *
 * stdin_data: whitespace-separated token stream for nao() calls.
 *             Pass NULL or "" when the program reads no input.
 * ========================================================================= */

void interp_run(Node *program, StrBuf *out, ErrorList *errors,
                const char *stdin_data) {
    if (!program || program->type != N_PROGRAM) return;

    /* First pass: register all function declarations so that calls to
     * functions declared later in the file work correctly (forward calls). */
    func_table_reset();
    for (int i = 0; i < program->as.program.count; i++) {
        Node *n = program->as.program.items[i];
        if (n && n->type == N_FUNC_DECL) {
            func_table_register(n);
        }
    }

    InterpState state;
    state.out        = out;
    state.errors     = errors;
    state.halted     = 0;
    state.loop_count = 0;
    state.call_depth = 0;
    state.stdin_data = (stdin_data != NULL) ? stdin_data : "";
    state.stdin_pos  = 0;
    state.returning  = 0;
    state.return_val = (Value){TYPE_NONE, {0}};
    state.breaking   = 0;

    Env *global_env = env_new(NULL);

    /* Second pass: execute top-level declarations and statements */
    for (int i = 0; i < program->as.program.count; i++) {
        exec_stmt(&state, global_env, program->as.program.items[i]);
        if (state.halted) break;
        /* A stray 'ferot' at top level is rejected by semantic analysis;
         * clear it defensively to avoid hanging the interpreter. */
        if (state.returning) {
            free_value(state.return_val);
            state.return_val = (Value){TYPE_NONE, {0}};
            state.returning  = 0;
        }
    }

    env_free(global_env);
}

