#include "editor.h"

void editor_init(EditorState *ed, FileBuffer *buf) {
    if (!ed) {
        return;
    }

    ed->buffer = buf;
    ed->row = 0;
    ed->col = 0;
}