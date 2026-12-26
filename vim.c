#include <stdio.h>
#include <string.h>
#include "vim.h"
#include "terminal.h"
#include "vim_io.h"

void init_editor(Editor *editor){
    editor->mode = NORMAL_MODE;
    editor->top_row = 0;
    editor->left_col = 0;
    editor->modified = false;
    editor->running = true;
    editor->message[0] = '\0';
}

static void clamp_cursor(Editor *editor){
    EditorState *st = &editor->state;

    editor_move_cursor(st, 0, 0);
    if (st->buffer->count == 0)
        return;

    size_t len = strlen(st->buffer->lines[st->row]);
    if (len > 0 && st->col >= len)
        st->col = len - 1;
}

static void handle_normal(Editor *editor, int key){
    EditorState *st = &editor->state;

    if (key == 'h')
        editor_move_cursor(st, 0, -1);
    else if (key == 'l')
        editor_move_cursor(st, 0, 1);
    else if (key == 'j')
        editor_move_cursor(st, 1, 0);
    else if (key == 'k')
        editor_move_cursor(st, -1, 0);
    else if (key == 'i'){
        editor->mode = INSERT_MODE;
        return;
    }
    else if (key == ':'){
        editor->mode = COMMAND_MODE;
        return;
    }
    clamp_cursor(editor);
}

static void handle_insert(Editor *editor, int key){
    EditorState *st = &editor->state;
    int changed = 0;

    if (key == VIM_KEY_ESC){
        editor->mode = NORMAL_MODE;
        editor_move_cursor(st, 0, -1);
        clamp_cursor(editor);
    }
    else if (key == VIM_KEY_ENTER)
        changed = editor_insert_newline(st);
    else if (key == VIM_KEY_BACKSPACE)
        changed = editor_delete_char(st);
    else if (key == '\t' || (key >= 32 && key <= 126))
        changed = editor_insert_char(st, (char)key);

    if (changed)
        editor->modified = true;
}

static int write_file(Editor *editor){
    if (!save_file(editor->filename, editor->state.buffer)){
        snprintf(editor->message, sizeof(editor->message), "Error: could not save");
        return 0;
    }
    editor->modified = false;
    snprintf(editor->message, sizeof(editor->message), "Saved");
    return 1;
}

static void handle_command(Editor *editor){
    char cmd[64];

    draw_screen(editor);
    move_cursor(30, 1);
    printf("\033[K:");
    fflush(stdout);

    if (vim_read_line(cmd, sizeof(cmd)) != 0){
        editor->running = false;
        return;
    }
    editor->mode = NORMAL_MODE;

    if (strcmp(cmd, "w") == 0)
        write_file(editor);
    else if (strcmp(cmd, "q") == 0){
        if (editor->modified)
            snprintf(editor->message, sizeof(editor->message),
                     "Unsaved changes (use :wq or :q!)");
        else
            editor->running = false;
    }
    else if (strcmp(cmd, "q!") == 0)
        editor->running = false;
    else if (strcmp(cmd, "wq") == 0){
        if (write_file(editor))
            editor->running = false;
    }
    else
        snprintf(editor->message, sizeof(editor->message), "Unknown command");
}

void run_editor(Editor *editor){
    clear_screen();
    while (editor->running){
        if (editor->mode == COMMAND_MODE){
            handle_command(editor);
            continue;
        }

        draw_screen(editor);

        int key = read_key();
        if (key == VIM_KEY_EOF){
            editor->running = false;
            break;
        }
        editor->message[0] = '\0';

        if (editor->mode == NORMAL_MODE)
            handle_normal(editor, key);
        else
            handle_insert(editor, key);
    }
}

void close_editor(Editor *editor){
    (void)editor;
    clear_screen();
    printf("Mini-Vim closed.\n");
}