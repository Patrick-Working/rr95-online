#ifndef RR95_OSK_H
#define RR95_OSK_H

/* An on-screen keyboard for typing with a controller (the lobby's password panel): four rows of ten characters and
 * a row of four wider keys - Shift, Space, Delete, OK. The highlight wraps at every edge. */
#include <stdbool.h>
#include <stddef.h>

enum { RR95_OSK_COLS = 10, RR95_OSK_ROWS = 5, RR95_OSK_ACTION_ROW = 4 };

typedef enum { RR95_OSK_CHAR, RR95_OSK_SHIFT, RR95_OSK_SPACE, RR95_OSK_DELETE, RR95_OSK_DONE } RROskKind;

typedef struct RROsk {
    int row, col;   /* the highlighted cell (in the action row, any column the key covers) */
    bool caps;      /* Shift: capitals, and symbols on the number row */
} RROsk;

void rr95_osk_reset(RROsk *osk);
/* the key at a cell: its kind, its character (CHAR), and the columns it covers */
RROskKind rr95_osk_key(const RROsk *osk, int row, int col, char *c, int *first, int *span);
void rr95_osk_move(RROsk *osk, int dx, int dy);
/* the highlighted key pressed: types into text (bytes with its NUL), Delete removes the last character, Shift turns
 * capitals on or off; OK changes nothing (the caller confirms). Returns what was pressed. */
RROskKind rr95_osk_press(RROsk *osk, char *text, size_t bytes);
void rr95_osk_delete(char *text);

#endif
