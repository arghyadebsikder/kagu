#ifdef __EMSCRIPTEN__
  #include <emscripten/emscripten.h>
#else
  #define EMSCRIPTEN_KEEPALIVE
#endif
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

EMSCRIPTEN_KEEPALIVE char *spike_echo(const char *input) {
    char *out = malloc(strlen(input) + 64);
    sprintf(out, "{\"ok\":true,\"echo\":\"%s\",\"len\":%zu}", input, strlen(input));
    return out;
}
EMSCRIPTEN_KEEPALIVE void spike_free(char *p) { free(p); }
