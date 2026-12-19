/*
 * fsops.c - logging, text detection, streaming conversion, tree walking.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "convert.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static void path_join(char *dst, size_t size, const char *a, const char *b) {
    snprintf(dst, size, "%s/%s", a, b);
}

void log_message(ConvertContext *ctx, const char *fmt, ...) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    char stamp[32];
    va_list ap;

    if (!ctx->log) return;
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", local);
    fprintf(ctx->log, "[%s] ", stamp);
    va_start(ap, fmt);
    vfprintf(ctx->log, fmt, ap);
    va_end(ap);
    fputc('\n', ctx->log);
    fflush(ctx->log);

    if (!ctx->quiet) {
        printf("%s", stamp);
        printf(" ");
        va_start(ap, fmt);
        vprintf(fmt, ap);
        va_end(ap);
        printf("\n");
    }
}

int fs_is_text_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    unsigned char sample[TEXT_SAMPLE_SIZE];
    size_t n, i, controls = 0;

    if (!fp) return 0;
    n = fread(sample, 1, sizeof(sample), fp);
    fclose(fp);
    if (n == 0) return 1;

    for (i = 0; i < n; i++) {
        unsigned char c = sample[i];
        if (c == 0) return 0;
        if ((c < 32 && c != 8 && c != 9 && c != 10 && c != 12 && c != 13) || c == 127) {
            controls++;
        }
    }
    return ((double)controls / (double)n) <= 0.30;
}

/* Convert a single file. `dir` selects the mapping direction. */
static int convert_one_file(const char *source, const char *destination,
                            ConvertDirection dir, ConvertContext *ctx,
                            const ConversionTables *tables) {
    FILE *src = NULL, *dst = NULL;
    unsigned char buf[BUFFER_SIZE + 1];
    unsigned char carry = 0;
    int has_carry = 0;
    int text = fs_is_text_file(source);
    int do_convert = text || ctx->convert_binary;
    int result = -1;
    size_t got;
    size_t total;
    size_t convert_len;

    src = fopen(source, "rb");
    if (!src) {
        log_message(ctx, "[ERROR] cannot open %s: %s", source, strerror(errno));
        ctx->errors++;
        goto done;
    }
    dst = fopen(destination, "wb");
    if (!dst) {
        log_message(ctx, "[ERROR] cannot create %s: %s", destination, strerror(errno));
        ctx->errors++;
        goto done;
    }

    while ((got = fread(buf + (has_carry ? 1 : 0), 1, BUFFER_SIZE, src)) > 0) {
        total = got + (has_carry ? 1 : 0);
        if (has_carry) buf[0] = carry;
        has_carry = 0;
        convert_len = total;

        /* A short read is the final chunk; never strip its tail. */
        if (got == BUFFER_SIZE && total > 0 && codec_is_lead(buf[total - 1], dir)) {
            carry = buf[total - 1];
            has_carry = 1;
            convert_len = total - 1;
        }

        if (convert_len > 0) {
            if (do_convert) {
                codec_convert(buf, convert_len, buf, dir, tables);
            }
            if (fwrite(buf, 1, convert_len, dst) != convert_len) {
                log_message(ctx, "[ERROR] write failed for %s: %s", destination, strerror(errno));
                ctx->errors++;
                goto done;
            }
        }
    }
    if (ferror(src)) {
        log_message(ctx, "[ERROR] read failed for %s: %s", source, strerror(errno));
        ctx->errors++;
        goto done;
    }
    if (has_carry) {
        unsigned char last[1] = {carry};
        if (do_convert) codec_convert(last, 1, last, dir, tables);
        if (fwrite(last, 1, 1, dst) != 1) {
            log_message(ctx, "[ERROR] write failed for %s", destination);
            ctx->errors++;
            goto done;
        }
    }

    log_message(ctx, "[%s] %s -> %s", do_convert ? "CONVERT" : "COPY BINARY",
                source, destination);
    if (do_convert) ctx->files_converted++;
    else ctx->files_copied++;
    result = 0;

done:
    if (src) fclose(src);
    if (dst) fclose(dst);
    return result;
}

int fs_convert_tree(const char *source, const char *destination,
                    ConvertDirection dir, ConvertContext *ctx,
                    const ConversionTables *tables) {
    struct stat st;
    DIR *dp;
    struct dirent *ent;
    char child_src[MAX_PATH_LEN];
    char child_dst[MAX_PATH_LEN];
    int ok = 0;

    if (lstat(source, &st) != 0) {
        log_message(ctx, "[ERROR] source not found: %s", source);
        ctx->errors++;
        return -1;
    }
    if (S_ISLNK(st.st_mode)) {
        log_message(ctx, "[SKIP SYMLINK] %s", source);
        ctx->files_skipped++;
        return 0;
    }

    if (S_ISREG(st.st_mode)) {
        if (!ctx->overwrite && stat(destination, &st) == 0) {
            log_message(ctx, "[ERROR] destination exists (use -f): %s", destination);
            ctx->errors++;
            return -1;
        }
        return convert_one_file(source, destination, dir, ctx, tables);
    }

    if (!S_ISDIR(st.st_mode)) {
        log_message(ctx, "[ERROR] not a file or directory: %s", source);
        ctx->errors++;
        return -1;
    }

    if (mkdir(destination, 0755) != 0 && errno != EEXIST) {
        log_message(ctx, "[ERROR] cannot create directory %s: %s", destination, strerror(errno));
        ctx->errors++;
        return -1;
    }
    ctx->dirs_created++;
    log_message(ctx, "[MKDIR] %s", destination);

    dp = opendir(source);
    if (!dp) {
        log_message(ctx, "[ERROR] cannot open directory %s: %s", source, strerror(errno));
        ctx->errors++;
        return -1;
    }

    while ((ent = readdir(dp)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        path_join(child_src, sizeof(child_src), source, ent->d_name);
        path_join(child_dst, sizeof(child_dst), destination, ent->d_name);
        if (fs_convert_tree(child_src, child_dst, dir, ctx, tables) != 0) ok = -1;
    }
    closedir(dp);
    return ok;
}
