# Online play (enhanced netcode)

rr95 can race Mano-à-Mano over the internet through **Oldkid.net Online Play** (okplay), with fixes that make the
other riders move smoothly at internet delays. It is optional: without `okplay.dll`, or with it switched off, rr95's network
play is the original game's.

## Turn it on

Put `okplay.dll` (okplay v0.8.9 / okplay.dll 0.3.17 or newer, with the game API) beside `rr95.exe`:
   `python scripts/build.py --config Release --with-okplay` does it when you build, or download
   [okplay.dll](https://github.com/Patrick-Working/okplay/releases/latest/download/okplay.dll) (also in the
   [oldkid.net](https://oldkid.net/aoe2net/) download's `rr95` folder), or build it from
   [okplay's source](https://github.com/Patrick-Working/okplay) - steps in the [README](../README.md#online-play-build-with-okplay).
   An `okplay.ini` beside it is optional.

That's all: **Restroom > Options > Online Play** is **Enhanced** by default. **Original** switches it off (and back
to the game's Modem, TCP/IP and IP/X) straight away; `enhanced_netcode` under `[Multiplayer]` in `rr95.ini` is the same
setting ([settings guide](SETTINGS.md)). Without `okplay.dll` the row shows Original and Enhanced is greyed out.

## Race

In **Mano-à-Mano**, Host or Join, the connection menu lists two rows instead of the game's Modem, TCP/IP and IP/X:

- **Oldkid.net Online** - races over the internet, listed on the Oldkid.net room server. No port forwarding.
- **Oldkid.net LAN** - races on your own network, no internet needed.

For the game's own connections, set Online Play back to **Original**.

Everything else is the game's own Mano-à-Mano: pick a level, cars and A.I. bikers, then everyone signs up for a race
on the Bulletin Board.

**Your name.** Other players see your **Restroom > Player Name**. If it is empty when you pick **Oldkid.net
Online**, rr95 asks for one first (keyboard or controller), so the public race list doesn't show your computer's
name. Leave it empty or cancel to keep the game's own behaviour (the computer's name). It is saved like Player Name
(`name` in `rr95.ini`).

**Passwords.** When you host on an Oldkid.net row, rr95 asks for an optional password (leave it empty for an open
game). Locked games are marked in the race list. Joining one asks for the password, and rr95 checks it with the host
before the game joins, so a wrong password just asks again. With a controller, an on-screen keyboard
appears under the field: A types the highlighted key, X deletes, Y switches to capitals and symbols, Start confirms
and B cancels.

**Messages** from okplay (room server unreachable, a newer okplay, no answer from the host) show in the game's own
panels. Nothing opens a Windows box.

## What the enhanced netcode changes

Road Rash was made for a LAN, a serial cable or a modem. Each PC runs its own bike and sends its position about 30
times a second. Every other rider is drawn by guessing forward from their last report. Over the internet the reports
arrive late and unevenly, so the guesses are wrong more often and the bikes jump.

The fixes are okplay's Road Rash netcode fixes (the same code okplay applies to the 1996 and Steam/GOG releases),
called from rr95's own prediction code (`src/features/net_fixes.c`):

| Fix | What it does |
|---|---|
| Matched race clocks | The two PCs' race clocks start a couple of steps apart. They measure how late each other's reports arrive and agree on the offset, so each guess is made for the right moment. |
| Glide | When a new report shows the guess was off, the bike glides to the right place over a few frames instead of jumping. |
| Gravity | The game's height guess is a straight line; bikes no longer keep rising past the top of a jump. |
| No flying bikes | The upward guess stops after a few steps (AI bikers) or about a third of a second (players). |
| Sideways limit | The sideways guess stops moving away from the last report after 16 steps. |
| Per-rider history | The game shared one report counter between all riders and mixed their reports up. Each rider now has its own. |
| AI echoes ignored | Reports of A.I. bikers this PC runs, sent back to it by the host, are ignored. |
| AI owner resend | The host's resend of who runs which A.I. biker never fired in the original. It now does, so both PCs agree. |

What it does **not** change: hits are still decided on the PC of the rider who gets hit, and nothing is rolled back.

Measured with two rr95 copies on one PC, 100 ms delay, 25 ms jitter and 2 % loss, autopilot on both:
about 75-80 % fewer sudden jumps of the other bike; along the road the other bike is drawn within a few milliseconds
of where it really is (about 33 ms off without the fixes); A.I. bikers drawn far less high.

## Settings (okplay.ini)

okplay keeps the fixes' settings in `okplay.ini` beside `okplay.dll`, `[okplay]` section. The defaults are the tested
ones; `0` turns a fix off.

| Key | Default | |
|---|---|---|
| `rr_clock` | `1` | matched race clocks |
| `rr_slide` | `8` | glide: the error shrinks by 1/K a step (2-32) |
| `rr_gravity` | `163` | gravity in the height guess, units per step² |
| `rr_air` / `rr_air_players` | `6` / `20` | upward guess limit in steps, A.I. bikers / players |
| `rr_lat` | `16` | sideways guess limit in steps |
| `rr_history` | `1` | per-rider report history |
| `rr_ai_echo` | `1` | ignore own A.I. bikers sent back |
| `rr_ai_owners` | `1` | host resends A.I. owners |

## Measuring (developers)

Two test aids, off unless their environment variable is set:

- `RR95_NET_METRIC=1` logs every 30 s of a network race, per remote rider: sudden jumps a minute, hitches, the highest
  drawn height and the A.I. owner table. `=2` also logs a few seconds of raw drawn positions.
- `RR95_NET_TRACE=1` writes `net_trace-<pid>.csv` in the data folder: this PC's own riders as sent and the others as
  drawn, with the PC's high-resolution clock. Run two copies on one PC, then
  `python tools/net_accuracy.py trace_a.csv trace_b.csv` shows how far each copy drew the other's bike from where it
  really was.

okplay's lab settings (`test_delay_ms`, `test_jitter_ms`, `test_loss_pct`, `test_blackout_ms`,
`test_blackout_every_ms` in `okplay.ini`) add delay, jitter and loss to Oldkid.net games. `--autopilot` drives both
bikes.
