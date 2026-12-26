#ifndef PROCESSIK_PROCESS_H
#define PROCESSIK_PROCESS_H

#include <stdbool.h>
#include <sys/types.h>

#include "history.h"

#define PROCESS_NAME_SIZE 64

typedef struct Process
{
  pid_t pid;
  char name[PROCESS_NAME_SIZE];
  char state;
  bool has_uid;
  uid_t uid;
  int thread_count;
  bool has_usage;
  unsigned long long cpu_time_ns;
  unsigned long long memory_bytes;
  bool has_cpu_percent;
  double cpu_percent;
  History history;
} Process;

typedef struct ProcessList
{
  Process *items;
  int count;
} ProcessList;

void process_list_measure_cpu(ProcessList *current, ProcessList *previous,
                              unsigned long long elapsed_ns);

void process_list_free(ProcessList *list);

#endif
