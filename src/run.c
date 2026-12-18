#define _POSIX_C_SOURCE 200809L
#include <run.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int run(char *dir, char *argv[]) {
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
