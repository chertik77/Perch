#include <libproc.h>
#include <mach/mach.h>
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/proc.h>
#include <sys/sysctl.h>
#include <unistd.h>

#include "platform/platform.h"

static mach_timebase_info_data_t timebase;
static mach_port_t host;
static unsigned long long page_size;
static unsigned long long memory_total;
static int cpu_count;

int platform_init(void)
{
  if (mach_timebase_info(&timebase) != KERN_SUCCESS)
  {
    return -1;
  }

  size_t length = sizeof(memory_total);

  if (sysctlbyname("hw.memsize", &memory_total, &length, NULL, 0) != 0)
  {
    return -1;
  }

  vm_size_t host_page = 0;

  host = mach_host_self();

  if (host_page_size(host, &host_page) != KERN_SUCCESS)
  {
    return -1;
  }

  page_size = host_page;
  cpu_count = (int)sysconf(_SC_NPROCESSORS_ONLN);
  return 0;
}

static char state_from_status(unsigned int status)
{
  if (status == SSTOP)
  {
    return 'T';
  }

  if (status == SZOMB)
  {
    return 'Z';
  }

  return '?';
}

static int read_name(pid_t pid, Process *process)
{
  struct proc_bsdinfo info;

  int bytes = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &info, sizeof(info));

  if (bytes > 0)
  {
    // Some names of the processes can be empty
    char *name = info.pbi_name[0] != '\0' ? info.pbi_name : info.pbi_comm;

    snprintf(process->name, sizeof(process->name), "%s", name);
    process->state = state_from_status(info.pbi_status);
    return 0;
  }

  struct proc_bsdshortinfo short_info;

  bytes = proc_pidinfo(pid, PROC_PIDT_SHORTBSDINFO, 0, &short_info,
                       sizeof(short_info));

  if (bytes > 0)
  {
    snprintf(process->name, sizeof(process->name), "%s", short_info.pbsi_comm);
    process->state = state_from_status(short_info.pbsi_status);
    return 0;
  }

  return -1;
}

static void read_usage(Process *process)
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

  if (process->state == '?')
  {
    process->state = task.pti_numrunning > 0 ? 'R' : 'S';
  }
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

    if (read_name(pids[i], process) != 0)
    {
      continue;
    }

    read_usage(process);
    list->count++;
  }

  free(pids);
  return 0;
}

int platform_read_system(SystemStats *stats)
{
  host_cpu_load_info_data_t load;
  mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;

  if (host_statistics(host, HOST_CPU_LOAD_INFO, (host_info_t)&load, &count) !=
      KERN_SUCCESS)
  {
    return -1;
  }

  unsigned long long busy = (unsigned long long)load.cpu_ticks[CPU_STATE_USER] +
                            load.cpu_ticks[CPU_STATE_SYSTEM] +
                            load.cpu_ticks[CPU_STATE_NICE];

  stats->cpu_busy_ticks = busy;
  stats->cpu_total_ticks = busy + load.cpu_ticks[CPU_STATE_IDLE];

  vm_statistics64_data_t vm;

  count = HOST_VM_INFO64_COUNT;

  if (host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&vm, &count) !=
      KERN_SUCCESS)
  {
    return -1;
  }

  unsigned long long app_pages =
      (unsigned long long)vm.internal_page_count - vm.purgeable_count;
  unsigned long long used_pages =
      app_pages + vm.wire_count + vm.compressor_page_count;

  stats->memory_used_bytes = used_pages * page_size;
  stats->memory_total_bytes = memory_total;
  stats->cpu_count = cpu_count;
  return 0;
}
