#include "osk.h"

#include <string.h>

static const char lower[RR95_OSK_ACTION_ROW][RR95_OSK_COLS + 1] = {"1234567890", "qwertyuiop", "asdfghjkl-",
                                                                   "zxcvbnm._@"};
static const char upper[RR95_OSK_ACTION_ROW][RR95_OSK_COLS + 1] = {"!?#$%&*()=", "QWERTYUIOP", "ASDFGHJKL+",
                                                                   "ZXCVBNM,:/"};

/* the action row: Shift, Space, Delete, OK - first column and width of each */
static const struct { RROskKind kind; int first, span; } actions[] = {
    {RR95_OSK_SHIFT, 0, 3}, {RR95_OSK_SPACE, 3, 3}, {RR95_OSK_DELETE, 6, 2}, {RR95_OSK_DONE, 8, 2}};
enum { ACTIONS = sizeof actions / sizeof actions[0] };

static int wrap(int value, int count) { return ((value % count) + count) % count; }

static int action_at(int col)
{
    for (int i = 0; i < ACTIONS; ++i)
        if (col >= actions[i].first && col < actions[i].first + actions[i].span) return i;
    return 0;
}

void rr95_osk_reset(RROsk *osk)
{
    if (osk) *osk = (RROsk){1, 0, false};   /* (on "q") */
}

RROskKind rr95_osk_key(const RROsk *osk, int row, int col, char *c, int *first, int *span)
{
    row = wrap(row, RR95_OSK_ROWS);
    col = wrap(col, RR95_OSK_COLS);
    if (c) *c = 0;
    if (row == RR95_OSK_ACTION_ROW) {
        int a = action_at(col);
        if (first) *first = actions[a].first;
        if (span) *span = actions[a].span;
        if (c && actions[a].kind == RR95_OSK_SPACE) *c = ' ';
        return actions[a].kind;
    }
    if (first) *first = col;
    if (span) *span = 1;
    if (c) *c = (osk && osk->caps ? upper : lower)[row][col];
    return RR95_OSK_CHAR;
}

void rr95_osk_move(RROsk *osk, int dx, int dy)
{
    if (!osk) return;
    if (dy) osk->row = wrap(osk->row + (dy > 0 ? 1 : -1), RR95_OSK_ROWS);
    if (!dx) return;
    if (osk->row == RR95_OSK_ACTION_ROW) {   /* a whole key at a time */
        int a = wrap(action_at(osk->col) + (dx > 0 ? 1 : -1), ACTIONS);
        osk->col = actions[a].first;
    } else {
        osk->col = wrap(osk->col + (dx > 0 ? 1 : -1), RR95_OSK_COLS);
    }
}

void rr95_osk_delete(char *text)
{
    size_t length = text ? strlen(text) : 0;
    if (length) text[length - 1] = 0;
}

RROskKind rr95_osk_press(RROsk *osk, char *text, size_t bytes)
{
    char c;
    RROskKind kind = rr95_osk_key(osk, osk ? osk->row : 0, osk ? osk->col : 0, &c, NULL, NULL);
    if (kind == RR95_OSK_SHIFT && osk) osk->caps = !osk->caps;
    else if (kind == RR95_OSK_DELETE) rr95_osk_delete(text);
    else if ((kind == RR95_OSK_CHAR || kind == RR95_OSK_SPACE) && text && bytes) {
        size_t length = strlen(text);
        if (length + 1 < bytes) {
            text[length] = c;
            text[length + 1] = 0;
        }
    }
    return kind;
}
