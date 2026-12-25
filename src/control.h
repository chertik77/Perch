#ifndef PROCESSIK_CONTROL_H
#define PROCESSIK_CONTROL_H

#include <sys/types.h>

#define CONTROL_PROTECTED (-1)

typedef enum ControlAction
{
  CONTROL_PAUSE,
  CONTROL_RESUME,
} ControlAction;

int control_send(pid_t pid, ControlAction action);

#endif
