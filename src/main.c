#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define NAME "gimmepkg"
#define PORTS "/usr/ports"
#define WORK "/tmp/gimmepkg"
#define DB "/var/lib/gimmepkg"

typedef struct {
  char name[64];
  char version[32];
  char source[512];
  char depends[512];
} pkg;

static void usage(void) {
  fprintf(stderr, "Usage: %s -['i' or 'r'] [PACKAGE]\n", NAME);
}

static int copy_file(char *from, char *to, mode_t mode) {
  int input = open(from, O_RDONLY);
  if (input < 0) {
    return -1;
  }
  unlink(to);
  int output = open(to, O_WRONLY | O_CREAT, mode);
  if (output < 0) {
    close(input);
    return -1;
  }
  char buffer[64 * 1024];
  ssize_t count;
  while ((count = read(input, buffer, sizeof(buffer))) > 0) {
    if (write(output, buffer, count) != count) {
      count = -1;
      break;
    }
  }
  fchmod(output, mode);
  close(input);
  close(output);

  return count < 0 ? -1 : 0;
}

static int copy_link(char *from, char *to) {
  char target[1024];
  ssize_t length = readlink(from, target, sizeof(target) - 1);
  if (length < 0) {
    return -1;
  }
  target[length] = '\0';
  unlink(to);
  return symlink(target, to);
}

static int install_tree(char *staging, char *path, FILE *manifest) {
  char dir_path[1024];
  snprintf(dir_path, sizeof(dir_path), "%s%s", staging, path);
  DIR *dir = opendir(dir_path);
  if (dir == NULL) {
    return -1;
  }
  int result = 0;
  struct dirent *entry;
  while (result == 0 && (entry = readdir(dir)) != NULL) {
    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
      continue;
    }
    char dest[1024];
    char from[2048];
    snprintf(dest, sizeof(dest), "%s/%s", path, entry->d_name);
    snprintf(from, sizeof(from), "%s%s", staging, dest);

    struct stat info;
    if (lstat(from, &info) < 0) {
      result = -1;
      break;
    }
    fprintf(manifest, "%s\n", dest);
    if (S_ISDIR(info.st_mode)) {
      mkdir(dest, info.st_mode);
      result = install_tree(staging, dest, manifest);
    } else if (S_ISLNK(info.st_mode)) {
      result = copy_link(from, dest);
    } else {
      result = copy_file(from, dest, info.st_mode);
    }
    if (result < 0) {
      perror(dest);
    }
  }
  closedir(dir);
  return result;
}

static int install_files(pkg *package) {
  char pkg_dir[256];
  char manifest_path[256];
  snprintf(pkg_dir, sizeof(pkg_dir), "%s/%s/pkg", WORK, package->name);
  snprintf(manifest_path, sizeof(manifest_path), "%s/%s", DB, package->name);
  mkdir(DB, 0755);
  FILE *manifest = fopen(manifest_path, "w");
  if (manifest == NULL) {
    if (errno == ENOENT) {
    }
    perror(manifest_path);
    return -1;
  }

  int result = install_tree(pkg_dir, "", manifest);
  fclose(manifest);
  return result;
}

static int remove_package(char *name) {
  char manifest_path[256];
  snprintf(manifest_path, sizeof(manifest_path), "%s/%s", DB, name);

  FILE *file = fopen(manifest_path, "r");
  if (file == NULL) {
    fprintf(stderr, "%s: package not installed.\n", name);
    return -1;
  }
  static char *paths[1 << 16];
  int count = 0;
  char line[1024];
  while (count < (1 << 16) && fgets(line, sizeof(line), file) != NULL) {
    line[strcspn(line, "\n")] = '\0';
    paths[count++] = strdup(line);
  }
  fclose(file);

  for (int i = count - 1; i >= 0; i--) {
    remove(paths[i]);
    free(paths[i]);
  }

  unlink(manifest_path);
  return 0;
}

static void read_line(FILE *file, char *buffer, int size) {
  buffer[0] = '\0';
  if (fgets(buffer, size, file) != NULL) {
    buffer[strcspn(buffer, "\n")] = '\0';
  }
}

static int pkg_load(char *name, pkg *package) {
  char command[1024];
  snprintf(command, sizeof(command),
           ". %s/%s/Pkgfile 2>/dev/null;"
           "echo \"$name\";"
           "echo \"$version\";"
           "echo \"${source[@]}\";"
           "echo \"${depends[@]}\"",
           PORTS, name);
  FILE *pipe = popen(command, "r");
  if (pipe == NULL) {
    return -1;
  }
  read_line(pipe, package->name, sizeof(package->name));
  read_line(pipe, package->version, sizeof(package->version));
  read_line(pipe, package->source, sizeof(package->source));
  read_line(pipe, package->depends, sizeof(package->depends));
  pclose(pipe);

  return package->name[0] == '\0' ? -1 : 0;
}

static int run(char *dir, char *argv[]) {
  pid_t pid = fork();
  if (pid < 0) {
    return -1;
  }
  if (pid == 0) {
    if (dir != NULL && chdir(dir) < 0) {
      perror(dir);
      _exit(127);
    }
    execvp(argv[0], argv);
    perror(argv[0]);
    _exit(127);
  }
  int status;
  waitpid(pid, &status, 0);
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static int fetch(char *source, char *tarball, char *dir) {
  FILE *local_tar;

  char *cp_argv[] = {"cp", source, ".", NULL};
  run(dir, cp_argv);
  if ((local_tar = fopen(tarball, "r")) == NULL) {
    char *curl_argv[] = {"curl", "-fL", "-#", "-O", source, NULL};
    return run(dir, curl_argv);
  } else {
    fclose(local_tar);
    return 0;
  }
}

static int build(pkg *package) {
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

  if (fetch(package->source, tarball, src_dir) != 0) {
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

static int build_and_install(char *package_name) {
  pkg package;
  if (pkg_load(package_name, &package) < 0) {
    fprintf(stderr, "%s: no such package\n", package_name);
    return 1;
  }

  printf("====> building %s %s\n", package.name, package.version);
  if (build(&package) != 0) {
    fprintf(stderr, "%s: build failed\n", package.name);
    return 1;
  }

  printf("====> installing %s %s\n", package.name, package.version);
  if (install_files(&package) != 0) {
    return 1;
  }
  return 0;
}

int main(int argc, char **argv) {
  int opt;
  bool install = false, remove = false;
  char *pkgname;
  opterr = 0;
  while ((opt = getopt(argc, argv, "i:r:")) != -1) {
    switch (opt) {
    case 'i':
      if (remove) {
        fprintf(stderr, "Combining options 'i' and 'r' is not allowed\n");
        usage();
        exit(EXIT_FAILURE);
      }
      pkgname = optarg;
      install = true;
      break;
    case 'r':
      if (install) {
        fprintf(stderr, "Combining options 'i' and 'r' is not allowed\n");
        usage();
        exit(EXIT_FAILURE);
      }
      pkgname = optarg;
      remove = true;
      break;
    case ':':
      fprintf(stderr, "Option -%c requires an argument\n", optopt);
      usage();
      break;
    default:
      fprintf(stderr, "%s: invalid option -- '%c'\n", NAME, optopt);
      usage();
      exit(EXIT_FAILURE);
      break;
    }
  }
  if (install) {
    build_and_install(pkgname) == 0 ? exit(EXIT_SUCCESS) : exit(EXIT_FAILURE);
  }
  if (remove) {
    remove_package(pkgname) == 0 ? exit(EXIT_SUCCESS) : exit(EXIT_FAILURE);
  }

  fprintf(stderr, "You must specify either 'i' or 'r'\n");
  usage();
  exit(EXIT_FAILURE);
}
