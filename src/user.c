#include "user.h"

#include <pwd.h>
#include <stdio.h>

void user_name(uid_t uid, char *out, size_t out_size)
{
  struct passwd entry;
  struct passwd *result = NULL;
  char buffer[1024];

  if (getpwuid_r(uid, &entry, buffer, sizeof(buffer), &result) == 0 &&
      result != NULL)
  {
    snprintf(out, out_size, "%s", entry.pw_name);
    return;
  }

  snprintf(out, out_size, "%u", (unsigned int)uid);
}
