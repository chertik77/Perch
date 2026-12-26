#ifndef PROCESSIK_PLATFORM_H
#define PROCESSIK_PLATFORM_H

#include <stddef.h>

#include "process.h"
#include "system.h"

int platform_init(void);

int platform_list_processes(ProcessList *list);

int platform_read_system(SystemStats *stats);

int platform_read_command(pid_t pid, char *out, size_t out_size);

#endif
