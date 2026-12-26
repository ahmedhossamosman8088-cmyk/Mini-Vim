#include <stdio.h>
#include "vim.h"
#include "terminal.h"
#include "vim_io.h"

void init_editor(Editor *editor){
    editor->cursor.x = 0;
    editor->cursor.y = 0;

    editor->mode = NORMAL_MODE;
    editor->running = 1;
}

void run_editor(Editor *editor){
    int key;

    while (editor->running){
        draw_screen(editor);

        key = read_key();
        if (key == VIM_KEY_EOF){
            editor->running = 0;
            break;
        }
        if (editor->mode == NORMAL_MODE){
            if (key == 'h' && editor->cursor.x > 0)
                editor->cursor.x--;

            else if (key == 'l')
                editor->cursor.x++;

            else if (key == 'j')
                editor->cursor.y++;

            else if (key == 'k' && editor->cursor.y > 0)
                editor->cursor.y--;

            else if (key == 'i')
                editor->mode = INSERT_MODE;

            else if (key == 'q')
                editor->running = 0;
        }

        else if (editor->mode == INSERT_MODE){
            if (key == VIM_KEY_ESC)
                editor->mode = NORMAL_MODE;
        }
    }
}

void close_editor(Editor *editor){
    (void)editor;
    clear_screen();
    printf("Mini-Vim closed.\n");
}