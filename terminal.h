#ifndef TERMINAL_H
#define TERMINAL_H

#include "vim.h"

void draw_screen(Editor *editor);
void draw_status_bar(Editor *editor);
void place_cursor(Editor *editor);

#endif