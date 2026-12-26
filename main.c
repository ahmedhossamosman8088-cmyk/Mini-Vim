#include <stdio.h>
#include <string.h>
#include <errno.h>
#include "vim.h"
#include "editor.h"
#include "file.h"

int main(int argc, char *argv[]) {
    Editor editor = {0};

    if (argc < 2) {
        printf("Usage: ./minivim <filename>\n");
        return 1;
    }

   FileBuffer buffer = {0};
    if (!load_file(argv[1], &buffer)) {
    if (errno == ENOENT) {
        buffer.lines = NULL;
        buffer.count = 0;
        buffer.capacity = 0;
    } else {
        printf("Failed to open file: %s\n", argv[1]);
        return 1;
    }
}


    init_editor(&editor);
    editor_init(&editor.state, &buffer);
    snprintf(editor.filename, sizeof(editor.filename), "%s", argv[1]);
    run_editor(&editor);
    close_editor(&editor);
    free_file(&buffer);
    return 0;
}