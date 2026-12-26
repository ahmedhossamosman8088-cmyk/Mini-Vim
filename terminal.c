#include <stdio.h>
#include "terminal.h"
#include "vim_io.h"

#define SCREEN_ROWS 30
#define SCREEN_COLS 100

void draw_screen(Editor *editor)
{
    int i;
    clear_screen();
    move_cursor(0, 45);
    printf("--MiniVim--");
    move_cursor(1, 0);
    printf("\033[1;34m");
    for (i = 2; i < SCREEN_ROWS - 1; i++){
        printf("~\n");
    }
    draw_status_bar(editor);
    place_cursor(editor);
}

void draw_status_bar(Editor *editor)
{
    move_cursor(SCREEN_ROWS, 1);

    if (editor->mode == NORMAL_MODE)
        printf("-- NORMAL MODE --");
    else if (editor->mode == INSERT_MODE)
        printf("-- INSERT MODE --");
    else if (editor->mode == COMMAND_MODE)
        printf("-- COMMAND MODE --");    

    printf(" | %s", editor->filename);

    printf("\033[K");
}

void place_cursor(Editor *editor)
{
    move_cursor(editor->cursor.x + 1,editor->cursor.y + 1);
}
