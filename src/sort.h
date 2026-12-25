#ifndef PROCESSIK_SORT_H
#define PROCESSIK_SORT_H

#include <stdbool.h>

#include "process.h"

typedef enum SortKey
{
  SORT_CPU,
  SORT_MEMORY,
  SORT_PID,
  SORT_NAME,
} SortKey;

bool sort_key_parse(const char *text, SortKey *key);

const char *sort_key_label(SortKey key);

SortKey sort_key_next(SortKey key);

void process_list_sort(ProcessList *list, SortKey key);

#endif
