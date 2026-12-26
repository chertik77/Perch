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
    case CONTROL_TERMINATE:
      return SIGTERM;
    case CONTROL_KILL:
      return SIGKILL;
  }

  return SIGCONT;
}

bool control_is_protected(pid_t pid)
{
  if (pid <= 1 || pid == getpid())
  {
    return true;
  }

  return false;
}

int control_send(pid_t pid, ControlAction action)
{
  if (control_is_protected(pid))
  {
    return CONTROL_PROTECTED;
  }

  if (kill(pid, signal_for(action)) != 0)
  {
    return errno;
  }

  if (action == CONTROL_TERMINATE)
  {
    kill(pid, SIGCONT);
  }

  return 0;
}

const char *control_signal_name(ControlAction action)
{
  switch (action)
  {
    case CONTROL_PAUSE:
      return "SIGSTOP";
    case CONTROL_RESUME:
      return "SIGCONT";
    case CONTROL_TERMINATE:
      return "SIGTERM";
    case CONTROL_KILL:
      return "SIGKILL";
  }

  return "SIGCONT";
}
