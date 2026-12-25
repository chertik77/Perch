#include <libproc.h>
#include <stdio.h>
#include <stdlib.h>

// Turns a byte count into short text like "512B", "4.0K" or "1.5G"
static void format_bytes(unsigned long long bytes, char *out, size_t out_size)
{
  const char *units = "BKMGT";
  double value = (double)bytes;
  int unit = 0;

  while (value >= 1024 && unit < 4)
  {
    value = value / 1024;
    unit++;
  }

  if (unit == 0)
  {
    snprintf(out, out_size, "%lluB", bytes);
  }
  else
  {
    snprintf(out, out_size, "%.1f%c", value, units[unit]);
  }
}

// Writes how much RAM the process uses into out, or "-" if macOS won't say
static void read_memory(pid_t pid, char *out, size_t out_size)
{
  struct proc_taskinfo task;

  int bytes = proc_pidinfo(pid, PROC_PIDTASKINFO, 0, &task, sizeof(task));

  if (bytes > 0)
  {
    format_bytes(task.pti_resident_size, out, out_size);
  }
  else
  {
    snprintf(out, out_size, "-");
  }
}

static int print_process(pid_t pid)
{
  char memory[16];

  read_memory(pid, memory, sizeof(memory));

  struct proc_bsdinfo info;

  int bytes = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &info, sizeof(info));

  if (bytes > 0)
  {
    // Some names of the processes can be empty
    char *name = info.pbi_name[0] != '\0' ? info.pbi_name : info.pbi_comm;

    printf("%7d  %8s  %s\n", pid, memory, name);
    return EXIT_SUCCESS;
  }

  struct proc_bsdshortinfo short_info;

  bytes = proc_pidinfo(pid, PROC_PIDT_SHORTBSDINFO, 0, &short_info,
                       sizeof(short_info));

  if (bytes > 0)
  {
    printf("%7d  %8s  %s\n", pid, memory, short_info.pbsi_comm);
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

  printf("%7s  %8s  %s\n", "PID", "MEMORY", "NAME");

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
