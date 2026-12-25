#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "platform/platform.h"
#include "process.h"
#include "table.h"

static unsigned long long now_ns(void)
{
  struct timespec now;

  clock_gettime(CLOCK_MONOTONIC, &now);
  return (now.tv_sec * 1000000000ULL) + now.tv_nsec;
}

int main(void)
{
  if (platform_init() != 0)
  {
    fprintf(stderr, "processik: failed to initialise the platform\n");
    return EXIT_FAILURE;
  }

  ProcessList list = {NULL, 0};
  unsigned long long started = now_ns();

  if (platform_list_processes(&list) != 0)
  {
    perror("processik: failed to list processes");
    return EXIT_FAILURE;
  }

  sleep(1);

  process_list_refresh(&list, now_ns() - started);
  table_print(&list);
  process_list_free(&list);
  return EXIT_SUCCESS;
}
