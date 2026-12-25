#ifndef PROCESSIK_CLI_H
#define PROCESSIK_CLI_H

#include <stdbool.h>
#include <stdio.h>

#include "sort.h"

#define CLI_EXIT_USAGE 2

typedef enum CliAction
{
  CLI_RUN,
  CLI_HELP,
  CLI_VERSION,
  CLI_ERROR,
} CliAction;

typedef struct CliOptions
{
  SortKey sort_key;
  bool once;
} CliOptions;

CliAction cli_parse(int argc, char **argv, CliOptions *options);

void cli_print_help(FILE *stream);

void cli_print_version(void);

#endif
