#include <stdio.h>

#include "vim.h"
#include "editor.h"
#include "file.h"

int main(int argc, char *argv[]) {
    Editor editor;

    if (argc < 2) {
        printf("Usage: ./minivim <filename>\n");
        return 1;
    }
    init_editor(&editor);
    if(!open_file(&editor, argv[1])) {
        close_editor(&editor);
        return 1;
    }
    run_editor(&editor);
    close_editor(&editor);
    return 0;
}