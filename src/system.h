#ifndef PROCESSIK_SYSTEM_H
#define PROCESSIK_SYSTEM_H

typedef struct SystemStats
{
  unsigned long long cpu_busy_ticks;
  unsigned long long cpu_total_ticks;
  unsigned long long memory_used_bytes;
  unsigned long long memory_total_bytes;
  int cpu_count;
} SystemStats;

double system_cpu_percent(const SystemStats *before, const SystemStats *after);

#endif
