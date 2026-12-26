#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "command.h"
#include "platform/platform.h"

#define STAT_STATE_FIELD   3
#define STAT_UTIME_FIELD   14
#define STAT_STIME_FIELD   15
#define STAT_THREADS_FIELD 20
#define STAT_RSS_FIELD     24

static unsigned long long ns_per_tick;
static unsigned long long page_size;
static int cpu_count;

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
  cpu_count = (int)sysconf(_SC_NPROCESSORS_ONLN);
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

static int read_line(const char *path, char *out, int out_size)
{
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

static int read_name(pid_t pid, Process *process)
{
  char path[64];

  snprintf(path, sizeof(path), "/proc/%d/comm", pid);
  return read_line(path, process->name, PROCESS_NAME_SIZE);
}

static void read_owner(Process *process)
{
  char path[64];
  struct stat info;

  snprintf(path, sizeof(path), "/proc/%d", process->pid);

  if (stat(path, &info) == 0)
  {
    process->has_uid = true;
    process->uid = info.st_uid;
  }
}

static void read_usage(Process *process)
{
  char path[64];
  char line[1024];

  process->has_usage = false;
  process->state = '?';
  snprintf(path, sizeof(path), "/proc/%d/stat", process->pid);

  if (read_line(path, line, sizeof(line)) != 0)
  {
    return;
  }

  char *after_name = strrchr(line, ')');

  if (after_name == NULL)
  {
    return;
  }

  unsigned long long utime = 0;
  unsigned long long stime = 0;
  int field = STAT_STATE_FIELD;
  char *save = NULL;
  char *token = strtok_r(after_name + 1, " ", &save);

  while (token != NULL)
  {
    if (field == STAT_STATE_FIELD)
    {
      process->state = token[0];
    }
    else if (field == STAT_UTIME_FIELD)
    {
      utime = strtoull(token, NULL, 10);
    }
    else if (field == STAT_STIME_FIELD)
    {
      stime = strtoull(token, NULL, 10);
    }
    else if (field == STAT_THREADS_FIELD)
    {
      process->thread_count = (int)strtol(token, NULL, 10);
    }
    else if (field == STAT_RSS_FIELD)
    {
      process->has_usage = true;
      process->cpu_time_ns = (utime + stime) * ns_per_tick;
      process->memory_bytes = strtoull(token, NULL, 10) * page_size;
      return;
    }

    field++;
    token = strtok_r(NULL, " ", &save);
  }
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

      if (read_name(pid, process) == 0)
      {
        read_owner(process);
        read_usage(process);
        list->count++;
      }
    }

    entry = readdir(proc);
  }

  closedir(proc);
  return 0;
}

static int read_cpu_ticks(SystemStats *stats)
{
  char line[512];

  if (read_line("/proc/stat", line, sizeof(line)) != 0)
  {
    return -1;
  }

  unsigned long long values[8] = {0};
  int count = 0;
  char *save = NULL;
  char *label = strtok_r(line, " ", &save);

  if (label == NULL || strcmp(label, "cpu") != 0)
  {
    return -1;
  }

  char *token = strtok_r(NULL, " ", &save);

  while (token != NULL && count < 8)
  {
    values[count] = strtoull(token, NULL, 10);
    count++;
    token = strtok_r(NULL, " ", &save);
  }

  if (count < 4)
  {
    return -1;
  }

  unsigned long long idle = values[3] + values[4];
  unsigned long long busy =
      values[0] + values[1] + values[2] + values[5] + values[6] + values[7];

  stats->cpu_busy_ticks = busy;
  stats->cpu_total_ticks = busy + idle;
  return 0;
}

static int read_memory(SystemStats *stats)
{
  FILE *file = fopen("/proc/meminfo", "r");

  if (file == NULL)
  {
    return -1;
  }

  char line[256];
  unsigned long long total_kb = 0;
  unsigned long long available_kb = 0;

  while (fgets(line, sizeof(line), file) != NULL)
  {
    if (strncmp(line, "MemTotal:", 9) == 0)
    {
      total_kb = strtoull(line + 9, NULL, 10);
    }
    else if (strncmp(line, "MemAvailable:", 13) == 0)
    {
      available_kb = strtoull(line + 13, NULL, 10);
    }
  }

  fclose(file);

  if (total_kb == 0 || available_kb > total_kb)
  {
    return -1;
  }

  stats->memory_total_bytes = total_kb * 1024;
  stats->memory_used_bytes = (total_kb - available_kb) * 1024;
  return 0;
}

int platform_read_system(SystemStats *stats)
{
  if (read_cpu_ticks(stats) != 0 || read_memory(stats) != 0)
  {
    return -1;
  }

  stats->cpu_count = cpu_count;
  return 0;
}

int platform_read_command(pid_t pid, char *out, size_t out_size)
{
  char path[64];
  char buffer[COMMAND_SIZE];

  snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);

  FILE *file = fopen(path, "r");

  if (file == NULL)
  {
    return -1;
  }

  size_t length = fread(buffer, 1, sizeof(buffer), file);

  fclose(file);

  int count = command_join(buffer, length, -1, out, out_size);

  return count > 0 ? 0 : -1;
}
