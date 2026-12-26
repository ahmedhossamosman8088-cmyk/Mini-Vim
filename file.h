#ifndef FILE_H
#define FILE_H

#include <stddef.h>

typedef struct {
    char **lines;
    size_t count;
    size_t capacity;
    int crlf;               
} FileBuffer;

int load_file(const char *path, FileBuffer *buf);
int save_file(const char *path, const FileBuffer *buf);
void free_file(FileBuffer *buf);
int buffer_insert_line(FileBuffer *buf, size_t row, char *text);
char *buffer_remove_line(FileBuffer *buf, size_t row);

#endif