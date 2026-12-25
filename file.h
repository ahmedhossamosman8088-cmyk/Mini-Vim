#ifndef FILE_H
#define FILE_H

#include <stddef.h>

typedef struct {
    char **lines;
    size_t count;
    size_t capacity;
} FileBuffer;

int load_file(const char *path, FileBuffer *buf);
int save_file(const char *path, const FileBuffer *buf);
void free_file(FileBuffer *buf);

#endif