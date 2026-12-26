#ifndef HISTORY_H
#define HISTORY_H

#include "file.h"

#define HISTORY_LIMIT 1000

typedef struct {
    size_t row;
    size_t col;
} Position;

typedef struct History History;

History *history_create(void);
void history_destroy(History *h);

void history_begin(History *h, Position cursor);
void history_end(History *h);

int history_replace_line(History *h, FileBuffer *buf, Position at, char *text);
int history_insert_line(History *h, FileBuffer *buf, Position at, char *text);
int history_delete_line(History *h, FileBuffer *buf, Position at);

int history_undo(History *h, FileBuffer *buf, Position *cursor);
int history_redo(History *h, FileBuffer *buf, Position *cursor);

int history_is_modified(const History *h);
void history_mark_saved(History *h);

#endif
