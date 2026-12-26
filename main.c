#include <stdio.h>

#include "vim.h"
#include "file.h"

int main(int argc, char *argv[])
{
    Editor editor = {0};
    FileBuffer buffer = {0};

    if (argc != 2) {
        printf("Usage: ./minivim <filename>\n");
        return 1;
    }
    if (!load_file(argv[1], &buffer)) {
        printf("Cannot open (unreadable, binary or too large): %s\n", argv[1]);
        return 1;
    }
    if (!editor_init(&editor.state, &buffer)) {
        printf("Out of memory\n");
        free_file(&buffer);
        return 1;
    }

    init_editor(&editor);
    snprintf(editor.filename, sizeof(editor.filename), "%s", argv[1]);
    run_editor(&editor);
    close_editor(&editor);
    editor_free(&editor.state);
    free_file(&buffer);
    return 0;
}