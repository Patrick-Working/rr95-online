/* The on-screen keyboard (src/features/osk.c): moving, wrapping, the action row, typing, Shift, Delete, the limit. */
#include "../src/features/osk.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

static char at(const RROsk *osk)
{
    char c;
    rr95_osk_key(osk, osk->row, osk->col, &c, NULL, NULL);
    return c;
}

static void test_moving(void)
{
    RROsk osk;
    rr95_osk_reset(&osk);
    CHECK(at(&osk) == 'q' && !osk.caps);
    rr95_osk_move(&osk, -1, 0);   /* wraps left */
    CHECK(at(&osk) == 'p');
    rr95_osk_move(&osk, 0, -1);
    CHECK(at(&osk) == '0');
    rr95_osk_move(&osk, 0, -1);   /* wraps up into the action row: the key under column 9 is OK */
    CHECK(osk.row == RR95_OSK_ACTION_ROW && rr95_osk_key(&osk, osk.row, osk.col, NULL, NULL, NULL) == RR95_OSK_DONE);
    rr95_osk_move(&osk, 1, 0);    /* a whole key at a time, wrapping to Shift */
    CHECK(rr95_osk_key(&osk, osk.row, osk.col, NULL, NULL, NULL) == RR95_OSK_SHIFT && osk.col == 0);
    rr95_osk_move(&osk, 1, 0);
    CHECK(rr95_osk_key(&osk, osk.row, osk.col, NULL, NULL, NULL) == RR95_OSK_SPACE && osk.col == 3);
    rr95_osk_move(&osk, -1, 0);
    rr95_osk_move(&osk, -1, 0);
    CHECK(rr95_osk_key(&osk, osk.row, osk.col, NULL, NULL, NULL) == RR95_OSK_DONE && osk.col == 8);
    rr95_osk_move(&osk, 0, 1);    /* wraps down to the number row, same column */
    CHECK(at(&osk) == '9');
    int first, span;
    CHECK(rr95_osk_key(&osk, RR95_OSK_ACTION_ROW, 7, NULL, &first, &span) == RR95_OSK_DELETE && first == 6 && span == 2);
}

static void test_typing(void)
{
    RROsk osk;
    char text[6] = "";
    rr95_osk_reset(&osk);
    CHECK(rr95_osk_press(&osk, text, sizeof text) == RR95_OSK_CHAR && !strcmp(text, "q"));
    osk.row = RR95_OSK_ACTION_ROW; osk.col = 1;   /* Shift */
    CHECK(rr95_osk_press(&osk, text, sizeof text) == RR95_OSK_SHIFT && osk.caps && !strcmp(text, "q"));
    osk.row = 1; osk.col = 1;
    rr95_osk_press(&osk, text, sizeof text);
    CHECK(!strcmp(text, "qW"));
    osk.row = 0; osk.col = 0;   /* the number row with Shift: symbols */
    rr95_osk_press(&osk, text, sizeof text);
    CHECK(!strcmp(text, "qW!"));
    osk.row = RR95_OSK_ACTION_ROW; osk.col = 4;   /* Space */
    rr95_osk_press(&osk, text, sizeof text);
    CHECK(!strcmp(text, "qW! "));
    osk.row = 2; osk.col = 0;
    rr95_osk_press(&osk, text, sizeof text);
    rr95_osk_press(&osk, text, sizeof text);   /* (full: 5 characters and the NUL) */
    CHECK(!strcmp(text, "qW! A"));
    osk.row = RR95_OSK_ACTION_ROW; osk.col = 6;   /* Delete */
    CHECK(rr95_osk_press(&osk, text, sizeof text) == RR95_OSK_DELETE && !strcmp(text, "qW! "));
    osk.col = 9;   /* OK: the caller confirms, the text stays */
    CHECK(rr95_osk_press(&osk, text, sizeof text) == RR95_OSK_DONE && !strcmp(text, "qW! "));
    char empty[4] = "";
    rr95_osk_delete(empty);
    CHECK(!strcmp(empty, ""));
}

int main(void)
{
    test_moving();
    test_typing();
    if (failures) fprintf(stderr, "%d osk check(s) failed\n", failures);
    else printf("osk: all checks passed\n");
    return failures != 0;
}
