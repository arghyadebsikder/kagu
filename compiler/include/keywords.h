#ifndef BNLANG_KEYWORDS_H
#define BNLANG_KEYWORDS_H

#include "token.h"

TokenType   keyword_lookup(const char *word);
const char *keyword_suggest(const char *word);
const char *keyword_to_c(TokenType t);
int         levenshtein(const char *a, const char *b);

#endif /* BNLANG_KEYWORDS_H */
