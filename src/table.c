#include "table.h"

#include <stdio.h>

#include "format.h"

void table_print(const ProcessList *list)
{
  printf("%7s  %6s  %8s  %s\n", "PID", "CPU%", "MEMORY", "NAME");

  for (int i = 0; i < list->count; i++)
  {
    const Process *process = &list->items[i];
    char cpu[16] = "-";
    char memory[16] = "-";

    if (process->has_cpu_percent)
    {
      snprintf(cpu, sizeof(cpu), "%.1f", process->cpu_percent);
    }

    if (process->has_usage)
    {
      format_bytes(process->memory_bytes, memory, sizeof(memory));
    }

    printf("%7d  %6s  %8s  %s\n", process->pid, cpu, memory, process->name);
  }

  printf("%d processes\n", list->count);
}
