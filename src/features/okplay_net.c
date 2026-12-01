/* Enhanced netcode: the game's Winsock calls (NETSOCK.C, lan_adapter.c) land here through import slots, as rr95's
 * other Windows calls land in the shim. With okplay.dll loaded they go to okplay's Winsock - the same functions its
 * wsock32.dll drop-in gives the 1996 and Steam/GOG releases, so rr95 races them; otherwise to Windows' own. */
#include <winsock2.h>
#include <windows.h>
#include "okplay_game.h"
#include "okplay.h"
#include "../shim/shim.h"

static FARPROC real(const char *name)
{
    static HMODULE ws2;
    if (!ws2) ws2 = GetModuleHandleA("ws2_32.dll");
    if (!ws2) ws2 = LoadLibraryA("ws2_32.dll");
    return ws2 ? GetProcAddress(ws2, name) : NULL;
}

#define PASS(ret, name, bytes, params, args)                                \
    static ret WINAPI shim_##name params                                    \
    {                                                                       \
        typedef ret(WINAPI * fn_t) params;                                  \
        static fn_t windows;                                                \
        const okplay_winsock_table *ok = rr95_okplay_winsock();             \
        if (ok) return ok->name args;                                       \
        if (!windows) {                                                     \
            DWORD error = GetLastError();   /* (the lookup must not touch it) */ \
            windows = (fn_t)(void *)real(#name);                            \
            SetLastError(error);                                            \
        }                                                                   \
        return windows args;                                                \
    }                                                                       \
    SHIM_IMPORT(name, bytes)

PASS(SOCKET, socket, 12, (int af, int type, int protocol), (af, type, protocol));
PASS(int, bind, 12, (SOCKET s, const struct sockaddr *a, int n), (s, a, n));
PASS(int, connect, 12, (SOCKET s, const struct sockaddr *a, int n), (s, a, n));
PASS(int, sendto, 24, (SOCKET s, const char *b, int n, int f, const struct sockaddr *a, int an), (s, b, n, f, a, an));
PASS(int, send, 16, (SOCKET s, const char *b, int n, int f), (s, b, n, f));
PASS(int, recvfrom, 24, (SOCKET s, char *b, int n, int f, struct sockaddr *a, int *an), (s, b, n, f, a, an));
PASS(int, recv, 16, (SOCKET s, char *b, int n, int f), (s, b, n, f));
PASS(int, ioctlsocket, 12, (SOCKET s, long c, u_long *v), (s, c, v));
PASS(int, setsockopt, 20, (SOCKET s, int l, int o, const char *v, int n), (s, l, o, v, n));
PASS(int, getsockname, 12, (SOCKET s, struct sockaddr *a, int *n), (s, a, n));
PASS(int, closesocket, 4, (SOCKET s), (s));
PASS(int, gethostname, 8, (char *name, int n), (name, n));
PASS(struct hostent *, gethostbyname, 4, (const char *name), (name));
PASS(int, WSAStartup, 8, (WORD version, LPWSADATA data), (version, data));
PASS(int, WSACleanup, 0, (void), ());
PASS(int, WSAGetLastError, 0, (void), ());
