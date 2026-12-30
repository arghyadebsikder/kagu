#include "keywords.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

void test_keyword_lookup() {
    assert(keyword_lookup("jodi") == T_IF);
    assert(keyword_lookup("zodi") == T_IF);
    assert(keyword_lookup("shongkha") == T_TYPE_INT);
    assert(keyword_lookup("songkha") == T_TYPE_INT);
    assert(keyword_lookup("total") == T_IDENT);
    assert(keyword_lookup("jdi") == T_IDENT);
    assert(keyword_lookup("dekhaoo") == T_IDENT);
    assert(keyword_lookup("x") == T_IDENT);
    assert(keyword_lookup("na hole") == T_ELSE);
    assert(keyword_lookup("ebong") == T_AND);
    assert(keyword_lookup("abong") == T_AND);
    assert(keyword_lookup("tasara") == T_OR);
    assert(keyword_lookup("tachara") == T_OR);
    assert(keyword_lookup("ulto") == T_BANG);
    assert(keyword_lookup("ulta") == T_BANG);
    assert(keyword_lookup("okkhor") == T_TYPE_CHAR);
    assert(keyword_lookup("okhor") == T_TYPE_CHAR);
    assert(keyword_lookup("akkhor") == T_TYPE_CHAR);
    assert(keyword_lookup("ghor") == T_PRECISION);
    printf("test_keyword_lookup passed\n");
}

void test_keyword_suggest() {
    assert(keyword_suggest("total") == NULL);
    
    const char *sugg1 = keyword_suggest("jdi");
    assert(sugg1 != NULL && strcmp(sugg1, "jodi") == 0);
    
    const char *sugg2 = keyword_suggest("dekhaoo");
    assert(sugg2 != NULL && strcmp(sugg2, "dekhao") == 0);
    
    assert(keyword_suggest("x") == NULL);
    
    const char *sugg3 = keyword_suggest("songkha");
    /* songkha dist to shongkha is 1 ('h' missing). So it should suggest shongkha. */
    assert(sugg3 != NULL && strcmp(sugg3, "shongkha") == 0);

    const char *sugg4 = keyword_suggest("ebng");
    assert(sugg4 != NULL && strcmp(sugg4, "ebong") == 0);

    const char *sugg5 = keyword_suggest("okkor");
    assert(sugg5 != NULL && strcmp(sugg5, "okkhor") == 0);

    const char *sugg6 = keyword_suggest("okkhora");
    assert(sugg6 != NULL && strcmp(sugg6, "okkhor") == 0);

    const char *sugg7 = keyword_suggest("ghor");
    assert(sugg7 != NULL && strcmp(sugg7, "ghor") == 0);

    printf("test_keyword_suggest passed\n");
}

void test_keyword_to_c() {
    assert(strcmp(keyword_to_c(T_TYPE_INT), "int") == 0);
    assert(strcmp(keyword_to_c(T_TYPE_CHAR), "char") == 0);
    assert(strcmp(keyword_to_c(T_PRINT), "printf") == 0);
    assert(strcmp(keyword_to_c(T_FUNC), "") == 0);
    assert(strcmp(keyword_to_c(T_AND), "&&") == 0);
    assert(strcmp(keyword_to_c(T_OR), "||") == 0);
    assert(strcmp(keyword_to_c(T_BANG), "!") == 0);
    assert(strcmp(keyword_to_c(T_PRECISION), "") == 0);
    printf("test_keyword_to_c passed\n");
}

void test_levenshtein() {
    assert(levenshtein("kitten", "sitting") == 3);
    assert(levenshtein("jodi", "jdi") == 1);
    assert(levenshtein("dekhao", "dekhaoo") == 1);
    printf("test_levenshtein passed\n");
}

int main() {
    test_keyword_lookup();
    test_keyword_suggest();
    test_keyword_to_c();
    test_levenshtein();
    printf("All keyword tests passed.\n");
    return 0;
}
