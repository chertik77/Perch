#include "system.h"

double system_cpu_percent(const SystemStats *before, const SystemStats *after)
{
  if (after->cpu_total_ticks <= before->cpu_total_ticks ||
      after->cpu_busy_ticks < before->cpu_busy_ticks)
  {
    return 0.0;
  }

  double busy = (double)(after->cpu_busy_ticks - before->cpu_busy_ticks);
  double total = (double)(after->cpu_total_ticks - before->cpu_total_ticks);

  return 100.0 * busy / total;
}
