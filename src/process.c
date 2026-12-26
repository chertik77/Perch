#include "process.h"

#include <stdlib.h>

#include "sort.h"

static int compare_pid_key(const void *key, const void *element)
{
  const pid_t *pid = key;
  const Process *process = element;

  if (*pid < process->pid)
  {
    return -1;
  }

  if (*pid > process->pid)
  {
    return 1;
  }

  return 0;
}

void process_list_measure_cpu(ProcessList *current, ProcessList *previous,
                              unsigned long long elapsed_ns)
{
  process_list_sort(previous, SORT_PID);

  for (int i = 0; i < current->count; i++)
  {
    Process *process = &current->items[i];
    const Process *before =
        bsearch(&process->pid, previous->items, previous->count,
                sizeof(Process), compare_pid_key);

    process->has_cpu_percent = false;

    if (before != NULL)
    {
      process->history = before->history;
    }

    if (before != NULL && before->has_usage && process->has_usage &&
        process->cpu_time_ns >= before->cpu_time_ns && elapsed_ns > 0)
    {
      double used_ns = (double)(process->cpu_time_ns - before->cpu_time_ns);

      process->has_cpu_percent = true;
      process->cpu_percent = 100.0 * used_ns / (double)elapsed_ns;
      history_push(&process->history, process->cpu_percent,
                   process->memory_bytes);
    }
  }
}

void process_list_free(ProcessList *list)
{
  free(list->items);
  list->items = NULL;
  list->count = 0;
}
