#ifndef PROCESSIK_CLI_H
#define PROCESSIK_CLI_H

#include <stdio.h>

#define CLI_EXIT_USAGE 2

typedef enum CliAction
{
  CLI_RUN,
  CLI_HELP,
  CLI_VERSION,
  CLI_ERROR,
} CliAction;

CliAction cli_parse(int argc, char **argv);

void cli_print_help(FILE *stream);

void cli_print_version(void);

#endif
