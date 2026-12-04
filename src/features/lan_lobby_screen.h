#ifndef RR95_LAN_LOBBY_SCREEN_H
#define RR95_LAN_LOBBY_SCREEN_H
#include <stdbool.h>
#include <stddef.h>

void rr95_lan_lobby_startup(void);

/* enhanced netcode (okplay.c): a password typed in the game's own panel (true = OK; out "" = none), and a
 * notice with an OK button - neither opens a window */
bool rr95_lan_password_box(const char *prompt, char *out, size_t bytes);
/* the same panel asking for a player name (OK or Cancel: false when nothing was typed or it was cancelled) */
bool rr95_lan_name_box(const char *prompt, char *out, size_t bytes);
bool rr95_lan_notice(const char *text);

#endif
