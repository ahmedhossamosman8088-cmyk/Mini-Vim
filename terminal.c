#include <stdio.h>
#include <string.h>
#include "terminal.h"
#include "vim_io.h"

#define SCREEN_ROWS 30
#define SCREEN_COLS 100
#define TEXT_ROWS 28  

static void scroll_view(Editor *editor){
    size_t row = editor->state.row;
    size_t col = editor->state.col;

    if (row < editor->top_row)
        editor->top_row = row;
    else if (row >= editor->top_row + TEXT_ROWS)
        editor->top_row = row - TEXT_ROWS + 1;

    if (col < editor->left_col)
        editor->left_col = col;
    else if (col >= editor->left_col + SCREEN_COLS)
        editor->left_col = col - SCREEN_COLS + 1;
}

void draw_screen(Editor *editor){
    const FileBuffer *buf = editor->state.buffer;
    scroll_view(editor);
    move_cursor(1, 1);
    printf("\033[K");
    move_cursor(1, 45);
    printf("--MiniVim--");

    for (int i = 0; i < TEXT_ROWS; i++) {
        size_t line_no = editor->top_row + i;
        move_cursor(i + 2, 1);

        if (line_no < buf->count) {
            const char *line = buf->lines[line_no];
            size_t len = strlen(line);
            for (size_t c = editor->left_col;
                 c < len && c < editor->left_col + SCREEN_COLS; c++) {
                unsigned char ch = (unsigned char)line[c];
                putchar(ch == '\t' ? ' ' : (ch < 32 || ch > 126) ? '?' : ch);
            }
        } else {
            printf("\033[1;34m~\033[0m");
        }
        printf("\033[K");
    }

    draw_status_bar(editor);
    place_cursor(editor);
    fflush(stdout);
}

void draw_status_bar(Editor *editor){
    move_cursor(SCREEN_ROWS, 1);

    if (editor->mode == NORMAL_MODE)
        printf("-- NORMAL MODE --");
    else if (editor->mode == INSERT_MODE)
        printf("-- INSERT MODE --");
    else if (editor->mode == COMMAND_MODE)
        printf("-- COMMAND MODE --");

    printf(" | %zu,%zu", editor->state.row + 1, editor->state.col + 1);
    printf(" | %.30s%s", editor->filename,
           history_is_modified(editor->state.history) ? " [+]" : "");

    if (editor->message[0] != '\0')
        printf(" | %s", editor->message);

    printf("\033[K");
}

void place_cursor(Editor *editor){
    move_cursor((int)(editor->state.row - editor->top_row) + 2, (int)(editor->state.col - editor->left_col) + 1);
}
