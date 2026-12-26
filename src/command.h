#ifndef PROCESSIK_COMMAND_H
#define PROCESSIK_COMMAND_H

#include <stddef.h>

#define COMMAND_SIZE 512

int command_join(const char *arguments, size_t length, int max_count, char *out,
                 size_t out_size);

#endif
