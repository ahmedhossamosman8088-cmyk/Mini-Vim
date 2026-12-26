#include "History.h"
#include <stdlib.h>
#include <string.h>

typedef enum { OP_REPLACE, OP_INSERT, OP_DELETE } OpType;

typedef struct {
    OpType type;
    size_t row;
    char *text;           
} Op;

typedef struct {
    Op *ops;
    size_t count, capacity;
    Position before, after;
    unsigned long rev_before, rev_after;
} Change;

typedef struct {
    Change items[HISTORY_LIMIT];
    size_t count;
} Stack;

struct History {
    Stack undo, redo;
    Change current;
    unsigned long revision, last_revision, saved_revision;
};

static void change_free(Change *c){
    for (size_t i = 0; i < c->count; i++)
        free(c->ops[i].text);
    free(c->ops);
    memset(c, 0, sizeof(*c));
}

static void stack_clear(Stack *s){
    while (s->count > 0)
        change_free(&s->items[--s->count]);
}

static void stack_push(Stack *s, Change c){
    if (s->count == HISTORY_LIMIT) {
        change_free(&s->items[0]);
        memmove(s->items, s->items + 1, (--s->count) * sizeof(Change));
    }
    s->items[s->count++] = c;
}

History *history_create(void){
    return calloc(1, sizeof(History));
}

void history_destroy(History *h){
    if (!h)
        return;
    stack_clear(&h->undo);
    stack_clear(&h->redo);
    change_free(&h->current);
    free(h);
}

void history_begin(History *h, Position cursor){
    h->current.before = cursor;
}

void history_end(History *h){
    if (h->current.count == 0)
        return;                           /* nothing changed */
    h->current.rev_before = h->revision;
    h->current.rev_after = h->revision = ++h->last_revision;
    stack_push(&h->undo, h->current);
    memset(&h->current, 0, sizeof(h->current));
    stack_clear(&h->redo);
}

static Op *reserve_op(History *h){
    Change *c = &h->current;
    if (c->count == c->capacity) {
        size_t cap = c->capacity ? c->capacity * 2 : 4;
        Op *ops = realloc(c->ops, cap * sizeof(*ops));
        if (!ops)
            return NULL;
        c->ops = ops;
        c->capacity = cap;
    }
    return &c->ops[c->count];
}

static void commit_op(History *h, OpType type, Position at, char *text){
    Change *c = &h->current;
    if (c->count == 0)
        c->after = at;
    c->ops[c->count++] = (Op){ type, at.row, text };
}

int history_replace_line(History *h, FileBuffer *buf, Position at, char *text){
    if (!text)
        return 0;
    Change *c = &h->current;
    /* Typing on the same line: the original is already saved. */
    if (c->count > 0 && c->ops[c->count - 1].row == at.row
        && c->ops[c->count - 1].type != OP_DELETE) {
        free(buf->lines[at.row]);
    } else {
        if (!reserve_op(h)) {
            free(text);
            return 0;
        }
        commit_op(h, OP_REPLACE, at, buf->lines[at.row]);
    }
    buf->lines[at.row] = text;
    return 1;
}

int history_insert_line(History *h, FileBuffer *buf, Position at, char *text){
    if (!text || !reserve_op(h) || !buffer_insert_line(buf, at.row, text)) {
        free(text);
        return 0;
    }
    commit_op(h, OP_INSERT, at, NULL);
    return 1;
}

int history_delete_line(History *h, FileBuffer *buf, Position at){
    if (!reserve_op(h))
        return 0;
    commit_op(h, OP_DELETE, at, buffer_remove_line(buf, at.row));
    return 1;
}

static void flip(FileBuffer *buf, Op *op){
    if (op->type == OP_REPLACE) {
        char *tmp = buf->lines[op->row];
        buf->lines[op->row] = op->text;
        op->text = tmp;
    } else if (op->type == OP_INSERT) {
        op->text = buffer_remove_line(buf, op->row);
        op->type = OP_DELETE;
    } else if (buffer_insert_line(buf, op->row, op->text)) {
        op->text = NULL;
        op->type = OP_INSERT;
    }
}

int history_undo(History *h, FileBuffer *buf, Position *cursor){
    if (h->undo.count == 0)
        return 0;
    Change c = h->undo.items[--h->undo.count];
    for (size_t i = c.count; i > 0; i--)
        flip(buf, &c.ops[i - 1]);
    *cursor = c.before;
    h->revision = c.rev_before;
    stack_push(&h->redo, c);
    return 1;
}

int history_redo(History *h, FileBuffer *buf, Position *cursor){
    if (h->redo.count == 0)
        return 0;
    Change c = h->redo.items[--h->redo.count];
    for (size_t i = 0; i < c.count; i++)
        flip(buf, &c.ops[i]);
    *cursor = c.after;
    h->revision = c.rev_after;
    stack_push(&h->undo, c);
    return 1;
}

int history_is_modified(const History *h){
    return h->revision != h->saved_revision || h->current.count > 0;
}

void history_mark_saved(History *h){
    h->saved_revision = h->revision;
}