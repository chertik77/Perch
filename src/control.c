#include "control.h"

#include <errno.h>
#include <signal.h>
#include <unistd.h>

static int signal_for(ControlAction action)
{
  switch (action)
  {
    case CONTROL_PAUSE:
      return SIGSTOP;
    case CONTROL_RESUME:
      return SIGCONT;
  }

  return SIGCONT;
}

int control_send(pid_t pid, ControlAction action)
{
  if (pid <= 1 || pid == getpid())
  {
    return CONTROL_PROTECTED;
  }

  if (kill(pid, signal_for(action)) != 0)
  {
    return errno;
  }

  return 0;
}
