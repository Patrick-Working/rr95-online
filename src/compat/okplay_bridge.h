#ifndef RR95_OKPLAY_BRIDGE_H
#define RR95_OKPLAY_BRIDGE_H

/* Enhanced netcode (src/features/okplay.c): the connection menu gets Oldkid.net Online and LAN when okplay.dll is in */
void *rr95_okplay_popup(void *base, int host);
int rr95_okplay_menu_rows(void);
int rr95_okplay_focus(int transport_row);
int rr95_okplay_pick(int row);
int rr95_okplay_pick_host(int row);
#include <stdbool.h>
bool rr95_okplay_notice(const char *text);

#endif
