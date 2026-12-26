#include "command.h"

int command_join(const char *arguments, size_t length, int max_count, char *out,
                 size_t out_size)
{
  size_t written = 0;
  int count = 0;
  size_t i = 0;

  if (out_size == 0)
  {
    return 0;
  }

  while (i < length && (max_count < 0 || count < max_count))
  {
    if (arguments[i] == '\0')
    {
      i++;
      continue;
    }

    if (count > 0 && written + 1 < out_size)
    {
      out[written] = ' ';
      written++;
    }

    while (i < length && arguments[i] != '\0')
    {
      if (written + 1 < out_size)
      {
        out[written] = arguments[i];
        written++;
      }

      i++;
    }

    count++;
  }

  out[written] = '\0';
  return count;
}
