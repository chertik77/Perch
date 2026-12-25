#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "cli.h"
#include "clock.h"
#include "platform/platform.h"
#include "process.h"
#include "sort.h"
#include "table.h"
#include "ui/app.h"

static int print_snapshot(SortKey sort_key)
{
  ProcessList before = {NULL, 0};
  ProcessList after = {NULL, 0};
  unsigned long long started = clock_now_ns();

  if (platform_list_processes(&before) != 0)
  {
    perror("processik: failed to list processes");
    process_list_free(&before);
    return EXIT_FAILURE;
  }

  clock_sleep_ms(1000);

  unsigned long long elapsed = clock_now_ns() - started;

  if (platform_list_processes(&after) != 0)
  {
    perror("processik: failed to list processes");
    process_list_free(&before);
    process_list_free(&after);
    return EXIT_FAILURE;
  }

  process_list_measure_cpu(&after, &before, elapsed);
  process_list_sort(&after, sort_key);
  table_print(&after);
  process_list_free(&before);
  process_list_free(&after);
  return EXIT_SUCCESS;
}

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

  if (options.once || !isatty(STDOUT_FILENO))
  {
    return print_snapshot(options.sort_key);
  }

  if (app_run(options.sort_key) != 0)
  {
    fprintf(stderr, "processik: failed to open the terminal\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
