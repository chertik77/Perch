#ifndef PROCESSIK_CONTROL_H
#define PROCESSIK_CONTROL_H

#include <stdbool.h>
#include <sys/types.h>

#define CONTROL_PROTECTED (-1)

typedef enum ControlAction
{
  CONTROL_PAUSE,
  CONTROL_RESUME,
  CONTROL_TERMINATE,
  CONTROL_KILL,
} ControlAction;

bool control_is_protected(pid_t pid);

int control_send(pid_t pid, ControlAction action);

const char *control_signal_name(ControlAction action);

#endif
