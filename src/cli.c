#include "cli.h"

#include <getopt.h>
#include <stddef.h>

#ifndef PROCESSIK_VERSION
#define PROCESSIK_VERSION "dev"
#endif

static const struct option long_options[] = {
    {"help", no_argument, NULL, 'h'},
    {"version", no_argument, NULL, 'V'},
    {NULL, 0, NULL, 0},
};

CliAction cli_parse(int argc, char **argv)
{
  int option = getopt_long(argc, argv, "hV", long_options, NULL);

  if (option == 'h')
  {
    return CLI_HELP;
  }

  if (option == 'V')
  {
    return CLI_VERSION;
  }

  if (option != -1)
  {
    return CLI_ERROR;
  }

  if (optind < argc)
  {
    fprintf(stderr, "processik: unexpected argument '%s'\n", argv[optind]);
    return CLI_ERROR;
  }

  return CLI_RUN;
}

void cli_print_help(FILE *stream)
{
  fputs("Usage: processik [options]\n"
        "\n"
        "Show running processes with their CPU and memory usage.\n"
        "\n"
        "Options:\n"
        "  -h, --help     Show this help and exit\n"
        "  -V, --version  Show the version and exit\n",
        stream);
}

void cli_print_version(void)
{
  printf("processik %s\n", PROCESSIK_VERSION);
}
