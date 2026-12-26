#ifndef PROCESSIK_USER_H
#define PROCESSIK_USER_H

#include <stddef.h>
#include <sys/types.h>

void user_name(uid_t uid, char *out, size_t out_size);

#endif
