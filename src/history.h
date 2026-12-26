#ifndef PROCESSIK_HISTORY_H
#define PROCESSIK_HISTORY_H

#define HISTORY_SIZE        60
#define HISTORY_INTERVAL_MS 1500

typedef struct History
{
  double cpu_percent[HISTORY_SIZE];
  unsigned long long memory_bytes[HISTORY_SIZE];
  int start;
  int count;
} History;

void history_push(History *history, double cpu_percent,
                  unsigned long long memory_bytes);

int history_slot(const History *history, int position);

#endif
