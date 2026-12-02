#ifndef RR95_NET_FIXES_H
#define RR95_NET_FIXES_H

/* Enhanced netcode: okplay's Road Rash netcode fixes at the game's hook points (net_fixes.c) */
enum { RR95_NET_HISTORY = 1, RR95_NET_OWNERS = 2 };   /* okplay_game.h OKPLAY_RR_HISTORY / OKPLAY_RR_OWNERS */
int rr95_net_step(int rider, unsigned long frame);                  /* the step to guess a remote rider for */
void rr95_net_pose(int rider, int *pose, unsigned long frame, int ai);   /* the guess, before it is drawn */
void rr95_net_stage_in(int rider, unsigned long *shared);           /* around the filing of a rider's report */
void rr95_net_stage_out(int rider, unsigned long *shared, int step, int across, int height, unsigned long frame);
unsigned long rr95_net_owner_step(void);                            /* the host's AI-owner resend: (step & 3) == this */
void rr95_net_truth(int rider, unsigned long frame, int across, int height, int along);   /* (test trace) a rider this
                                                                                           * PC sends, as sent */

/* okplay.dll's side (okplay.c; okplay_game.h okplay_rr_*) */
#include <stdint.h>
int rr95_okplay_rr_fixes(void);            /* the netcode fixes are on: the RR95_NET_* bits rr95 applies; -1 = off */
void rr95_okplay_rr_report(int rider, int32_t step, int32_t across, int32_t height, uint32_t now);   /* a rider's report, just filed */
uint32_t rr95_okplay_rr_pre(int rider, uint32_t now);
void rr95_okplay_rr_post(int rider, int32_t *pose, uint32_t now, int ai);

#endif
