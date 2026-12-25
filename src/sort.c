#include "sort.h"

#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef int (*Comparator)(const void *left, const void *right);

static int compare_pid(const void *left, const void *right)
{
  const Process *a = left;
  const Process *b = right;

  if (a->pid < b->pid)
  {
    return -1;
  }

  if (a->pid > b->pid)
  {
    return 1;
  }

  return 0;
}

static int compare_cpu(const void *left, const void *right)
{
  const Process *a = left;
  const Process *b = right;

  if (a->has_cpu_percent != b->has_cpu_percent)
  {
    return a->has_cpu_percent ? -1 : 1;
  }

  if (a->cpu_percent > b->cpu_percent)
  {
    return -1;
  }

  if (a->cpu_percent < b->cpu_percent)
  {
    return 1;
  }

  return compare_pid(left, right);
}

static int compare_memory(const void *left, const void *right)
{
  const Process *a = left;
  const Process *b = right;

  if (a->has_usage != b->has_usage)
  {
    return a->has_usage ? -1 : 1;
  }

  if (a->memory_bytes > b->memory_bytes)
  {
    return -1;
  }

  if (a->memory_bytes < b->memory_bytes)
  {
    return 1;
  }

  return compare_pid(left, right);
}

static int compare_name(const void *left, const void *right)
{
  const Process *a = left;
  const Process *b = right;

  int order = strcasecmp(a->name, b->name);

  return order != 0 ? order : compare_pid(left, right);
}

bool sort_key_parse(const char *text, SortKey *key)
{
  if (strcmp(text, "cpu") == 0)
  {
    *key = SORT_CPU;
    return true;
  }

  if (strcmp(text, "memory") == 0)
  {
    *key = SORT_MEMORY;
    return true;
  }

  if (strcmp(text, "pid") == 0)
  {
    *key = SORT_PID;
    return true;
  }

  if (strcmp(text, "name") == 0)
  {
    *key = SORT_NAME;
    return true;
  }

  return false;
}

const char *sort_key_label(SortKey key)
{
  switch (key)
  {
    case SORT_CPU:
      return "CPU";
    case SORT_MEMORY:
      return "memory";
    case SORT_PID:
      return "PID";
    case SORT_NAME:
      return "name";
  }

  return "CPU";
}

SortKey sort_key_next(SortKey key)
{
  switch (key)
  {
    case SORT_CPU:
      return SORT_MEMORY;
    case SORT_MEMORY:
      return SORT_PID;
    case SORT_PID:
      return SORT_NAME;
    case SORT_NAME:
      return SORT_CPU;
  }

  return SORT_CPU;
}

static Comparator comparator_for(SortKey key)
{
  switch (key)
  {
    case SORT_CPU:
      return compare_cpu;
    case SORT_MEMORY:
      return compare_memory;
    case SORT_PID:
      return compare_pid;
    case SORT_NAME:
      return compare_name;
  }

  return compare_cpu;
}

void process_list_sort(ProcessList *list, SortKey key)
{
  qsort(list->items, list->count, sizeof(Process), comparator_for(key));
}
