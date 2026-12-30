#ifndef BNLANG_CC_DETECT_H
#define BNLANG_CC_DETECT_H

/* Returns the detected C compiler command, or NULL if none found.
 * Candidate order per TRD v2 §9.3:
 *   - Windows: $KAGU_CC, gcc, clang, cc
 *   - Unix:    $KAGU_CC, cc, gcc, clang
 * Results are cached in a static for the process lifetime. */
const char *cc_find(void);

/* Returns a human-friendly compiler name derived from cmd (e.g. "gcc", "clang", "cc"). */
const char *cc_name(const char *cmd);

/* Returns the root temporary directory that kagu will use. */
const char *cc_temp_dir(void);

/* Resets the cached detection result (used for tests). */
void cc_reset(void);

#endif /* BNLANG_CC_DETECT_H */
