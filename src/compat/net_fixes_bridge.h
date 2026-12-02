#ifndef RR95_NET_FIXES_BRIDGE_H
#define RR95_NET_FIXES_BRIDGE_H

/* Enhanced netcode: okplay's Road Rash netcode fixes (src/features/net_fixes.c, net_fixes.h) */
int rr95_net_step(int rider, unsigned long frame);
void rr95_net_pose(int rider, int *pose, unsigned long frame, int ai);
void rr95_net_stage_in(int rider, unsigned long *shared);
void rr95_net_stage_out(int rider, unsigned long *shared, int step, int across, int height, unsigned long frame);
unsigned long rr95_net_owner_step(void);
void rr95_net_truth(int rider, unsigned long frame, int across, int height, int along);

#endif
