#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "vim.h"
#include "terminal.h"
#include "vim_io.h"

void init_editor(Editor *editor){
    editor->mode = NORMAL_MODE;
    editor->top_row = 0;
    editor->left_col = 0;
    editor->want_col = 0;
    editor->pending_d = false;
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

static Position cursor_of(const EditorState *st){
    Position p = { st->row, st->col };
    return p;
}

static void undo_or_redo(Editor *editor, int undo){
    EditorState *st = &editor->state;
    Position p = cursor_of(st);
    int done = undo ? history_undo(st->history, st->buffer, &p):
     history_redo(st->history, st->buffer, &p);

    if (!done){
        snprintf(editor->message, sizeof(editor->message), "%s",
                 undo ? "Already at oldest change" : "Already at newest change");
        return;
    }
    st->row = p.row;
    st->col = p.col;
}

static void move_vertical(Editor *editor, int step){
    editor_move_cursor(&editor->state, step, 0);
    editor->state.col = editor->want_col;
    clamp_cursor(editor);
}

static void handle_normal(Editor *editor, int key){
    EditorState *st = &editor->state;
    static bool pending_g = false;

    if (pending_g){
        pending_g = false;
        if (key != 'g')
            return;
        st->row = 0;
        st->col = 0;
        clamp_cursor(editor);
        editor->want_col = st->col;
        return;
    }

    if (editor->pending_d){
        editor->pending_d = false;
        if (key != 'd')
            return;
        history_begin(st->history, cursor_of(st));
        editor_delete_line(st);
        history_end(st->history);
    }
    else if (key == 'g'){
        pending_g = true;
        return;
    }
    else if (key == 'd'){
        editor->pending_d = true;
        return;
    }
    else if (key == '0')
        st->col = 0;
    else if (key == '$')
        st->col = (st->buffer->count > 0) ? strlen(st->buffer->lines[st->row]) : 0;
    else if (key == 'G'){
        if (st->buffer->count > 0){
            st->row = st->buffer->count - 1;
            st->col = 0;
        }
    }
    else if (key == 'j' || key == 'k'){
        move_vertical(editor, key == 'j' ? 1 : -1);
        return;
    }
    else if (key == 'h')
        editor_move_cursor(st, 0, -1);
    else if (key == 'l')
        editor_move_cursor(st, 0, 1);
    else if (key == 'u')
        undo_or_redo(editor, 1);
    else if (key == VIM_KEY_CTRL_R)
        undo_or_redo(editor, 0);
    else if (key == 'x'){
        history_begin(st->history, cursor_of(st));
        editor_delete_at_cursor(st);
        history_end(st->history);
    }
    else if (key == 'i' || key == 'a' || key == 'o' || key == 'O'){
        history_begin(st->history, cursor_of(st));
        if (key == 'a' && st->buffer->count > 0
            && st->buffer->lines[st->row][0] != '\0')
            st->col++;
        else if (key == 'o' || key == 'O')
            editor_open_line(st, key == 'o' && st->buffer->count > 0
                                 ? st->row + 1 : st->row);
        editor->mode = INSERT_MODE;
        return;
    }
    else if (key == ':'){
        editor->mode = COMMAND_MODE;
        return;
    }
    else
        return;

    clamp_cursor(editor);
    editor->want_col = st->col;
}

static void handle_insert(Editor *editor, int key){
    EditorState *st = &editor->state;

    if (key == VIM_KEY_ESC){
        history_end(st->history);
        editor->mode = NORMAL_MODE;
        editor_move_cursor(st, 0, -1);
        clamp_cursor(editor);
        editor->want_col = st->col;
    }
    else if (key == VIM_KEY_ENTER)
        editor_insert_newline(st);
    else if (key == VIM_KEY_BACKSPACE)
        editor_delete_char(st);
    else if (key >= 32 && key <= 126){
       
    if (st->col >= 99 && st->buffer->lines[st->row][st->col] == '\0')
        editor_insert_newline(st);
    editor_insert_char(st, (char)key);
    }
}

static int write_file(Editor *editor){
    if (!save_file(editor->filename, editor->state.buffer)){
        snprintf(editor->message, sizeof(editor->message), "Error: could not save");
        return 0;
    }
    history_mark_saved(editor->state.history);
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

    if (cmd[0] == '\0' || strchr(cmd, VIM_KEY_ESC))
        return;

    if (strcmp(cmd, "w") == 0)
        write_file(editor);
    else if (strcmp(cmd, "q") == 0){
        if (history_is_modified(editor->state.history))
            snprintf(editor->message, sizeof(editor->message),
                     "E37: No write since last change (add ! to override)");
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