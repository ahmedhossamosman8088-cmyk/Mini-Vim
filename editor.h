#ifndef EDITOR_H
#define EDITOR_H

#include <stddef.h>
#include "file.h"

typedef struct {
    size_t row;
    size_t col;
    FileBuffer *buffer;
} EditorState;

void editor_init(EditorState *ed, FileBuffer *buf);
int editor_insert_char(EditorState *ed, char c);
int editor_delete_char(EditorState *ed);
int editor_insert_newline(EditorState *ed);
void editor_move_cursor(EditorState *ed, int drow, int dcol);

#endif