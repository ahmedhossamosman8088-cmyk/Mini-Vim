#ifndef EDITOR_H
#define EDITOR_H

#include <stddef.h>
#include "file.h"
#include "History.h"

typedef struct {
    size_t row;
    size_t col;
    FileBuffer *buffer;
    History *history;
} EditorState;

int editor_init(EditorState *ed, FileBuffer *buf);
int editor_insert_char(EditorState *ed, char c);
int editor_delete_char(EditorState *ed);
int editor_insert_newline(EditorState *ed);
void editor_move_cursor(EditorState *ed, int drow, int dcol);
void editor_free(EditorState *ed);
int editor_open_line(EditorState *ed, size_t row);
int editor_delete_at_cursor(EditorState *ed);
int editor_delete_line(EditorState *ed);

#endif