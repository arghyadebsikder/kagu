#ifndef BNLANG_AST_H
#define BNLANG_AST_H

#include "token.h"

typedef enum {
    TYPE_NONE,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_STR
} DataType;

typedef enum {
    N_PROGRAM, N_VAR_DECL, N_FUNC_DECL, N_BLOCK,
    N_IF, N_WHILE, N_FOR, N_RETURN, N_BREAK,
    N_PRINT, N_INPUT, N_EXPR_STMT,
    N_BINARY, N_UNARY, N_ASSIGN, N_CALL,
    N_LITERAL_NUM, N_LITERAL_STR, N_VARIABLE
} NodeType;

typedef struct Node Node;

struct Node {
    NodeType type;
    int line;
    DataType inferred;      /* filled by semantic analysis */
    union {
        struct { Node **items; int count; }            program;
        struct { DataType t; char *name; Node *init; } var_decl;
        struct { DataType ret_type; char *name; Node **params; int param_count; Node *body; } func_decl;
        struct { Node **items; int count; }            block;
        struct { Node *cond, *then_b, *else_b; }       if_stmt;
        struct { Node *cond, *body; }                  while_stmt;
        struct { Node *init, *cond, *step, *body; }    for_stmt;
        struct { Node *expr; }                         return_stmt;
        struct { Node **args; int argc; }              print_stmt;
        struct { char *name; }                         input_stmt;
        struct { Node *expr; }                         expr_stmt;
        struct { TokenType op; Node *left, *right; }   binary;
        struct { TokenType op; Node *operand; }        unary;
        struct { char *name; Node *value; }            assign;
        struct { char *name; Node **args; int argc; }  call;
        struct { double value; }                       num;
        struct { char *value; }                        str;
        struct { char *name; }                         variable;
    } as;
};

Node *node_new(NodeType type, int line);
void  node_add_child(Node ***list, int *count, int *cap, Node *child);
void  ast_arena_free_all(void);
void  ast_arena_reset(void);

char *ast_to_string(Node *root);

#endif /* BNLANG_AST_H */
