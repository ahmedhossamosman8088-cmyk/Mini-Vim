#ifndef VIM_H
#define VIM_H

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
    Cursor cursor;
    EditorMode mode;
    char **lines;
    int num_lines;
    char filename[256];
    bool running;
    bool modified;
} Editor;

void init_editor(Editor *editor);
void run_editor(Editor *editor);
void close_editor(Editor *editor);

#endif