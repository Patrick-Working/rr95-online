#ifndef RR95_OKPLAY_H
#define RR95_OKPLAY_H

#include <stdbool.h>
#include <stdint.h>
#include "rr95/settings.h"
struct okplay_winsock_table;   /* okplay_game.h */

/* Enhanced netcode ([Multiplayer] enhanced_netcode): rr95 loads okplay.dll (Oldkid.net Online Play) beside rr95.exe.
 * okplay carries Mano-a-Mano over the internet (Oldkid.net Online) or the LAN (Oldkid.net LAN), as for the 1996 and
 * Steam/GOG releases with okplay's wsock32.dll; okplay decides everything network-side (room server, transport,
 * passwords) from its own okplay.ini. Off, or no okplay.dll: rr95 exactly as without this file. */

bool rr95_okplay_startup(RRSettings *settings);
bool rr95_okplay_enabled(void);            /* the switch */
bool rr95_okplay_select(bool value);       /* Options: saved; turning it on loads okplay now, off takes effect next start */
bool rr95_okplay_available(void);          /* okplay.dll is beside rr95.exe */
bool rr95_okplay_loaded(void);             /* okplay.dll is in and answered the game API */
bool rr95_okplay_routing(void);            /* Oldkid.net Online or LAN picked in the connection menu */
const struct okplay_winsock_table *rr95_okplay_winsock(void);   /* NULL = Windows' Winsock */
uint32_t rr95_okplay_my_address(void);     /* network order; 0 = not loaded */

/* the connection menu (Mano-a-Mano Host / Join): rows 1-3 are the game's Modem, TCP/IP, IPX; 4 and 5 are Oldkid.net
 * Online and LAN when okplay is loaded */
enum { RR95_OKPLAY_ROW_ONLINE = 4, RR95_OKPLAY_ROW_LAN = 5 };
enum { RR95_OKPLAY_LABEL_ONLINE = 0x6b000000, RR95_OKPLAY_LABEL_LAN };   /* rr95_display_menu_text ids */
int rr95_okplay_menu_rows(void);           /* 6 with okplay loaded, else 4 */
void *rr95_okplay_popup(void *base, int host);   /* the game's 4-row popup (MenuControl[4]) -> the rows to show */
int rr95_okplay_focus(int transport_row);  /* which row the popup opens on (the last pick) */
int rr95_okplay_pick(int row);             /* the row picked -> the game's transport row (Oldkid.net rows: TCP/IP) */
int rr95_okplay_pick_host(int row);        /* the same for Host: an Oldkid.net row asks the game's optional password */

/* okplay's questions in rr95's own panels (lan_lobby_screen.c) - the okplay_game.h kinds rr95 handles itself */
enum { RR95_OKPLAY_WRONG_PASSWORD = 3, RR95_OKPLAY_PASSWORD_NEEDED = 13 };
const char *rr95_okplay_text(int kind);    /* the words for an okplay notice */
int rr95_okplay_poll(char *text, int bytes, uint32_t *address);   /* the next notice for the player (0: none); the
                                                                  * two password kinds give the room's address */
bool rr95_okplay_locked(uint32_t address); /* a room okplay lists at that address has a password */
int rr95_okplay_join_status(uint32_t address);   /* after a join password: 0 waiting, 1 let in, -1 turned away */
void rr95_okplay_join_password(uint32_t address, const char *typed);   /* NULL = give up joining it */
bool rr95_okplay_notice(const char *text); /* the game's own error message, shown in rr95's panel in okplay modes */
const char *rr95_okplay_mode_name(void);   /* "Oldkid.net Online" / "Oldkid.net LAN" while one is on, else NULL */
bool rr95_okplay_online(void);             /* Oldkid.net Online is on (races come from the internet, not the network) */
static inline const char *rr95_okplay_menu_text(uint32_t id)   /* the two rows' labels (brand names), NULL for others */
{
    return id == RR95_OKPLAY_LABEL_ONLINE ? "Oldkid.net Online" : id == RR95_OKPLAY_LABEL_LAN ? "Oldkid.net LAN" : NULL;
}

#endif
