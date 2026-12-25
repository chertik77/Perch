#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "platform/platform.h"

#define STAT_UTIME_FIELD 14
#define STAT_STIME_FIELD 15
#define STAT_RSS_FIELD   24

static unsigned long long ns_per_tick;
static unsigned long long page_size;

int platform_init(void)
{
  long ticks_per_second = sysconf(_SC_CLK_TCK);
  long bytes_per_page = sysconf(_SC_PAGESIZE);

  if (ticks_per_second <= 0 || bytes_per_page <= 0)
  {
    return -1;
  }

  ns_per_tick = 1000000000ULL / (unsigned long long)ticks_per_second;
  page_size = (unsigned long long)bytes_per_page;
  return 0;
}

static pid_t parse_pid(const char *text)
{
  char *end = NULL;
  long value = strtol(text, &end, 10);

  if (end == text || *end != '\0' || value <= 0)
  {
    return 0;
  }

  return (pid_t)value;
}

static int read_name(pid_t pid, char *out, int out_size)
{
  char path[64];

  snprintf(path, sizeof(path), "/proc/%d/comm", pid);

  FILE *file = fopen(path, "r");

  if (file == NULL)
  {
    return -1;
  }

  char *line = fgets(out, out_size, file);

  fclose(file);

  if (line == NULL)
  {
    return -1;
  }

  char *newline = strchr(out, '\n');

  if (newline != NULL)
  {
    *newline = '\0';
  }

  return 0;
}

static int read_stat(pid_t pid, unsigned long long *ticks,
                     unsigned long long *pages)
{
  char path[64];
  char line[1024];

  snprintf(path, sizeof(path), "/proc/%d/stat", pid);

  FILE *file = fopen(path, "r");

  if (file == NULL)
  {
    return -1;
  }

  char *read = fgets(line, sizeof(line), file);

  fclose(file);

  if (read == NULL)
  {
    return -1;
  }

  char *after_name = strrchr(line, ')');

  if (after_name == NULL)
  {
    return -1;
  }

  unsigned long long utime = 0;
  unsigned long long stime = 0;
  int field = 3;
  char *save = NULL;
  char *token = strtok_r(after_name + 1, " ", &save);

  while (token != NULL)
  {
    if (field == STAT_UTIME_FIELD)
    {
      utime = strtoull(token, NULL, 10);
    }
    else if (field == STAT_STIME_FIELD)
    {
      stime = strtoull(token, NULL, 10);
    }
    else if (field == STAT_RSS_FIELD)
    {
      *ticks = utime + stime;
      *pages = strtoull(token, NULL, 10);
      return 0;
    }

    field++;
    token = strtok_r(NULL, " ", &save);
  }

  return -1;
}

void platform_read_usage(Process *process)
{
  unsigned long long ticks = 0;
  unsigned long long pages = 0;

  if (read_stat(process->pid, &ticks, &pages) != 0)
  {
    process->has_usage = false;
    return;
  }

  process->has_usage = true;
  process->cpu_time_ns = ticks * ns_per_tick;
  process->memory_bytes = pages * page_size;
}

int platform_list_processes(ProcessList *list)
{
  DIR *proc = opendir("/proc");

  if (proc == NULL)
  {
    return -1;
  }

  int capacity = 256;

  list->items = calloc(capacity, sizeof(Process));
  list->count = 0;

  if (list->items == NULL)
  {
    closedir(proc);
    return -1;
  }

  struct dirent *entry = readdir(proc);

  while (entry != NULL)
  {
    pid_t pid = parse_pid(entry->d_name);

    if (pid > 0 && list->count == capacity)
    {
      capacity = capacity * 2;

      Process *grown = realloc(list->items, capacity * sizeof(Process));

      if (grown == NULL)
      {
        closedir(proc);
        return -1;
      }

      list->items = grown;
    }

    if (pid > 0)
    {
      Process *process = &list->items[list->count];

      memset(process, 0, sizeof(*process));
      process->pid = pid;

      if (read_name(pid, process->name, PROCESS_NAME_SIZE) == 0)
      {
        platform_read_usage(process);
        list->count++;
      }
    }

    entry = readdir(proc);
  }

  closedir(proc);
  return 0;
}
