#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static void
print_nolock(int argc, char **argv)
{
  int pid = getpid();

  for (int i = 1; i < argc; i++) {
    for (char *s = argv[i]; *s; s++) {
      printf("%d: arg %d, char '%c'\n", pid, i, *s);
    }
  }
}

static void
print_locked(int argc, char **argv, int m)
{
  int pid = getpid();

  for (int i = 1; i < argc; i++) {
    for (char *s = argv[i]; *s; s++) {
      mutex_lock(m);
      printf("%d: arg %d, char '%c'\n", pid, i, *s);
      mutex_unlock(m);
    }
  }
}

static void
child_work(int argc, char **argv, int m, int syncfd, int gofd)
{
  char c = 'x';

  print_nolock(argc, argv);

  if (write(syncfd, &c, 1) != 1) {
    printf("child: sync write failed\n");
    exit(1);
  }

  if (read(gofd, &c, 1) != 1) {
    printf("child: go read failed\n");
    exit(1);
  }

  print_locked(argc, argv, m);
  exit(0);
}

int
main(int argc, char **argv)
{
  int syncp[2], gop[2];
  int m, p1, p2;
  int got;
  char c;

  if (argc < 2) {
    printf("usage: mutex_test arg1 [arg2 ...]\n");
    exit(1);
  }

  m = mutex();
  if (m < 0) {
    printf("mutex creation failed\n");
    exit(1);
  }

  if (read(m, &c, 1) != -1)
    printf("ERROR: read(mutex) did not fail\n");
  if (write(m, "x", 1) != -1)
    printf("ERROR: write(mutex) did not fail\n");

  struct stat st;
  if (fstat(m, &st) != -1)
    printf("ERROR: fstat(mutex) did not fail\n");

  if (pipe(syncp) < 0 || pipe(gop) < 0) {
    printf("pipe failed\n");
    exit(1);
  }

  p1 = fork();
  if (p1 == 0) {
    close(syncp[0]);
    close(gop[1]);
    child_work(argc, argv, m, syncp[1], gop[0]);
  }

  p2 = fork();
  if (p2 == 0) {
    close(syncp[0]);
    close(gop[1]);
    child_work(argc, argv, m, syncp[1], gop[0]);
  }

  close(syncp[1]);
  close(gop[0]);

  got = 0;
  while (got < 2) {
    int n = read(syncp[0], &c, 1);
    if(n <= 0)
      break;
    got += n;
  }

  if (got != 2) {
    printf("barrier failed\n");
    exit(1);
  }

  if (write(gop[1], "go", 2) != 2) {
    printf("barrier release failed\n");
    exit(1);
  }

  wait(0);
  wait(0);

  close(syncp[0]);
  close(gop[1]);
  close(m);

  exit(0);
}
