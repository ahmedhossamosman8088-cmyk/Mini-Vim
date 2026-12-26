#ifndef VIM_H
#define VIM_H
#include "file.h"
#include "editor.h"

#include <stdbool.h>

typedef enum {
    NORMAL_MODE,
    INSERT_MODE,
    COMMAND_MODE
} EditorMode;

typedef struct {
    int x;
    int y;
} Cursor;

typedef struct {
    EditorState state;
    EditorMode mode;
    size_t top_row;
    size_t left_col;
    size_t want_col;      
    bool pending_d;       
    char filename[256];
    char message[256];
    bool running;
} Editor;

void init_editor(Editor *editor);
void run_editor(Editor *editor);
void close_editor(Editor *editor);

#endif