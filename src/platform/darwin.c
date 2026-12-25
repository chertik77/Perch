#include <libproc.h>
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>

#include "platform/platform.h"

static mach_timebase_info_data_t timebase;

int platform_init(void)
{
  if (mach_timebase_info(&timebase) != KERN_SUCCESS)
  {
    return -1;
  }

  return 0;
}

static int read_name(pid_t pid, char *out, size_t out_size)
{
  struct proc_bsdinfo info;

  int bytes = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &info, sizeof(info));

  if (bytes > 0)
  {
    // Some names of the processes can be empty
    char *name = info.pbi_name[0] != '\0' ? info.pbi_name : info.pbi_comm;

    snprintf(out, out_size, "%s", name);
    return 0;
  }

  struct proc_bsdshortinfo short_info;

  bytes = proc_pidinfo(pid, PROC_PIDT_SHORTBSDINFO, 0, &short_info,
                       sizeof(short_info));

  if (bytes > 0)
  {
    snprintf(out, out_size, "%s", short_info.pbsi_comm);
    return 0;
  }

  return -1;
}

void platform_read_usage(Process *process)
{
  struct proc_taskinfo task;

  int bytes =
      proc_pidinfo(process->pid, PROC_PIDTASKINFO, 0, &task, sizeof(task));

  if (bytes <= 0)
  {
    process->has_usage = false;
    return;
  }

  unsigned long long ticks = task.pti_total_user + task.pti_total_system;

  process->has_usage = true;
  process->cpu_time_ns = ticks * timebase.numer / timebase.denom;
  process->memory_bytes = task.pti_resident_size;
}

int platform_list_processes(ProcessList *list)
{
  int pid_size = sizeof(pid_t);

  int bytes_needed = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);

  if (bytes_needed <= 0)
  {
    return -1;
  }

  // Bytes needed plus new possible processes
  int capacity = (bytes_needed / pid_size) + 64;

  pid_t *pids = calloc(capacity, sizeof(pid_t));

  if (pids == NULL)
  {
    return -1;
  }

  int bytes_filled = proc_listpids(PROC_ALL_PIDS, 0, pids, capacity * pid_size);

  if (bytes_filled <= 0)
  {
    free(pids);
    return -1;
  }

  int count = bytes_filled / pid_size;

  list->items = calloc(count, sizeof(Process));
  list->count = 0;

  if (list->items == NULL)
  {
    free(pids);
    return -1;
  }

  for (int i = 0; i < count; i++)
  {
    Process *process = &list->items[list->count];

    process->pid = pids[i];

    if (read_name(pids[i], process->name, sizeof(process->name)) != 0)
    {
      continue;
    }

    platform_read_usage(process);
    list->count++;
  }

  free(pids);
  return 0;
}
