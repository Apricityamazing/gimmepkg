#define _POSIX_C_SOURCE 200809L
#include <config.h>
#include <dirent.h>
#include <fetch.h>
#include <packaging.h>
#include <run.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int build_package(pkg *package) {
  char work_dir[256];
  char src_dir[512];
  char pkg_dir[512];
  char tarball[1024];
  // /tmp/gimmepkg/pkg-name
  snprintf(work_dir, sizeof(work_dir), "%s/%s", WORK, package->name);
  // /tmp/gimmepkg/pkg-name/src
  snprintf(src_dir, sizeof(src_dir), "%s/src", work_dir);
  // /tmp/gimmepkg/pkg-name/pkg
  snprintf(pkg_dir, sizeof(pkg_dir), "%s/pkg", work_dir);
  // /tmp/gimmepkg/pkg-name/src/pkg-version.tar.gz
  snprintf(tarball, sizeof(tarball), "%s/%s", src_dir,
           strrchr(package->source, '/') + 1);
  char *clean[] = {"rm", "-rf", work_dir, NULL};
  char *make_dirs[] = {"mkdir", "-p", src_dir, pkg_dir, NULL};

  if (run(NULL, clean) != 0 || run(NULL, make_dirs) != 0) {
    return -1;
  }

  printf("%s\n", tarball);
  if (fetch(package->source, src_dir) != 0) {
    return -1;
  }

  char *extract[] = {"tar", "-xf", tarball, NULL};
  if (run(src_dir, extract) != 0) {
    return -1;
  }

  char command[1024 * 32];
  snprintf(command, sizeof(command), "set -e; . %s/%s/Pkgfile; build", PORTS,
           package->name);
  setenv("SRC", src_dir, 1);
  setenv("PKG", pkg_dir, 1);
  char *script[] = {"sh", "-c", command, NULL};

  return run(src_dir, script);
}
