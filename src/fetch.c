#define _POSIX_C_SOURCE 200809L
#include <fetch.h>
#include <run.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CMP_PREFIX(str, prefix) strncmp(str, prefix, strlen(prefix)) == 0

/* This should classify the source passed in to
 * fetch as a remote URL or a local file */
static enum source_t classify_source(const char *source) {
  if (CMP_PREFIX(source, "http://") || CMP_PREFIX(source, "https://"))
    return SOURCE_URL;
  else if (CMP_PREFIX(source, "/")) {
    return SOURCE_LOCAL;
  } else {
    return SOURCE_NOT_SUPPORTED;
  }
}

int fetch(char *source, char *dir) {
  char *fetch_remote[] = {"curl", "-fL", "-#", "-O", source, NULL};
  char *fetch_local[] = {"cp", source, ".", NULL};
  switch (classify_source(source)) {
  case SOURCE_URL:
    return run(dir, fetch_remote);
    break;
  case SOURCE_LOCAL:
    return run(dir, fetch_local);
    break;
  case SOURCE_NOT_SUPPORTED:
    fprintf(stderr,
            "%s: Source must be an absolute path starting with /, or a "
            "remote url using the http or https protocol.",
            source);
    exit(EXIT_FAILURE);
    break;
  }
  return 0;
}
