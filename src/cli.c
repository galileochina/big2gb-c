/*
 * cli.c - command-line argument parsing.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "convert.h"

#include <stdio.h>
#include <string.h>

void cli_print_help(const char *prog) {
    printf("Usage: %s [OPTIONS] source destination\n\n", prog);
    printf("Convert Chinese text between Big5 and GB2312 encodings.\n\n");
    printf("Options:\n");
    printf("  -d, --direction DIR   big5-to-gb (default) or gb-to-big5\n");
    printf("  -t, --table-dir DIR   directory with b2g_table and g2b_table\n");
    printf("  -l, --log FILE        log file path (default: convert.log)\n");
    printf("      --convert-binary  convert files detected as binary too\n");
    printf("  -f, --force           overwrite destination files\n");
    printf("  -q, --quiet           don't echo log lines to console\n");
    printf("  -V, --version         print version and exit\n");
    printf("  -h, --help            show this help and exit\n\n");
    printf("Environment:\n");
    printf("  BIG5GB_TABLE_DIR      table directory used when --table-dir is absent\n\n");
    printf("Examples:\n");
    printf("  %s -d big5-to-gb ./big5_site ./gb_site\n", prog);
    printf("  %s -d gb-to-big5 -t ./etc in.txt out.txt\n", prog);
}

int cli_parse(int argc, char **argv, CliOptions *options) {
    int i;
    int positional = 0;

    memset(options, 0, sizeof(*options));
    options->direction = DIR_BIG5_TO_GB;
    options->log_path = "convert.log";

    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            options->show_help = 1;
        } else if (strcmp(arg, "-V") == 0 || strcmp(arg, "--version") == 0) {
            options->show_version = 1;
        } else if (strcmp(arg, "--convert-binary") == 0) {
            options->convert_binary = 1;
        } else if (strcmp(arg, "-f") == 0 || strcmp(arg, "--force") == 0) {
            options->overwrite = 1;
        } else if (strcmp(arg, "-q") == 0 || strcmp(arg, "--quiet") == 0) {
            options->quiet = 1;
        } else if (strcmp(arg, "-d") == 0 || strcmp(arg, "--direction") == 0) {
            if (++i >= argc) return 2;
            if (strcmp(argv[i], "big5-to-gb") == 0) {
                options->direction = DIR_BIG5_TO_GB;
            } else if (strcmp(argv[i], "gb-to-big5") == 0) {
                options->direction = DIR_GB_TO_BIG5;
            } else {
                return 2;
            }
        } else if (strcmp(arg, "-t") == 0 || strcmp(arg, "--table-dir") == 0) {
            if (++i >= argc) return 2;
            options->table_dir = argv[i];
        } else if (strcmp(arg, "-l") == 0 || strcmp(arg, "--log") == 0) {
            if (++i >= argc) return 2;
            options->log_path = argv[i];
        } else if (arg[0] == '-' && arg[1] != '\0') {
            return 2;
        } else {
            if (positional == 0) options->source = arg;
            else if (positional == 1) options->destination = arg;
            else return 2;
            positional++;
        }
    }

    if (options->show_help || options->show_version) return 0;
    if (positional != 2) return 2;
    return 0;
}
