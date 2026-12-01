/* Enhanced netcode: okplay's Road Rash netcode fixes (okplay's rr_fix.c - the same code its wsock32.dll applies to the
 * 1996 and Steam/GOG exes) at their hook points in the game's source (src/compat/overrides.json). okplay.dll keeps the
 * maths and the settings (okplay.ini rr_* keys); rr95 applies the two fixes that live inside the game's own code.
 * Without okplay.dll (the toggle off) every call below is the original game's.
 *
 *   the guess for a remote rider: the step it is made for (the two PCs' race clocks, matched) and the drawn pose
 *     (glide to corrections instead of snapping, gravity in the height guess, no AI biker or player rising forever)
 *   a filed report: okplay measures how late reports arrive (the clock); each rider keeps its own count in the
 *     game's three-report history (the game shares one count between all riders and mixes their reports up)
 *   the host's resend of who runs which AI biker: on the steps its resend actually runs on (the game's never runs) */
#include <stdint.h>
#include "net_fixes.h"

#define RIDERS 16

static unsigned long stage[RIDERS], stage_left = ~0ul;

static int fixes(void) { return rr95_okplay_rr_fixes(); }

int rr95_net_step(int rider, unsigned long frame)
{
    return (int)rr95_okplay_rr_pre(rider, (uint32_t)frame);
}

void rr95_net_pose(int rider, int *pose, unsigned long frame, int ai)
{
    if (pose) rr95_okplay_rr_post(rider, (int32_t *)pose, (uint32_t)frame, ai);
}

void rr95_net_stage_in(int rider, unsigned long *shared)
{
    if (!shared || rider < 0 || rider >= RIDERS) return;
    int f = fixes();
    if (f < 0 || !(f & RR95_NET_HISTORY)) return;
    if (*shared != stage_left)   /* the game set it (zero at a race start): every rider starts from there */
        for (int i = 0; i < RIDERS; ++i) stage[i] = *shared;
    *shared = stage[rider];
}

void rr95_net_stage_out(int rider, unsigned long *shared, int step, int height, unsigned long frame)
{
    if (!shared || rider < 0 || rider >= RIDERS) return;
    int f = fixes();
    if (f < 0) return;
    if (f & RR95_NET_HISTORY) {
        stage[rider] = *shared;
        stage_left = *shared;
    }
    rr95_okplay_rr_report(rider, step, height, (uint32_t)frame);
}

unsigned long rr95_net_owner_step(void)
{
    int f = fixes();
    return f >= 0 && (f & RR95_NET_OWNERS) ? 0 : 1;   /* (the publisher runs on even steps: (step & 3) == 1 never comes) */
}
