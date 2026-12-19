/*
 * tables.c - load and validate the Big5 <-> GB2312 mapping tables.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "convert.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static unsigned char *read_exact(const char *path, size_t expected, char *err,
                                 size_t err_size) {
    FILE *fp = fopen(path, "rb");
    unsigned char *buf;
    size_t got;

    if (!fp) {
        snprintf(err, err_size, "cannot open %s: %s", path, strerror(errno));
        return NULL;
    }
    buf = (unsigned char *)malloc(expected);
    if (!buf) {
        snprintf(err, err_size, "out of memory allocating %zu bytes", expected);
        fclose(fp);
        return NULL;
    }
    got = fread(buf, 1, expected, fp);
    fclose(fp);
    if (got != expected) {
        snprintf(err, err_size, "%s: expected %zu bytes, got %zu", path, expected, got);
        free(buf);
        return NULL;
    }
    return buf;
}

/* Search order mirrors big5gb.tables:
 *   explicit -> $BIG5GB_TABLE_DIR -> ./etc -> . -> ../etc (installed) */
int tables_load(ConversionTables *tables, const char *dir) {
    const char *candidates[8];
    int count = 0;
    int i;
    char err[512];

    tables->b2g = NULL;
    tables->g2b = NULL;

    if (dir) {
        candidates[count++] = dir;
    } else {
        const char *env = getenv("BIG5GB_TABLE_DIR");
        if (env && *env) candidates[count++] = env;
        candidates[count++] = "etc";
        candidates[count++] = ".";
        candidates[count++] = "../etc";
    }

    for (i = 0; i < count; i++) {
        char b2g_path[MAX_PATH_LEN];
        char g2b_path[MAX_PATH_LEN];
        snprintf(b2g_path, sizeof(b2g_path), "%s/b2g_table", candidates[i]);
        snprintf(g2b_path, sizeof(g2b_path), "%s/g2b_table", candidates[i]);
        if (!file_exists(b2g_path) || !file_exists(g2b_path)) continue;

        tables->b2g = read_exact(b2g_path, B2G_SIZE, err, sizeof(err));
        if (!tables->b2g) {
            fprintf(stderr, "error: %s\n", err);
            return -1;
        }
        tables->g2b = read_exact(g2b_path, G2B_SIZE, err, sizeof(err));
        if (!tables->g2b) {
            fprintf(stderr, "error: %s\n", err);
            tables_free(tables);
            return -1;
        }
        return 0;
    }

    fprintf(stderr, "error: mapping tables b2g_table/g2b_table not found.\n");
    fprintf(stderr, "       Looked in: ");
    for (i = 0; i < count; i++) fprintf(stderr, "%s%s", i ? ", " : "", candidates[i]);
    fprintf(stderr, ".\n       Use --table-dir or set BIG5GB_TABLE_DIR.\n");
    return -1;
}

void tables_free(ConversionTables *tables) {
    free(tables->b2g);
    free(tables->g2b);
    tables->b2g = NULL;
    tables->g2b = NULL;
}
