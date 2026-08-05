#ifndef BNLANG_SEMANTIC_H
#define BNLANG_SEMANTIC_H

#include "ast.h"
#include "error.h"

void semantic_analyze(Node *ast, ErrorList *errors);

void semantic_reset(void);

#endif /* BNLANG_SEMANTIC_H */
