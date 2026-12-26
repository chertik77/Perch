#include "history.h"

void history_push(History *history, double cpu_percent,
                  unsigned long long memory_bytes)
{
  int slot = (history->start + history->count) % HISTORY_SIZE;

  history->cpu_percent[slot] = cpu_percent;
  history->memory_bytes[slot] = memory_bytes;

  if (history->count < HISTORY_SIZE)
  {
    history->count++;
  }
  else
  {
    history->start = (history->start + 1) % HISTORY_SIZE;
  }
}

int history_slot(const History *history, int position)
{
  return (history->start + position) % HISTORY_SIZE;
}
