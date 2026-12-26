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
int editor_delete_char(EditorState *ed) {
    if (!ed || !ed->buffer) {
        return 0;
    }

    FileBuffer *buf = ed->buffer;
    if (buf->count == 0 || !buf->lines) {
        return 0;
    }

    if (ed->row >= buf->count) {
        ed->row = buf->count - 1;
    }

    char *line = buf->lines[ed->row];
    size_t len = strlen(line);
    if (ed->col > len) {
        ed->col = len;
    }

    if (ed->col > 0) {
        memmove(line + ed->col - 1, line + ed->col, len - ed->col + 1);
        char *shrunk = realloc(line, len);
        buf->lines[ed->row] = shrunk ? shrunk : line;
        ed->col--;
        return 1;
    }

    if (ed->row == 0) {
        return 0;
    }

    size_t prev_row = ed->row - 1;
    char *prev_line = buf->lines[prev_row];
    size_t prev_len = strlen(prev_line);

    char *merged = realloc(prev_line, prev_len + len + 1);
    if (!merged) {
        return 0;
    }

    memcpy(merged + prev_len, line, len + 1);
    buf->lines[prev_row] = merged;

    free(line);

    for (size_t i = ed->row; i + 1 < buf->count; i++) {
        buf->lines[i] = buf->lines[i + 1];
    }

    buf->count--;
    buf->lines[buf->count] = NULL;

    if (buf->count > 0) {
        char **shrunk_lines = realloc(buf->lines, buf->count * sizeof(char *));
        if (shrunk_lines) {
            buf->lines = shrunk_lines;
            buf->capacity = buf->count;
        }
    }

    ed->row = prev_row;
    ed->col = prev_len;
    return 1;
}

int editor_insert_newline(EditorState *ed) {
    if (!ed || !ed->buffer) {
        return 0;
    }

    FileBuffer *buf = ed->buffer;

    if (buf->count == 0) {
        char **new_lines = realloc(buf->lines, sizeof(char *) * 2);
        if (!new_lines) {
            return 0;
        }
        buf->lines = new_lines;
        buf->capacity = 2;

        char *first = malloc(1);
        char *second = malloc(1);
        if (!first || !second) {
            free(first);
            free(second);
            return 0;
        }
        first[0] = '\0';
        second[0] = '\0';

        buf->lines[0] = first;
        buf->lines[1] = second;
        buf->count = 2;
        ed->row = 1;
        ed->col = 0;
        return 1;
    }

    if (ed->row >= buf->count) {
        ed->row = buf->count - 1;
    }

    char *line = buf->lines[ed->row];
    size_t len = strlen(line);
    if (ed->col > len) {
        ed->col = len;
    }

    size_t right_len = len - ed->col;
    char *right_part = malloc(right_len + 1);
    if (!right_part) {
        return 0;
    }
    memcpy(right_part, line + ed->col, right_len + 1);

    line[ed->col] = '\0';
    char *shrunk = realloc(line, ed->col + 1);
    buf->lines[ed->row] = shrunk ? shrunk : line;

    size_t new_count = buf->count + 1;
    if (new_count > buf->capacity) {
        size_t new_cap = buf->capacity > 0 ? buf->capacity * 2 : 2;
        while (new_cap < new_count) {
            new_cap *= 2;
        }
        char **new_lines = realloc(buf->lines, new_cap * sizeof(char *));
        if (!new_lines) {
            free(right_part);
            return 0;
        }
        buf->lines = new_lines;
        buf->capacity = new_cap;
    }

    size_t insert_row = ed->row + 1;
    for (size_t i = buf->count; i > insert_row; i--) {
        buf->lines[i] = buf->lines[i - 1];
    }

    buf->lines[insert_row] = right_part;
    buf->count = new_count;

    ed->row = insert_row;
    ed->col = 0;
    return 1;
}

void editor_move_cursor(EditorState *ed, int drow, int dcol) {
    if (!ed || !ed->buffer) {
        return;
    }

    FileBuffer *buf = ed->buffer;
    if (buf->count == 0 || !buf->lines) {
        ed->row = 0;
        ed->col = 0;
        return;
    }

    long long target_row = (long long)ed->row + (long long)drow;
    if (target_row < 0) {
        target_row = 0;
    } else if ((size_t)target_row >= buf->count) {
        target_row = (long long)(buf->count - 1);
    }
    ed->row = (size_t)target_row;

    char *line = buf->lines[ed->row];
    size_t line_len = line ? strlen(line) : 0;

    long long target_col = (long long)ed->col + (long long)dcol;
    if (target_col < 0) {
        target_col = 0;
    } else if ((size_t)target_col > line_len) {
        target_col = (long long)line_len;
    }
    ed->col = (size_t)target_col;
}