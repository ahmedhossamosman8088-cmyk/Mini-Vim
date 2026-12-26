#include "editor.h"
#include <stdlib.h>
#include <string.h>

void editor_init(EditorState *ed, FileBuffer *buf) {
    if (!ed) {
        return;
    }

    ed->buffer = buf;
    ed->row = 0;
    ed->col = 0;
}

int editor_insert_char(EditorState *ed, char c) {
    if (!ed || !ed->buffer) {
        return 0;
    }

    FileBuffer *buf = ed->buffer;

    if (buf->count == 0) {
        char **new_lines = realloc(buf->lines, sizeof(char *));
        if (!new_lines) {
            return 0;
        }
        buf->lines = new_lines;

        char *empty_line = malloc(1);
        if (!empty_line) {
            return 0;
        }
        empty_line[0] = '\0';

        buf->lines[0] = empty_line;
        buf->count = 1;
        buf->capacity = 1;
        ed->row = 0;
        ed->col = 0;
    }

    if (ed->row >= buf->count) {
        ed->row = buf->count - 1;
    }

    char *line = buf->lines[ed->row];
    size_t len = strlen(line);

    if (ed->col > len) {
        ed->col = len;
    }

    char *resized = realloc(line, len + 2);
    if (!resized) {
        return 0;
    }
    line = resized;

    memmove(line + ed->col + 1, line + ed->col, len - ed->col + 1);
    line[ed->col] = c;

    buf->lines[ed->row] = line;
    ed->col++;
    return 1;
}