#include "file.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void free_file(FileBuffer *buf) {
    if (!buf) {
        return;
    }

    for (size_t i = 0; i < buf->count; i++) {
        free(buf->lines[i]);
    }

    free(buf->lines);
    buf->lines = NULL;
    buf->count = 0;
    buf->capacity = 0;
}

int buffer_insert_line(FileBuffer *buf, size_t row, char *text) {
    if (buf->count == buf->capacity) {
        size_t cap = buf->capacity ? buf->capacity * 2 : 16;
        char **lines = realloc(buf->lines, cap * sizeof(char *));
        if (!lines) {
            return 0;
        }
        buf->lines = lines;
        buf->capacity = cap;
    }
    memmove(buf->lines + row + 1, buf->lines + row,
            (buf->count - row) * sizeof(char *));
    buf->lines[row] = text;
    buf->count++;
    return 1;
}

char *buffer_remove_line(FileBuffer *buf, size_t row) {
    char *text = buf->lines[row];
    memmove(buf->lines + row, buf->lines + row + 1,
            (buf->count - row - 1) * sizeof(char *));
    buf->count--;
    return text;
}

static int check_file(FILE *fp, FileBuffer *buf) {
    int c, prev = 0;
    size_t newlines = 0, crlf = 0;

    while ((c = fgetc(fp)) != EOF) {
        if (c == '\0') {
            return 0;
        }
        if (c == '\n') {
            newlines++;
            if (prev == '\r') {
                crlf++;
            }
        }
        prev = c;
    }
    buf->crlf = newlines > 0 && newlines == crlf;
    if (ferror(fp)) {
        return 0;
    }
    rewind(fp);
    return 1;
}

int load_file(const char *path, FileBuffer *buf) {
    if (!path || !buf) {
        return 0;
    }

    buf->lines = NULL;
    buf->count = 0;
    buf->capacity = 0;
    buf->crlf = 0;

    FILE *fp = fopen(path, "rb");
    if (!fp) {
        return errno == ENOENT;   /* a new file starts empty */
    }
    if (!check_file(fp, buf)) {
        fclose(fp);
        return 0;
    }

    size_t cap = 16;
    char **lines = malloc(cap * sizeof(char *));
    if (!lines) {
        fclose(fp);
        return 0;
    }

    char chunk[256];
    char *current_line = NULL;
    size_t current_len = 0;

    while (fgets(chunk, sizeof(chunk), fp) != NULL) {
        size_t chunk_len = strlen(chunk);
        char *grown = realloc(current_line, current_len + chunk_len + 1);
        if (!grown) {
            free(current_line);
            for (size_t i = 0; i < buf->count; i++) {
                free(lines[i]);
            }
            free(lines);
            fclose(fp);
            return 0;
        }
        current_line = grown;
        memcpy(current_line + current_len, chunk, chunk_len + 1);
        current_len += chunk_len;

        if (chunk[chunk_len - 1] == '\n') {
            current_line[current_len - 1] = '\0';
            if (buf->crlf && current_len > 1 && current_line[current_len - 2] == '\r') {
                current_line[current_len - 2] = '\0';
            }

            if (buf->count == cap) {
                size_t new_cap = cap * 2;
                char **tmp = realloc(lines, new_cap * sizeof(char *));
                if (!tmp) {
                    free(current_line);
                    for (size_t i = 0; i < buf->count; i++) {
                        free(lines[i]);
                    }
                    free(lines);
                    fclose(fp);
                    return 0;
                }
                lines = tmp;
                cap = new_cap;
            }

            lines[buf->count] = current_line;
            buf->count++;
            current_line = NULL;
            current_len = 0;
        }
    }

    if (current_len > 0) {
        if (buf->count == cap) {
            size_t new_cap = cap * 2;
            char **tmp = realloc(lines, new_cap * sizeof(char *));
            if (!tmp) {
                free(current_line);
                for (size_t i = 0; i < buf->count; i++) {
                    free(lines[i]);
                }
                free(lines);
                fclose(fp);
                return 0;
            }
            lines = tmp;
            cap = new_cap;
        }
        lines[buf->count] = current_line;
        buf->count++;
    } else {
        free(current_line);
    }

    fclose(fp);
    buf->lines = lines;
    buf->capacity = cap;
    return 1;
}


int save_file(const char *path, const FileBuffer *buf) {
    if (!path || !buf) {
        return 0;
    }

    if (buf->count > 0 && !buf->lines) {
        return 0;
    }

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        return 0;
    }

    for (size_t i = 0; i < buf->count; i++) {
        const char *line = buf->lines[i] ? buf->lines[i] : "";
        if (fputs(line, fp) == EOF) {
            fclose(fp);
            return 0;
        }
        if (fputs(buf->crlf ? "\r\n" : "\n", fp) == EOF) {
            fclose(fp);
            return 0;
        }
    }

    if (fclose(fp) == EOF) {
        return 0;
    }

    return 1;
}