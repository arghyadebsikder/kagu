#if !defined(_WIN32) && !defined(__APPLE__)
#define _POSIX_C_SOURCE 200809L
#endif

#include "cc_detect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static void test_cc_name(void) {
    assert(strcmp(cc_name("gcc"), "gcc") == 0);
    assert(strcmp(cc_name("clang"), "clang") == 0);
    assert(strcmp(cc_name("cc"), "cc") == 0);
    assert(strcmp(cc_name("/usr/bin/gcc-11"), "gcc") == 0);
    assert(strcmp(cc_name("/opt/llvm/bin/clang-14"), "clang") == 0);
    assert(strcmp(cc_name("C:\\Program Files\\TDM-GCC\\bin\\gcc.exe"), "gcc") == 0);
    assert(strcmp(cc_name("custom_compiler"), "custom_compiler") == 0);
    assert(strcmp(cc_name(NULL), "none") == 0);
    printf("test_cc_name passed\n");
}

static void test_cc_temp_dir(void) {
    const char *tmp = cc_temp_dir();
    assert(tmp != NULL);
    assert(strlen(tmp) > 0);
    printf("test_cc_temp_dir passed (%s)\n", tmp);
}

static void test_cc_find_default(void) {
    cc_reset();
    const char *cc = cc_find();
    assert(cc != NULL);
    /* Calling again should return cached pointer */
    const char *cc2 = cc_find();
    assert(cc == cc2);
    printf("test_cc_find_default passed (found: %s)\n", cc);
}

static void test_cc_find_invalid_env_fallback(void) {
    cc_reset();
#ifdef _WIN32
    _putenv("KAGU_CC=definitely_not_a_compiler");
#else
    setenv("KAGU_CC", "definitely_not_a_compiler", 1);
#endif
    const char *cc = cc_find();
    /* Should fall through to system compiler rather than failing or returning nonsense */
    assert(cc != NULL);
    assert(strcmp(cc, "definitely_not_a_compiler") != 0);
    printf("test_cc_find_invalid_env_fallback passed (fell back to: %s)\n", cc);
}

static void test_cc_find_valid_env_override(void) {
    cc_reset();
#ifdef _WIN32
    _putenv("KAGU_CC=gcc");
#else
    setenv("KAGU_CC", "gcc", 1);
#endif
    const char *cc = cc_find();
    assert(cc != NULL);
    assert(strcmp(cc, "gcc") == 0);
    printf("test_cc_find_valid_env_override passed\n");

    /* Clear KAGU_CC for cleanliness */
#ifdef _WIN32
    _putenv("KAGU_CC=");
#else
    unsetenv("KAGU_CC");
#endif
    cc_reset();
}

int main(void) {
    test_cc_name();
    test_cc_temp_dir();
    test_cc_find_default();
    test_cc_find_invalid_env_fallback();
    test_cc_find_valid_env_override();
    printf("All cc_detect unit tests passed!\n");
    return 0;
}
