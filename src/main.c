#include <libproc.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
  int bytes_needed = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);

  if (bytes_needed <= 0)
  {
    perror("proc_listpids");
    return EXIT_FAILURE;
  }

  // Bytes needed plus new possible processes
  int capacity = bytes_needed / (int)sizeof(pid_t) + 64;

  pid_t *pids = malloc((size_t)capacity * sizeof(pid_t));

  if (pids == NULL)
  {
    perror("malloc");
    return EXIT_FAILURE;
  }

  int bytes_filled =
      proc_listpids(PROC_ALL_PIDS, 0, pids, capacity * (int)sizeof(pid_t));

  if (bytes_filled <= 0)
  {
    perror("proc_listpids");
    free(pids);
    return EXIT_FAILURE;
  }

  int count = bytes_filled / (int)sizeof(pid_t);

  for (int i = 0; i < count; i++)
  {
    printf("%d\n", pids[i]);
  }

  printf("%d processes\n", count);

  free(pids);
  return EXIT_SUCCESS;
}
