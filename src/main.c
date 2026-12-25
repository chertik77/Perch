#include <libproc.h>
#include <stdio.h>
#include <stdlib.h>

static int print_process(pid_t pid)
{
  struct proc_bsdinfo info;

  int bytes = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &info, sizeof(info));

  if (bytes > 0)
  {
    // Some names of the processes can be empty
    char *name = info.pbi_name[0] != '\0' ? info.pbi_name : info.pbi_comm;

    printf("%7d  %s\n", pid, name);
    return EXIT_SUCCESS;
  }

  struct proc_bsdshortinfo short_info;

  bytes = proc_pidinfo(pid, PROC_PIDT_SHORTBSDINFO, 0, &short_info,
                       sizeof(short_info));

  if (bytes > 0)
  {
    printf("%7d  %s\n", pid, short_info.pbsi_comm);
    return EXIT_SUCCESS;
  }

  return -1;
}

int main(void)
{
  // sizeof gives an unsigned size_t; keep it as an int once so the math
  // below never mixes signed and unsigned numbers.
  int pid_size = sizeof(pid_t);

  int bytes_needed = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);

  if (bytes_needed <= 0)
  {
    perror("proc_listpids");
    return EXIT_FAILURE;
  }

  // Bytes needed plus new possible processes
  int capacity = (bytes_needed / pid_size) + 64;

  pid_t *pids = calloc(capacity, sizeof(pid_t));

  if (pids == NULL)
  {
    perror("calloc");
    return EXIT_FAILURE;
  }

  int bytes_filled = proc_listpids(PROC_ALL_PIDS, 0, pids, capacity * pid_size);

  if (bytes_filled <= 0)
  {
    perror("proc_listpids");
    free(pids);
    return EXIT_FAILURE;
  }

  int count = bytes_filled / pid_size;

  int skipped = 0;

  printf("%7s  %s\n", "PID", "NAME");

  for (int i = 0; i < count; i++)
  {
    if (print_process(pids[i]) != 0)
    {
      skipped++;
    }
  }

  printf("%d processes, %d skipped\n", count, skipped);

  free(pids);
  return EXIT_SUCCESS;
}
