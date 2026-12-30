#include "cc_detect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>

static int probe_compiler(const char *cand) {
    if (!cand || cand[0] == '\0' || strlen(cand) > 500) {
        return 0;
    }
    char cmd[1024];
    /* On Windows cmd.exe, if command string contains quotes, wrap in an outer pair of quotes */
    if (cand[0] == '"') {
        snprintf(cmd, sizeof(cmd), "\"%s --version > NUL 2>&1\"", cand);
    } else if (strchr(cand, ' ') != NULL) {
        snprintf(cmd, sizeof(cmd), "\"\"%s\" --version > NUL 2>&1\"", cand);
    } else {
        snprintf(cmd, sizeof(cmd), "%s --version > NUL 2>&1", cand);
    }
    return (system(cmd) == 0);
}

static const char *s_default_candidates[] = { "gcc", "clang", "cc" };

#else
#include <sys/wait.h>

static int probe_compiler(const char *cand) {
    if (!cand || cand[0] == '\0' || strlen(cand) > 500) {
        return 0;
    }
    char cmd[1024];
    if (cand[0] == '"') {
        snprintf(cmd, sizeof(cmd), "%s --version > /dev/null 2>&1", cand);
    } else if (strchr(cand, ' ') != NULL) {
        snprintf(cmd, sizeof(cmd), "\"%s\" --version > /dev/null 2>&1", cand);
    } else {
        snprintf(cmd, sizeof(cmd), "%s --version > /dev/null 2>&1", cand);
    }
    int ret = system(cmd);
    return (ret != -1 && WIFEXITED(ret) && WEXITSTATUS(ret) == 0);
}

static const char *s_default_candidates[] = { "cc", "gcc", "clang" };

#endif

static const char *s_cached_cc = NULL;
static int s_probed = 0;
static char s_custom_cc_buf[512];

const char *cc_find(void) {
    if (s_probed) {
        return s_cached_cc;
    }
    s_probed = 1;

    /* 1. Try $KAGU_CC if set */
    const char *env_cc = getenv("KAGU_CC");
    if (env_cc && env_cc[0] != '\0') {
        if (probe_compiler(env_cc)) {
            snprintf(s_custom_cc_buf, sizeof(s_custom_cc_buf), "%s", env_cc);
            s_cached_cc = s_custom_cc_buf;
            return s_cached_cc;
        }
        /* If $KAGU_CC is invalid/nonsense, fall through to next candidate */
    }

    /* 2. Try platform-specific candidate list */
    size_t count = sizeof(s_default_candidates) / sizeof(s_default_candidates[0]);
    for (size_t i = 0; i < count; i++) {
        if (probe_compiler(s_default_candidates[i])) {
            s_cached_cc = s_default_candidates[i];
            return s_cached_cc;
        }
    }

    s_cached_cc = NULL;
    return NULL;
}

const char *cc_name(const char *cmd) {
    if (!cmd) {
        return "none";
    }
    if (strstr(cmd, "clang")) {
        return "clang";
    }
    if (strstr(cmd, "gcc")) {
        return "gcc";
    }
    if (strstr(cmd, "cc")) {
        return "cc";
    }
    return cmd;
}

const char *cc_temp_dir(void) {
    static char buf[512];
#ifdef _WIN32
    const char *t = getenv("TEMP");
    if (!t || t[0] == '\0') {
        t = getenv("TMP");
    }
    if (!t || t[0] == '\0') {
        t = "C:\\Temp";
    }
#else
    const char *t = getenv("TMPDIR");
    if (!t || t[0] == '\0') {
        t = "/tmp";
    }
#endif
    snprintf(buf, sizeof(buf), "%s", t);
    return buf;
}

void cc_reset(void) {
    s_cached_cc = NULL;
    s_probed = 0;
    s_custom_cc_buf[0] = '\0';
}
