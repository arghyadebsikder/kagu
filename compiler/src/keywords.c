#include "keywords.h"
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

typedef struct {
    const char *text;
    TokenType type;
} KeywordAlias;

static const KeywordAlias ALIASES[] = {
    {"shongkha", T_TYPE_INT},
    {"songkha", T_TYPE_INT},
    {"sonkha", T_TYPE_INT},
    
    {"doshomik", T_TYPE_FLOAT},
    {"doshmik", T_TYPE_FLOAT},
    
    {"lekha", T_TYPE_STR},
    
    {"okkhor", T_TYPE_CHAR},
    {"okhor", T_TYPE_CHAR},
    {"akkhor", T_TYPE_CHAR},
    
    {"dekhao", T_PRINT},
    {"dekhaw", T_PRINT},
    
    {"nao", T_INPUT},
    {"neo", T_INPUT},
    
    {"jodi", T_IF},
    {"zodi", T_IF},
    
    {"nahole", T_ELSE},
    {"nahle", T_ELSE},
    {"na hole", T_ELSE},
    
    {"jotokkhon", T_WHILE},
    {"jotokhon", T_WHILE},
    
    {"chalao", T_FOR},
    {"chalaw", T_FOR},
    
    {"kaj", T_FUNC},
    
    {"ferot", T_RETURN},
    {"firot", T_RETURN},
    
    {"thamo", T_BREAK},
    {"thamao", T_BREAK},
    
    {"sotti", T_TRUE},
    
    {"mittha", T_FALSE},
    {"mitthya", T_FALSE},
    
    {"ebong", T_AND},
    {"abong", T_AND},
    
    {"tasara", T_OR},
    {"tachara", T_OR},
    
    {"ulto", T_BANG},
    {"ulta", T_BANG},
    
    {"sorbochho", T_ARRSIZE},
    {"sorbocho", T_ARRSIZE},
    {"sorbochcho", T_ARRSIZE},
    
    {"pointer", T_POINTER},
    {"pointar", T_POINTER},
    
    {"erthikana", T_ADDR},
    {"thikana", T_ADDR},
    
    {"erman", T_DEREF},
    {"man", T_DEREF},
    
    {"faka", T_NULL},
    {"fanka", T_NULL},
    {"lomba", T_LENGTH},
    {"ghor", T_PRECISION}
};
static const int NUM_ALIASES = sizeof(ALIASES) / sizeof(ALIASES[0]);

typedef struct {
    const char *text;
    TokenType type;
    const char *c_output;
} CanonicalKeyword;

static const CanonicalKeyword CANONICAL[] = {
    {"shongkha", T_TYPE_INT, "int"},
    {"doshomik", T_TYPE_FLOAT, "float"},
    {"lekha", T_TYPE_STR, "char[100]"},
    {"okkhor", T_TYPE_CHAR, "char"},
    {"dekhao", T_PRINT, "printf"},
    {"nao", T_INPUT, "scanf"},
    {"jodi", T_IF, "if"},
    {"nahole", T_ELSE, "else"},
    {"jotokkhon", T_WHILE, "while"},
    {"chalao", T_FOR, "for"},
    {"kaj", T_FUNC, ""},
    {"ferot", T_RETURN, "return"},
    {"thamo", T_BREAK, "break"},
    {"sotti", T_TRUE, "1"},
    {"mittha", T_FALSE, "0"},
    {"ebong", T_AND, "&&"},
    {"tasara", T_OR, "||"},
    {"ulto", T_BANG, "!"},
    {"sorbochho", T_ARRSIZE, ""},
    {"pointer", T_POINTER, "*"},
    {"erthikana", T_ADDR, "&"},
    {"erman", T_DEREF, "*"},
    {"faka", T_NULL, "NULL"},
    {"lomba", T_LENGTH, ""},
    {"ghor", T_PRECISION, ""}
};
static const int NUM_CANONICAL = sizeof(CANONICAL) / sizeof(CANONICAL[0]);

TokenType keyword_lookup(const char *word) {
    for (int i = 0; i < NUM_ALIASES; i++) {
        if (strcmp(ALIASES[i].text, word) == 0) {
            return ALIASES[i].type;
        }
    }
    return T_IDENT;
}

static int min3(int a, int b, int c) {
    int m = a < b ? a : b;
    return m < c ? m : c;
}

int levenshtein(const char *a, const char *b) {
    int len_a = strlen(a);
    int len_b = strlen(b);
    
    int *v0 = malloc((len_b + 1) * sizeof(int));
    int *v1 = malloc((len_b + 1) * sizeof(int));
    
    for (int i = 0; i <= len_b; i++) {
        v0[i] = i;
    }
    
    for (int i = 0; i < len_a; i++) {
        v1[0] = i + 1;
        for (int j = 0; j < len_b; j++) {
            int deletionCost = v0[j + 1] + 1;
            int insertionCost = v1[j] + 1;
            int substitutionCost = (a[i] == b[j]) ? v0[j] : v0[j] + 1;
            v1[j + 1] = min3(deletionCost, insertionCost, substitutionCost);
        }
        for (int j = 0; j <= len_b; j++) {
            v0[j] = v1[j];
        }
    }
    
    int result = v0[len_b];
    free(v0);
    free(v1);
    
    return result;
}

const char *keyword_suggest(const char *word) {
    if (strlen(word) < 3) {
        return NULL;
    }
    
    const char *best_match = NULL;
    int min_dist = 3; /* we only care about distance 1 or 2 */
    
    for (int i = 0; i < NUM_CANONICAL; i++) {
        int dist = levenshtein(CANONICAL[i].text, word);
        if (dist < min_dist) {
            min_dist = dist;
            best_match = CANONICAL[i].text;
        }
    }
    
    if (min_dist <= 2) {
        return best_match;
    }
    
    return NULL;
}

const char *keyword_to_c(TokenType t) {
    for (int i = 0; i < NUM_CANONICAL; i++) {
        if (CANONICAL[i].type == t) {
            return CANONICAL[i].c_output;
        }
    }
    return "";
}
