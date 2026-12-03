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
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "net_fixes.h"

void shim_log(const char *format, ...);
extern signed char g_abNetworkRacerOwner[];   /* (the game's: which PC's player runs each AI biker, -1 = none) */

#define RIDERS 16

static unsigned long stage[RIDERS], stage_left = ~0ul;

static int fixes(void) { return rr95_okplay_rr_fixes(); }

int rr95_net_step(int rider, unsigned long frame)
{
    return (int)rr95_okplay_rr_pre(rider, (uint32_t)frame);
}

/* RR95_NET_METRIC=1 (a test aid): how often each remote rider's drawn position jumps, counted as okplay's replay
 * simulator counts it - the move per step (across + along + height, in the game's own units) changing by more than
 * 200 units from one drawn step to the next - logged every 30 s of a race, so original and enhanced netcode can be
 * compared under the same lag (okplay.ini test_delay_ms / test_jitter_ms / test_loss_pct, rr_* = 0 for the original).
 * RR95_NET_METRIC=2 also logs a few seconds of raw drawn positions. */
enum { UNITS_PER_M = 200, SECTION = 1 << 20 };
typedef struct {
    int have, have_v;
    unsigned long frame;
    int pose[3];
    long long v[3];      /* units per step x16 */
    unsigned long steps, jumps, hitches;   /* hitches: the game drew nothing for 4+ steps (66 ms) and caught up */
    int top;             /* the highest drawn height */
} NetMetric;
static NetMetric metric[RIDERS];
static int metric_on = -1;
static unsigned long metric_logged, metric_start;

static long long absll(long long v) { return v < 0 ? -v : v; }

/* RR95_NET_TRACE=1 (a test aid): net_trace-<pid>.csv in the working folder - this PC's own riders as it sends them
 * (T) and the other riders as it draws them (D), each with the PC's high-resolution clock in microseconds. Two copies
 * on one PC share that clock, so tools/net_accuracy.py can line them up: where a bike was drawn against where it was */
static FILE *trace;
static int trace_on = -1;
static unsigned long trace_flushed;

static void trace_line(char kind, int rider, unsigned long frame, int across, int height, int along)
{
    if (trace_on < 0) {
        const char *e = getenv("RR95_NET_TRACE");
        trace_on = e && *e && *e != '0';
        if (trace_on) {
            char name[64];
            snprintf(name, sizeof name, "net_trace-%lu.csv", (unsigned long)GetCurrentProcessId());
            trace = fopen(name, "w");
            if (trace) fprintf(trace, "kind,rider,frame,us,across,height,along\n");
            else trace_on = 0;
        }
    }
    if (!trace_on || !trace) return;
    static LARGE_INTEGER freq;
    LARGE_INTEGER now;
    if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    long long us = (long long)(now.QuadPart / freq.QuadPart) * 1000000 + (now.QuadPart % freq.QuadPart) * 1000000 / freq.QuadPart;
    fprintf(trace, "%c,%d,%lu,%lld,%d,%d,%d\n", kind, rider, frame, us, across, height, along);
    if (frame - trace_flushed > 120 || frame < trace_flushed) {
        trace_flushed = frame;
        fflush(trace);
    }
}

void rr95_net_truth(int rider, unsigned long frame, int across, int height, int along)
{
    trace_line('T', rider, frame, across, height, along);
}

static void measure(int rider, const int *pose, unsigned long frame)
{
    if (metric_on < 0) {
        const char *e = getenv("RR95_NET_METRIC");
        metric_on = e && *e && *e != '0' ? (*e == '2' ? 2 : 1) : 0;
    }
    if (!metric_on || rider < 0 || rider >= RIDERS) return;
    NetMetric *m = &metric[rider];
    if (m->have && frame == m->frame) return;   /* (the bike and its rider: one drawn position a step) */
    if (metric_on == 2 && frame - metric_start > 1800 && frame - metric_start < 1920)   /* (RR95_NET_METRIC=2: a few seconds raw) */
        shim_log("net pose: rider %d step %lu: %d %d %d", rider, frame, pose[0], pose[1], pose[2]);
    if (frame < metric_start || frame - metric_start > 600000) {   /* a new race */
        for (int i = 0; i < RIDERS; ++i) metric[i] = (NetMetric){0};
        metric_start = metric_logged = frame;
    }
    long n = m->have ? (long)(frame - m->frame) : 0;
    if (n >= 4 && n <= 30) ++m->hitches;
    if (n <= 0 || n > 30) m->have_v = 0;
    else {
        long long v[3];
        int wrap = 0;
        for (int i = 0; i < 3; ++i) {
            v[i] = ((long long)pose[i] - m->pose[i]) * 16 / n;
            if (absll(v[i]) > (long long)SECTION * 16) wrap = 1;
        }
        if (wrap) m->have_v = 0;
        else {
            if (m->have_v) {
                long long jerk = 0;
                for (int i = 0; i < 3; ++i) jerk += absll(v[i] - m->v[i]);
                if (jerk > UNITS_PER_M * 16) ++m->jumps;
            }
            m->steps += (unsigned long)n;
            for (int i = 0; i < 3; ++i) m->v[i] = v[i];
            m->have_v = 1;
        }
    }
    m->have = 1;
    m->frame = frame;
    for (int i = 0; i < 3; ++i) m->pose[i] = pose[i];
    if (pose[1] > m->top) m->top = pose[1];
    if (frame - metric_logged >= 1800) {   /* every 30 s of race (60 steps a second) */
        metric_logged = frame;
        for (int i = 0; i < RIDERS; ++i)
            if (metric[i].steps)
                shim_log("net metric: rider %d - %lu s drawn, %lu jumps (%.1f a minute), %lu hitches, highest %d (height "
                         "units)", i, metric[i].steps / 60, metric[i].jumps, metric[i].jumps * 3600.0 / metric[i].steps,
                         metric[i].hitches, metric[i].top);
        char owners[RIDERS * 6 + 1], *at = owners;   /* (both PCs should log the same table) */
        for (int i = 0; i < RIDERS; ++i)
            if (g_abNetworkRacerOwner[i] != -1) at += sprintf(at, " %d:%d", i, g_abNetworkRacerOwner[i]);
        *at = 0;
        shim_log("net metric: AI owners (rider:owner)%s", owners[0] ? owners : " none");
    }
}

void rr95_net_pose(int rider, int *pose, unsigned long frame, int ai)
{
    if (!pose) return;
    rr95_okplay_rr_post(rider, (int32_t *)pose, (uint32_t)frame, ai);
    measure(rider, pose, frame);
    trace_line('D', rider, frame, pose[0], pose[1], pose[2]);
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

void rr95_net_stage_out(int rider, unsigned long *shared, int step, int across, int height, unsigned long frame)
{
    if (!shared || rider < 0 || rider >= RIDERS) return;
    int f = fixes();
    if (f < 0) return;
    if (f & RR95_NET_HISTORY) {
        stage[rider] = *shared;
        stage_left = *shared;
    }
    rr95_okplay_rr_report(rider, step, across, height, (uint32_t)frame);
}

unsigned long rr95_net_owner_step(void)
{
    int f = fixes();
    return f >= 0 && (f & RR95_NET_OWNERS) ? 0 : 1;   /* (the publisher runs on even steps: (step & 3) == 1 never comes) */
}
