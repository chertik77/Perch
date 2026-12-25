#include "clock.h"

#include <time.h>

unsigned long long clock_now_ns(void)
{
  struct timespec now;

  clock_gettime(CLOCK_MONOTONIC, &now);
  return (now.tv_sec * 1000000000ULL) + now.tv_nsec;
}

void clock_sleep_ms(long milliseconds)
{
  struct timespec delay = {
      milliseconds / 1000,
      (milliseconds % 1000) * 1000000,
  };

  nanosleep(&delay, NULL);
}
