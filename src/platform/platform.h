#ifndef PROCESSIK_PLATFORM_H
#define PROCESSIK_PLATFORM_H

#include "process.h"

int platform_init(void);

int platform_list_processes(ProcessList *list);

#endif
