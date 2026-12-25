#include <stdio.h>
#include <stdlib.h>

#include "cli.h"
#include "clock.h"
#include "platform/platform.h"
#include "process.h"
#include "sort.h"
#include "table.h"

int main(int argc, char **argv)
{
  CliOptions options;
  CliAction action = cli_parse(argc, argv, &options);

  if (action == CLI_HELP)
  {
    cli_print_help(stdout);
    return EXIT_SUCCESS;
  }

  if (action == CLI_VERSION)
  {
    cli_print_version();
    return EXIT_SUCCESS;
  }

  if (action == CLI_ERROR)
  {
    fprintf(stderr, "Try 'processik --help' for more information.\n");
    return CLI_EXIT_USAGE;
  }

  if (platform_init() != 0)
  {
    fprintf(stderr, "processik: failed to initialise the platform\n");
    return EXIT_FAILURE;
  }

  ProcessList list = {NULL, 0};
  unsigned long long started = clock_now_ns();

  if (platform_list_processes(&list) != 0)
  {
    perror("processik: failed to list processes");
    return EXIT_FAILURE;
  }

  clock_sleep_ms(1000);

  process_list_refresh(&list, clock_now_ns() - started);
  process_list_sort(&list, options.sort_key);
  table_print(&list);
  process_list_free(&list);
  return EXIT_SUCCESS;
}
