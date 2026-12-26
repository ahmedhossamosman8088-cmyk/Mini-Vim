#include "editor.h"
#include <stdlib.h>
#include <string.h>

int editor_init(EditorState *ed, FileBuffer *buf) {
    if (!ed) {
        return 0;
    }

    ed->buffer = buf;
    ed->row = 0;
    ed->col = 0;
    ed->history = history_create();
    return ed->history != NULL;
}

void editor_free(EditorState *ed) {
    history_destroy(ed->history);
}

int editor_open_line(EditorState *ed, size_t row) {
    char *empty_line = calloc(1, 1);
    Position at = { row, 0 };

    if (!history_insert_line(ed->history, ed->buffer, at, empty_line)) {
        return 0;
    }
    ed->row = row;
    ed->col = 0;
    return 1;
}

int editor_insert_char(EditorState *ed, char c) {
    if (!ed || !ed->buffer) {
        return 0;
    }

    FileBuffer *buf = ed->buffer;

    if (buf->count == 0 && !editor_open_line(ed, 0)) {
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

    Position at = { ed->row, ed->col };
    if (!history_save_line(ed->history, buf, at)) {
        return 0;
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
        Position at = { ed->row, ed->col };
        if (!history_save_line(ed->history, buf, at)) {
            return 0;
        }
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

    Position above = { prev_row, prev_len };
    if (!history_save_line(ed->history, buf, above)) {
        return 0;
    }

    char *merged = realloc(prev_line, prev_len + len + 1);
    if (!merged) {
        return 0;
    }

    memcpy(merged + prev_len, line, len + 1);
    buf->lines[prev_row] = merged;

    Position current = { ed->row, 0 };
    if (!history_delete_line(ed->history, buf, current)) {
        return 0;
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

    if (buf->count == 0 && !editor_open_line(ed, 0)) {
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

    size_t right_len = len - ed->col;
    char *right_part = malloc(right_len + 1);
    if (!right_part) {
        return 0;
    }
    memcpy(right_part, line + ed->col, right_len + 1);

    Position at = { ed->row, ed->col };
    Position next = { ed->row + 1, 0 };
    if (!history_insert_line(ed->history, buf, next, right_part)
        || !history_save_line(ed->history, buf, at)) {
        return 0;
    }

    line[ed->col] = '\0';
    char *shrunk = realloc(line, ed->col + 1);
    buf->lines[ed->row] = shrunk ? shrunk : line;

    ed->row = next.row;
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

int editor_delete_at_cursor(EditorState *ed) {
    if (ed->row >= ed->buffer->count
        || ed->col >= strlen(ed->buffer->lines[ed->row])) {
        return 1;
    }
    ed->col++;
    return editor_delete_char(ed);
}

int editor_delete_line(EditorState *ed) {
    if (ed->buffer->count == 0) {
        return 1;
    }
    Position at = { ed->row, ed->col };
    if (!history_delete_line(ed->history, ed->buffer, at)) {
        return 0;
    }
    if (ed->row > 0 && ed->row >= ed->buffer->count) {
        ed->row--;
    }
    ed->col = ed->buffer->count
              ? strspn(ed->buffer->lines[ed->row], " \t") : 0;
    return 1;
}