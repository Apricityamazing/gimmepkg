#define _POSIX_C_SOURCE 200809L
#define OPTPARSE_IMPLEMENTATION
#include <optparse.h>

#include <build.h>
#include <config.h>
#include <dirent.h>
#include <fcntl.h>
#include <fetch.h>
#include <packaging.h>
#include <run.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static void usage(void) {
  fprintf(stderr, "Usage: %s -['i' or 'r'] [PACKAGE]\n", NAME);
}

static int build_and_install(char *package_name) {
  pkg package;
  if (load_package(package_name, &package) < 0) {
    fprintf(stderr, "%s: no such package\n", package_name);
    return 1;
  }

  printf("====> building %s %s\n", package.name, package.version);
  if (build_package(&package) != 0) {
    fprintf(stderr, "%s: build failed\n", package.name);
    return 1;
  }

  printf("====> installing %s %s\n", package.name, package.version);
  if (install_package(&package) != 0) {
    return 1;
  }
  return 0;
}

int main(int argc, char **argv) {

  struct optparse_long longopts[] = {
      {"install", 'i', OPTPARSE_NONE},
      {"remove", 'r', OPTPARSE_NONE},
      {0},
  };

  bool install = false, remove = false;

  int opt;
  struct optparse options;

  optparse_init(&options, argv);
  while ((opt = optparse_long(&options, longopts, NULL)) != -1) {
    switch (opt) {
    case 'i':
      if (remove) {
        fprintf(stderr, "Combining options 'i' and 'r' is not allowed\n");
        usage();
        exit(EXIT_FAILURE);
      }
      install = true;
      break;
    case 'r':
      if (install) {
        fprintf(stderr, "Combining options 'i' and 'r' is not allowed\n");
        usage();
        exit(EXIT_FAILURE);
      }
      remove = true;
      break;
    case '?':
      fprintf(stderr, "%s: %s\n", NAME, options.errmsg);
      usage();
      exit(EXIT_FAILURE);
      break;
    }
  }

  if (!install && !remove) {
    fprintf(stderr, "You must specify either 'i' or 'r'\n");
    usage();
    exit(EXIT_FAILURE);
  }

  char *pkgname;
  while ((pkgname = optparse_arg(&options))) {
    if (install) {
      if ((build_and_install(pkgname)) == 0) {
        printf("Installed %s\n", pkgname);
        continue;
      } else {
        exit(EXIT_FAILURE);
      }
    }
    if (remove) {
      if ((remove_package(pkgname)) == 0) {
        printf("Removed %s\n", pkgname);
      } else {
        exit(EXIT_FAILURE);
      }
    }
  }
  exit(EXIT_SUCCESS);
}
