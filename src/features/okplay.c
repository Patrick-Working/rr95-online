#include "okplay_game.h"   /* (winsock2.h before windows.h) */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "okplay.h"
#include "net_fixes.h"
#include "../settings/feature_flags.h"
#include "../shim/shim.h"
#include "MENU.H"
#include "lan_lobby_screen.h"
#include "../app/display_strings.h"

void shim_log(const char *format, ...);

static RRSettings *store;
static bool enabled;
static HMODULE dll;
static okplay_winsock_table table;
static volatile LONG mode;          /* OKPLAY_MODE_* the menu picked last, 0 = none yet */

static void (*api_ingame)(int);
static void (*api_mode)(int);
static uint32_t (*api_address)(void);
static int (*api_host_pending)(void);
static void (*api_host_password)(const char *);
static int (*api_take)(char *, int, char *, int);
static void (*api_answer)(int, int);
static int (*api_room)(uint32_t, okplay_room *);
static void (*api_join_password)(uint32_t, const char *);
static int (*api_join_status)(uint32_t);
static int (*api_rr_fixes)(void);   /* (the netcode fixes: optional - an okplay.dll without them races as the original) */
static void (*api_rr_report)(int, int32_t, int32_t, int32_t, uint32_t);
static uint32_t (*api_rr_pre)(int, uint32_t);
static void (*api_rr_post)(int, int32_t *, uint32_t, int);
static char host_password[32];   /* typed when the player picked Oldkid.net to host; given when okplay asks */

#define GET(var, name) (*(FARPROC *)&(var) = GetProcAddress(dll, name))

/* okplay's side of hosting: the room is listed once it has the host's password (typed when Oldkid.net was
 * picked); okplay's two yes/no questions (send crash / connection reports) are answered no - rr95 asks nothing
 * of the kind. Everything else waits for rr95's panels (rr95_okplay_poll). */
static DWORD WINAPI okplay_watch(LPVOID arg)
{
    (void)arg;
    for (;;) {
        char a[64], b[64];
        if (api_host_pending()) {
            shim_log("okplay: hosting - %s", host_password[0] ? "a password game" : "an open game");
            api_host_password(host_password[0] ? host_password : NULL);
        }
        int kind = api_take(a, sizeof a, b, sizeof b);
        if (kind == OKPLAY_UI_CRASH_REPORT || kind == OKPLAY_UI_CONN_REPORTS) api_answer(kind, 0);
        Sleep(100);
    }
    return 0;
}

static bool load(void)
{
    char path[MAX_PATH];
    int (*version)(void) = NULL;
    int (*winsock)(okplay_winsock_table *) = NULL;
    DWORD length;
    if (dll) return true;
    length = GetModuleFileNameA(NULL, path, sizeof path);
    if (!length || length >= sizeof path) return false;
    char *slash = strrchr(path, '\\');
    if (!slash || (size_t)(slash - path) + sizeof "okplay.dll" >= sizeof path) return false;
    strcpy(slash + 1, "okplay.dll");
    dll = LoadLibraryExA(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);   /* (not LoadLibraryA: rr95's shim loads that as resources) */
    if (!dll) {
        shim_log("okplay: no okplay.dll beside rr95.exe - original netcode");
        return false;
    }
    GET(version, "okplay_api_version");
    GET(winsock, "okplay_winsock");
    GET(api_ingame, "okplay_set_ui_ingame");
    GET(api_mode, "okplay_set_mode");
    GET(api_address, "okplay_my_address");
    GET(api_host_pending, "okplay_host_password_pending");
    GET(api_host_password, "okplay_host_password");
    GET(api_take, "okplay_ui_take");
    GET(api_answer, "okplay_ui_answer");
    GET(api_room, "okplay_room_info");
    GET(api_join_password, "okplay_join_password");
    GET(api_join_status, "okplay_join_status");
    GET(api_rr_fixes, "okplay_rr_fixes");
    GET(api_rr_report, "okplay_rr_report");
    GET(api_rr_pre, "okplay_rr_pre");
    GET(api_rr_post, "okplay_rr_post");
    if (!api_rr_fixes || !api_rr_report || !api_rr_pre || !api_rr_post) api_rr_fixes = NULL;
    memset(&table, 0, sizeof table);
    table.size = sizeof table;
    if (!version || version() < 1 || !winsock || !winsock(&table) || !api_ingame || !api_mode || !api_address ||
        !api_host_pending || !api_host_password || !api_take || !api_answer || !api_room || !api_join_password) {
        shim_log("okplay: okplay.dll has no game API v1 - original netcode");
        FreeLibrary(dll);
        dll = NULL;
        return false;
    }
    api_ingame(1);   /* okplay opens no window: rr95 shows what it has to say */
    if (api_rr_fixes) shim_log("okplay: netcode fixes on (okplay.ini rr_* keys; rr95 applies %#x itself)", api_rr_fixes());
    else shim_log("okplay: this okplay.dll has no netcode fixes - the game's own prediction");
    CloseHandle(CreateThread(NULL, 0, okplay_watch, NULL, 0, NULL));
    shim_log("okplay: okplay.dll loaded (game API v%d) - Oldkid.net Online and LAN in the connection menu", version());
    return true;
}

bool rr95_okplay_startup(RRSettings *settings)
{
    store = settings;
    enabled = false;
    /* on by default: okplay.dll beside rr95.exe is all it takes (without it, the original netcode) */
    if (!rr_feature_flag_load_default(settings, "RR95EnhancedNetcode", true, &enabled)) return false;
    if (enabled) load();
    return true;
}

bool rr95_okplay_enabled(void) { return enabled && dll; }   /* (no usable okplay.dll: Options shows Original) */

bool rr95_okplay_select(bool value)
{
    if (value && !load()) return false;   /* (no okplay.dll beside rr95.exe: Enhanced can't be picked) */
    if (!rr_feature_flag_save(store, "RR95EnhancedNetcode", value)) return false;
    enabled = value;
    mode = OKPLAY_MODE_ORIGINAL;   /* (picked again in the connection menu) */
    shim_log("okplay: enhanced netcode %s", value ? "on" : "off");
    return true;
}

bool rr95_okplay_available(void)   /* okplay.dll is beside rr95.exe (Options greys Enhanced out without it) */
{
    char path[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, path, sizeof path);
    char *slash = length && length < sizeof path ? strrchr(path, '\\') : NULL;
    if (!slash || (size_t)(slash - path) + sizeof "okplay.dll" >= sizeof path) return false;
    strcpy(slash + 1, "okplay.dll");
    return dll || GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}

bool rr95_okplay_loaded(void) { return dll != NULL; }

static bool on(void) { return enabled && dll; }   /* (switched off in Options: the original game, okplay idle) */

bool rr95_okplay_routing(void) { return on() && (mode == OKPLAY_MODE_ONLINE || mode == OKPLAY_MODE_LAN); }

const okplay_winsock_table *rr95_okplay_winsock(void) { return on() ? &table : NULL; }

uint32_t rr95_okplay_my_address(void) { return on() ? api_address() : 0; }

/* With Enhanced on, the connection popup lists only "Oldkid.net Online" and "Oldkid.net LAN" (owner, 12-03): Modem,
 * TCP/IP and IP/X are the original game's, and Original in Options gives them back. The popup is the header and
 * the two rows; a picked row hands the game its nNextScreen, so the rows keep RR95_OKPLAY_ROW_ONLINE/LAN. */
int rr95_okplay_menu_rows(void) { return on() ? 3 : 4; }

static MenuControl host_rows[3], join_rows[3];

void *rr95_okplay_popup(void *base, int host)
{
    MenuControl *row = host ? host_rows : join_rows;
    if (!on()) return base;
    const MenuControl *game = base;   /* header, Modem, TCP/IP, IPX as the game (and rr95) set them up */
    row[0] = game[0];
    row[0].hWnd = 0;
    for (int i = 1; i <= 2; ++i) {
        row[i] = game[2];   /* (TCP/IP's look and callback) */
        row[i].hWnd = 0;
        row[i].nNextScreen = i == 1 ? RR95_OKPLAY_ROW_ONLINE : RR95_OKPLAY_ROW_LAN;
        row[i].dwCtrlId = i == 1 ? RR95_OKPLAY_LABEL_ONLINE : RR95_OKPLAY_LABEL_LAN;
        row[i].bEnabled = 1;
        row[i].nY = 126 + (i - 1) * 36;
        BYTE other = (BYTE)(i == 1 ? 2 : 1);   /* (up/down: the other row) */
        row[i].abNav[0] = row[i].abNav[1] = (BYTE)i;
        row[i].abNav[2] = row[i].abNav[3] = row[i].abNav[4] = row[i].abNav[5] = other;
    }
    return row;
}

int rr95_okplay_focus(int transport_row)   /* (a position in the popup: 1 = Online, 2 = LAN) */
{
    if (!on()) return transport_row;
    return mode == OKPLAY_MODE_LAN ? 2 : 1;
}

extern BYTE g_abLocalPlayer[32], g_bUnsavedChanges;
enum { NAME_BYTES = 20 };   /* (the game's Player Name: 19 characters) */

/* Oldkid.net Online without a Player Name: the game would show this computer's name to everyone, so ask for a name
 * first (empty or Cancel keeps the game's own fallback). Saved like Restroom > Player Name. */
static void ask_name(void)
{
    char *name = (char *)g_abLocalPlayer + PLAYER_NAME;
    if (name[0]) return;
    char typed[NAME_BYTES];
    if (!rr95_lan_name_box(rr_display_text(RR_TEXT_ONLINE_NAME), typed, sizeof typed) || !typed[0]) {
        shim_log("okplay: no player name - the game uses this computer's name");
        return;
    }
    snprintf(name, NAME_BYTES, "%s", typed);
    HKEY key;
    if (!RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Electronic Arts\\RoadRash 95", 0, KEY_ALL_ACCESS, &key)) {
        RegSetValueExA(key, "Name", 0, REG_SZ, (const BYTE *)name, (DWORD)strlen(name) + 1);
        RegCloseKey(key);
    }
    g_bUnsavedChanges = 1;
    shim_log("okplay: player name set for online races");
}

int rr95_okplay_pick(int row)
{
    if (!on()) return row;
    int picked = row == RR95_OKPLAY_ROW_ONLINE ? OKPLAY_MODE_ONLINE : row == RR95_OKPLAY_ROW_LAN ? OKPLAY_MODE_LAN
                                                                                               : OKPLAY_MODE_ORIGINAL;
    InterlockedExchange(&mode, picked);
    api_mode(picked);
    shim_log("okplay: connection menu - %s", picked == OKPLAY_MODE_ONLINE ? "Oldkid.net Online" :
             picked == OKPLAY_MODE_LAN ? "Oldkid.net LAN" : "the game's own");
    if (picked == OKPLAY_MODE_ONLINE) ask_name();
    return picked == OKPLAY_MODE_ORIGINAL ? row : 2;   /* the Oldkid.net rows run over the game's TCP/IP */
}

int rr95_okplay_pick_host(int row)
{
    int picked = rr95_okplay_pick(row);
    host_password[0] = 0;
    if (rr95_okplay_routing()) {
        char typed[sizeof host_password];
        /* (Cancel = an open game, as okplay's own box: hosting goes on) */
        if (rr95_lan_password_box(rr_display_text(RR_TEXT_HOST_PASSWORD), typed,
                                  sizeof typed))
            snprintf(host_password, sizeof host_password, "%s", typed);
        SecureZeroMemory(typed, sizeof typed);
        shim_log("okplay: hosting %s", host_password[0] ? "with a password" : "an open game");
    }
    return picked;
}

const char *rr95_okplay_text(int kind)
{
    switch (kind) {
    case OKPLAY_UI_WRONG_PASSWORD: return rr_display_text(RR_TEXT_WRONG_PASSWORD);
    case OKPLAY_UI_PASSWORD_NEEDED: return rr_display_text(RR_TEXT_PASSWORD_NEEDED);
    case OKPLAY_UI_UPDATE: return rr_display_text(RR_TEXT_OKPLAY_UPDATE);
    case OKPLAY_UI_SERVER_DOWN: return rr_display_text(RR_TEXT_OKPLAY_SERVER_DOWN);
    case OKPLAY_UI_NO_NETWORK: return rr_display_text(RR_TEXT_NO_NETWORK);
    case OKPLAY_UI_NO_ANSWER: return rr_display_text(RR_TEXT_HOST_SILENT);
    case OKPLAY_UI_GAME_FULL: return rr_display_text(RR_TEXT_GAME_FULL);
    default: return "";
    }
}

int rr95_okplay_poll(char *text, int bytes, uint32_t *address)
{
    char a[64], b[64];
    if (text && bytes) text[0] = 0;
    if (!on() || !rr95_okplay_routing()) return 0;
    int kind = api_take(a, sizeof a, b, sizeof b);
    if (!kind || kind == OKPLAY_UI_CRASH_REPORT || kind == OKPLAY_UI_CONN_REPORTS) return 0;   /* (okplay_watch's) */
    api_answer(kind, 0);
    if (address) *address = inet_addr(a);
    if (text && bytes) snprintf(text, bytes, "%s", rr95_okplay_text(kind));
    shim_log("okplay: notice %d shown in the game", kind);
    return kind;
}

bool rr95_okplay_locked(uint32_t address)
{
    okplay_room room;
    return on() && rr95_okplay_routing() && address && api_room(address, &room) && room.locked;
}

void rr95_okplay_join_password(uint32_t address, const char *typed)
{
    if (on() && address) api_join_password(address, typed);
}

int rr95_okplay_join_status(uint32_t address)
{
    /* (an okplay.dll without the call: the game's join finds out, as okplay's other games do) */
    return on() && api_join_status ? api_join_status(address) : 1;
}

bool rr95_okplay_notice(const char *text)
{
    return rr95_okplay_routing() && rr95_lan_notice(text);
}

const char *rr95_okplay_mode_name(void)
{
    if (!rr95_okplay_routing()) return NULL;
    return rr95_okplay_menu_text(mode == OKPLAY_MODE_ONLINE ? RR95_OKPLAY_LABEL_ONLINE : RR95_OKPLAY_LABEL_LAN);
}

bool rr95_okplay_online(void) { return rr95_okplay_routing() && mode == OKPLAY_MODE_ONLINE; }

/* the netcode fixes (net_fixes.c): okplay keeps the maths and the settings, rr95 calls them at the game's hook points */
int rr95_okplay_rr_fixes(void) { return on() && api_rr_fixes ? api_rr_fixes() : -1; }

void rr95_okplay_rr_report(int rider, int32_t step, int32_t across, int32_t height, uint32_t now)
{
    if (on() && api_rr_fixes) api_rr_report(rider, step, across, height, now);
}

uint32_t rr95_okplay_rr_pre(int rider, uint32_t now) { return on() && api_rr_fixes ? api_rr_pre(rider, now) : now; }

void rr95_okplay_rr_post(int rider, int32_t *pose, uint32_t now, int ai)
{
    if (on() && api_rr_fixes) api_rr_post(rider, pose, now, ai);
}
