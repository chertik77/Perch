#include <libproc.h>
#include <mach/mach_time.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct CpuSample
{
  bool available;
  unsigned long long ticks;
} CpuSample;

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

static CpuSample read_cpu(pid_t pid)
{
  CpuSample sample = {false, 0};
  struct proc_taskinfo task;

  int bytes = proc_pidinfo(pid, PROC_PIDTASKINFO, 0, &task, sizeof(task));

  if (bytes > 0)
  {
    sample.available = true;
    sample.ticks = task.pti_total_user + task.pti_total_system;
  }

  return sample;
}

static void format_cpu(CpuSample before, CpuSample after,
                       unsigned long long elapsed, char *out, size_t out_size)
{
  if (!before.available || !after.available || after.ticks < before.ticks)
  {
    snprintf(out, out_size, "-");
    return;
  }

  double used = (double)(after.ticks - before.ticks);
  double percent = 100.0 * used / (double)elapsed;

  snprintf(out, out_size, "%.1f", percent);
}

static int print_process(pid_t pid, const char *cpu)
{
  char memory[16];

  read_memory(pid, memory, sizeof(memory));

  struct proc_bsdinfo info;

  int bytes = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &info, sizeof(info));

  if (bytes > 0)
  {
    // Some names of the processes can be empty
    char *name = info.pbi_name[0] != '\0' ? info.pbi_name : info.pbi_comm;

    printf("%7d  %6s  %8s  %s\n", pid, cpu, memory, name);
    return EXIT_SUCCESS;
  }

  struct proc_bsdshortinfo short_info;

  bytes = proc_pidinfo(pid, PROC_PIDT_SHORTBSDINFO, 0, &short_info,
                       sizeof(short_info));

  if (bytes > 0)
  {
    printf("%7d  %6s  %8s  %s\n", pid, cpu, memory, short_info.pbsi_comm);
    return EXIT_SUCCESS;
  }

  return -1;
}

int main(void)
{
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

  CpuSample *first = calloc(count, sizeof(CpuSample));

  if (first == NULL)
  {
    perror("calloc");
    free(pids);
    return EXIT_FAILURE;
  }

  unsigned long long started = mach_absolute_time();

  for (int i = 0; i < count; i++)
  {
    first[i] = read_cpu(pids[i]);
  }

  sleep(1);

  unsigned long long elapsed = mach_absolute_time() - started;

  int skipped = 0;

  printf("%7s  %6s  %8s  %s\n", "PID", "CPU%", "MEMORY", "NAME");

  for (int i = 0; i < count; i++)
  {
    char cpu[16];

    format_cpu(first[i], read_cpu(pids[i]), elapsed, cpu, sizeof(cpu));

    if (print_process(pids[i], cpu) != 0)
    {
      skipped++;
    }
  }

  printf("%d processes, %d skipped\n", count, skipped);

  free(first);
  free(pids);
  return EXIT_SUCCESS;
}
