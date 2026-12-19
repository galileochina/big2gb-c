/*
 * main.c - entry point for the big5gb C converter.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "convert.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    CliOptions options;
    ConversionTables tables;
    ConvertContext ctx;
    const char *prog = argv[0];
    int parse_result;

    parse_result = cli_parse(argc, argv, &options);
    if (parse_result != 0) {
        fprintf(stderr, "error: invalid arguments. Use --help for usage.\n");
        return 2;
    }
    if (options.show_version) {
        printf("convert (big5gb) %s\n", BIG5GB_VERSION);
        return 0;
    }
    if (options.show_help) {
        cli_print_help(prog);
        return 0;
    }

    if (tables_load(&tables, options.table_dir) != 0) return 2;

    memset(&ctx, 0, sizeof(ctx));
    ctx.quiet = options.quiet;
    ctx.convert_binary = options.convert_binary;
    ctx.overwrite = options.overwrite;

    ctx.log = fopen(options.log_path, "ab");
    if (!ctx.log) {
        fprintf(stderr, "error: cannot open log file %s\n", options.log_path);
        tables_free(&tables);
        return 1;
    }

    log_message(&ctx, "Starting conversion: %s -> %s [%s]",
                options.source, options.destination,
                options.direction == DIR_BIG5_TO_GB ? "big5-to-gb" : "gb-to-big5");

    fs_convert_tree(options.source, options.destination, options.direction, &ctx, &tables);

    log_message(&ctx,
                "Finished: %ld converted, %ld copied, %ld skipped, %ld errors",
                ctx.files_converted, ctx.files_copied,
                ctx.files_skipped, ctx.errors);

    fclose(ctx.log);
    tables_free(&tables);

    if (!options.quiet) printf("Log written to %s\n", options.log_path);
    return ctx.errors ? 1 : 0;
}
