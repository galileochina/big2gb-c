/*
 * convert.h - public interface for the big5gb C converter.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef BIG5GB_CONVERT_H
#define BIG5GB_CONVERT_H

#include <stddef.h>
#include <stdio.h>

#define BIG5GB_VERSION "1.0.0"

#define BUFFER_SIZE 40960
#define TEXT_SAMPLE_SIZE 16000
#define MAX_PATH_LEN 4096

#define B2G_PAIRS 13973
#define G2B_PAIRS 7614
#define B2G_SIZE (B2G_PAIRS * 2)
#define G2B_SIZE (G2B_PAIRS * 2)

typedef enum {
    DIR_BIG5_TO_GB = 0,
    DIR_GB_TO_BIG5 = 1
} ConvertDirection;

/* ---- tables.c ---- */
typedef struct {
    unsigned char *b2g;
    unsigned char *g2b;
} ConversionTables;

/* Load tables from `dir`, or auto-discover when dir is NULL.
 * Returns 0 on success; on failure returns -1 and writes a message to stderr. */
int tables_load(ConversionTables *tables, const char *dir);
void tables_free(ConversionTables *tables);

/* ---- codec.c ---- */
int codec_is_lead(unsigned char byte, ConvertDirection dir);
/* Convert one whole byte buffer. Returns 0 on success. */
int codec_convert(const unsigned char *in, size_t len, unsigned char *out,
                  ConvertDirection dir, const ConversionTables *tables);

/* ---- fsops.c ---- */
typedef struct {
    FILE *log;
    int quiet;
    int convert_binary;
    int overwrite;
    long files_converted;
    long files_copied;
    long files_skipped;
    long dirs_created;
    long errors;
} ConvertContext;

void log_message(ConvertContext *ctx, const char *fmt, ...);
int fs_is_text_file(const char *path);
int fs_convert_tree(const char *source, const char *destination,
                    ConvertDirection dir, ConvertContext *ctx,
                    const ConversionTables *tables);

/* ---- cli.c ---- */
typedef struct {
    ConvertDirection direction;
    const char *table_dir;
    const char *log_path;
    const char *source;
    const char *destination;
    int convert_binary;
    int overwrite;
    int quiet;
    int show_version;
    int show_help;
} CliOptions;

int cli_parse(int argc, char **argv, CliOptions *options); /* 0 ok, 2 usage error */
void cli_print_help(const char *prog);

#endif /* BIG5GB_CONVERT_H */
