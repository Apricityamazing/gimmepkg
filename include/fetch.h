#ifndef FETCH_H
#define FETCH_H
enum source_t {
  SOURCE_URL,
  SOURCE_LOCAL,
  SOURCE_NOT_SUPPORTED,
};

int fetch(char *source, char *dir);
#endif
