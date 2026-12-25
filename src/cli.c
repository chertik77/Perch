#include "cli.h"

#include <getopt.h>
#include <stddef.h>

#ifndef PROCESSIK_VERSION
#define PROCESSIK_VERSION "dev"
#endif

static const struct option long_options[] = {
    {"help", no_argument, NULL, 'h'},
    {"version", no_argument, NULL, 'V'},
    {"sort", required_argument, NULL, 's'},
    {"once", no_argument, NULL, 'o'},
    {NULL, 0, NULL, 0},
};

CliAction cli_parse(int argc, char **argv, CliOptions *options)
{
  options->sort_key = SORT_CPU;
  options->once = false;

  int option = getopt_long(argc, argv, "hVos:", long_options, NULL);

  while (option != -1)
  {
    switch (option)
    {
      case 'h':
        return CLI_HELP;
      case 'V':
        return CLI_VERSION;
      case 's':
        if (!sort_key_parse(optarg, &options->sort_key))
        {
          fprintf(stderr, "processik: invalid sort key '%s'\n", optarg);
          return CLI_ERROR;
        }
        break;
      case 'o':
        options->once = true;
        break;
      default:
        return CLI_ERROR;
    }

    option = getopt_long(argc, argv, "hVos:", long_options, NULL);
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
        "Opens an interactive view in a terminal, or prints a table when\n"
        "the output is piped.\n"
        "\n"
        "Options:\n"
        "  -s, --sort KEY  Sort by cpu (default), memory, pid or name\n"
        "  -o, --once      Print one snapshot as a table and exit\n"
        "  -h, --help      Show this help and exit\n"
        "  -V, --version   Show the version and exit\n",
        stream);
}

void cli_print_version(void)
{
  printf("processik %s\n", PROCESSIK_VERSION);
}
