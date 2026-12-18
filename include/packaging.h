#ifndef PACKAGING_H
#define PACKAGING_H
typedef struct {
  char name[64];
  char version[32];
  char source[512];
  char depends[512];
} pkg;

int load_package(char *name, pkg *package);
int install_package(pkg *package);
int remove_package(char *name);
#endif
