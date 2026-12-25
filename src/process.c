#include "process.h"

#include <stdlib.h>

#include "platform/platform.h"

void process_list_refresh(ProcessList *list, unsigned long long elapsed_ns)
{
  for (int i = 0; i < list->count; i++)
  {
    Process *process = &list->items[i];
    bool had_usage = process->has_usage;
    unsigned long long previous_ns = process->cpu_time_ns;

    platform_read_usage(process);

    process->has_cpu_percent = false;

    if (had_usage && process->has_usage &&
        process->cpu_time_ns >= previous_ns && elapsed_ns > 0)
    {
      double used_ns = (double)(process->cpu_time_ns - previous_ns);

      process->has_cpu_percent = true;
      process->cpu_percent = 100.0 * used_ns / (double)elapsed_ns;
    }
  }
}

void process_list_free(ProcessList *list)
{
  free(list->items);
  list->items = NULL;
  list->count = 0;
}
