/* Enhanced netcode: the hook points of okplay's Road Rash netcode fixes (src/features/net_fixes.c), with okplay.dll
 * stood in for: off (no okplay.dll, the original game), and on with each of the two fixes rr95 applies itself. */
#include "../src/features/net_fixes.h"
#include "../src/compat/net_fixes_bridge.h"

#include <stdint.h>
#include <stdio.h>

void shim_log(const char *format, ...) { (void)format; }

signed char g_abNetworkRacerOwner[16];   /* (the game's table) */

static int failures;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

/* okplay.dll's side (src/features/okplay.c) */
static int ok_fixes = -1, reports, report_rider, report_step, report_across, report_height, posts, post_ai;
static uint32_t report_now;
int rr95_okplay_rr_fixes(void) { return ok_fixes; }
void rr95_okplay_rr_report(int rider, int32_t step, int32_t across, int32_t height, uint32_t now)
{
    if (ok_fixes < 0) return;
    ++reports; report_rider = rider; report_step = step; report_across = across; report_height = height; report_now = now;
}
uint32_t rr95_okplay_rr_pre(int rider, uint32_t now) { (void)rider; return ok_fixes < 0 ? now : now - 2; }   /* (a 2-step offset) */
void rr95_okplay_rr_post(int rider, int32_t *pose, uint32_t now, int ai)
{
    (void)rider; (void)now;
    if (ok_fixes < 0) return;
    ++posts; post_ai = ai; pose[1] = 7;
}

static void test_off(void)
{
    unsigned long shared = 5;
    int pose[6] = {0};
    ok_fixes = -1;
    CHECK(rr95_net_step(1, 1000) == 1000);
    rr95_net_pose(1, pose, 1000, 0);
    CHECK(pose[1] == 0);
    rr95_net_stage_in(1, &shared);
    CHECK(shared == 5);
    shared = 6;
    rr95_net_stage_out(1, &shared, 990, 5, 40, 1000);
    CHECK(shared == 6 && reports == 0);
    CHECK(rr95_net_owner_step() == 1);   /* the game's own test */
}

static void test_on(void)
{
    int pose[6] = {0};
    ok_fixes = 0;   /* on, neither of rr95's own two */
    CHECK(rr95_net_step(1, 1000) == 998);
    rr95_net_pose(1, pose, 1000, 1);
    CHECK(pose[1] == 7 && posts == 1 && post_ai == 1);
    rr95_net_pose(1, NULL, 1000, 1);   /* (no guess: nothing to draw) */
    CHECK(posts == 1);
    unsigned long shared = 2;
    rr95_net_stage_in(3, &shared);
    CHECK(shared == 2);   /* the game's shared count, untouched */
    rr95_net_stage_out(3, &shared, 990, 5, 40, 1000);
    CHECK(reports == 1 && report_rider == 3 && report_step == 990 && report_across == 5 && report_height == 40 &&
          report_now == 1000);
    CHECK(rr95_net_owner_step() == 1);
    ok_fixes = RR95_NET_OWNERS;
    CHECK(rr95_net_owner_step() == 0);   /* the resend on the steps the publisher runs on */
}

static void test_history(void)
{
    ok_fixes = RR95_NET_HISTORY;
    unsigned long shared = 0;          /* a race start */
    rr95_net_stage_in(0, &shared);     /* rider 0's first report */
    CHECK(shared == 0);
    shared = 1;                        /* (the game files it) */
    rr95_net_stage_out(0, &shared, 10, 0, 0, 12);
    rr95_net_stage_in(3, &shared);     /* rider 3 starts from its own count, not rider 0's */
    CHECK(shared == 0);
    shared = 1;
    rr95_net_stage_out(3, &shared, 10, 0, 0, 12);
    rr95_net_stage_in(0, &shared);
    CHECK(shared == 1);
    shared = 2;
    rr95_net_stage_out(0, &shared, 11, 0, 0, 13);
    rr95_net_stage_in(3, &shared);
    CHECK(shared == 1);
    shared = 2;
    rr95_net_stage_out(3, &shared, 11, 0, 0, 13);
    shared = 0;                        /* the game resets it: the next race */
    rr95_net_stage_in(3, &shared);
    CHECK(shared == 0);
    shared = 1;
    rr95_net_stage_out(3, &shared, 5, 0, 0, 6);
    rr95_net_stage_in(0, &shared);     /* every rider started again from the reset */
    CHECK(shared == 0);
    rr95_net_stage_in(99, &shared);    /* (not a rider slot: left alone) */
    CHECK(shared == 0);
}

int main(void)
{
    test_off();
    test_on();
    test_history();
    if (failures) fprintf(stderr, "%d net_fixes check(s) failed\n", failures);
    else printf("net_fixes: all checks passed\n");
    return failures != 0;
}
