#define _POSIX_C_SOURCE 200809L
#include <config.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <packaging.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void read_line(FILE *file, char *buffer, int size) {
  buffer[0] = '\0';
  if (fgets(buffer, size, file) != NULL) {
    buffer[strcspn(buffer, "\n")] = '\0';
  }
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

int remove_package(char *name) {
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

int install_package(pkg *package) {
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

int load_package(char *name, pkg *package) {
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
