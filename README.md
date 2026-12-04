<h3 align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/rr95-dark.webp">
    <img src="assets/rr95-light.webp" alt="RR95" width="240">
  </picture>
  <br>
  rr95 is an enhanced source port of <em>Road Rash for Windows 95</em>.
</h3>

<p align="center">
  <a href="https://github.com/xzyxzy/rr95/releases/latest"><img alt="Platform: Windows (x86)" src="https://img.shields.io/badge/platform-Windows%20(x86)-0078D4?style=flat-square&labelColor=30363d"></a>
  <a href="LICENSE"><img alt="License: AGPLv3" src="https://img.shields.io/badge/license-AGPLv3-8957e5?style=flat-square&labelColor=30363d"></a>
  <a href="https://github.com/xzyxzy/rr95/releases/latest"><img alt="Downloads" src="https://img.shields.io/github/downloads/xzyxzy/rr95/total?style=flat-square&label=downloads&color=2ea043&labelColor=30363d"></a>
  <a href="https://discord.gg/XzjT5M6E8y"><img alt="Discord" src="https://img.shields.io/discord/881470103357653042?style=flat-square&logo=discord&logoColor=white&label=discord&color=5865F2&labelColor=30363d"></a>
</p>

<p align="center">
  <a href="#features"><b>Features</b></a> ·
  <a href="#play"><b>Play</b></a> ·
  <a href="#online-play-build-with-okplay"><b>Online play</b></a> ·
  <a href="#roadmap"><b>Roadmap</b></a> ·
  <a href="#credits"><b>Credits</b></a>
</p>

## About

rr95 is a source port of the 1996 PC game that runs on modern Windows using the files from your own copy.
It fixes long-standing bugs and adds widescreen racing at up to 120 FPS, modern controller support,
and more ways to customize your rider and your races.

**This fork, rr95-online**, is rr95 plus internet and LAN races through
[Oldkid.net Online Play](https://github.com/Patrick-Working/okplay) (okplay): see
[Online play: build with okplay](#online-play-build-with-okplay).

## Features

<p align="center">
  <img src="docs/images/features.png" alt="Feature screenshots coming soon" width="100%">
</p>

#### Look and sound

- **Display:** widescreen up to 32:9, any window size, borderless fullscreen on any monitor, upscaled menu art, sharp text, moving clouds like the 3DO, the Saturn sky and up to 120 FPS. Distant riders and traffic stay smooth and detailed. You can see up to twice as far down the road.
- **Sound:** choose PC MIDI, 3DO, PS1 or band songs for races, with optional HQ music and effects. Sound Mix has separate volume sliders for menu music and pedestrian voices.
- **Video:** add restored bike showroom footage and play hi-res cutscenes from your copy of the 30th Anniversary Edition. No extra codecs needed.

#### Playing

- **Controls:** Xbox and PlayStation controllers work out of the box with the Anniversary layout, vibration and matching on-screen button prompts. Use the taunt button to rile up a nearby rival.
- **Saves:** preview each Big Game career's rider, bike, level and cash when you save or load.
- **Online play:** race Mano-à-Mano over the internet or your LAN through [Oldkid.net Online Play](docs/ONLINE_PLAY.md), with smoother riders at internet delays. Optional.
- **Gameplay:** choose colors for your biker and bike, then ride solo without a cop in sight or start behind 250 rivals itching for a fight. Beat them all to earn the *Crowd Control* achievement.

#### Fixes and setup

- **Fixes:** corrects original PC bugs in steering, leaning, Klub grudges and cop placement. It also restores the missing pedestrian sprites on The City's right fork.
- **Setup:** no disc needed, settings in a plain `rr95.ini`, and a menu to switch between the game's five languages.

## Play

rr95 does not include the game files. To play, use your own copy of either supported PC release:

- **Road Rash for Windows 95** (original 1996 CD-ROM)
- **Road Rash 30th Anniversary Edition** for Windows (GOG or Steam)

1. Unzip the rr95 [release ZIP](https://github.com/xzyxzy/rr95/releases/latest) into its own folder, or [build rr95 from source](docs/BUILDING.md).
2. Run `rr95.exe`. It looks for your game files and asks you to choose their folder if it cannot find them.

See the [settings guide](docs/SETTINGS.md) for options and their defaults.

## Online play: build with okplay

rr95-online races Mano-à-Mano over the internet ("Oldkid.net Online") or your LAN ("Oldkid.net LAN") through
okplay. rr95 doesn't contain okplay: it loads `okplay.dll` from its own folder when you turn online play on, so a
newer `okplay.dll` (server changes, netcode fixes) needs no new rr95 build. Without `okplay.dll`, rr95 plays the
original game's network modes.

**1. Build rr95-online with okplay.** Follow [Build rr95 on Windows](docs/BUILDING.md), but take the source from
this fork ([download it](https://github.com/Patrick-Working/rr95-online/archive/refs/heads/main.zip), or
`git clone https://github.com/Patrick-Working/rr95-online.git`) and add `--with-okplay` to the build:

```powershell
python scripts/setup_tools.py
python scripts/build.py --config Release --with-okplay
```

That also downloads the pinned `okplay.dll` from [okplay's GitHub release](https://github.com/Patrick-Working/okplay/releases),
checks its SHA-256 and puts it beside `build\release\bin\rr95.exe` (`python scripts/get_okplay.py` does just
that step). You're ready for step 4.

**2. Or get `okplay.dll` yourself.** Any okplay with the game API works (okplay v0.8.9 / okplay.dll 0.3.17 or newer):

- the newest on its own: [okplay.dll](https://github.com/Patrick-Working/okplay/releases/latest/download/okplay.dll),
- in the [oldkid.net](https://oldkid.net/aoe2net/) download's `rr95` folder, or
- build it: install [MSYS2](https://www.msys2.org/), then in an **MSYS2 MINGW32** shell:

  ```sh
  pacman -S --needed git mingw-w64-i686-gcc mingw-w64-i686-binutils
  git clone https://github.com/Patrick-Working/okplay.git
  cd okplay
  bash env.sh                              # shows what it found
  bash okplay/wsock/build_okplay_dll.sh    # makes okplay/wsock/bin/okplay/okplay.dll
  ```

**3. Put it beside rr95.** Copy `okplay.dll` into the folder with `rr95.exe`. An `okplay.ini` beside it is
optional (every setting has a default); okplay's settings are listed in [docs/ONLINE_PLAY.md](docs/ONLINE_PLAY.md).

**4. Turn it on.** In the game: **Restroom > Options > Online Play > Enhanced** (greyed out while `okplay.dll` is
missing). Then **Mano-à-Mano > Host** or **Join** shows **Oldkid.net Online** and **Oldkid.net LAN**. Hosts can set
a password; everything is typed in the game, with keyboard or controller. More in
[docs/ONLINE_PLAY.md](docs/ONLINE_PLAY.md).

rr95-online races players of the Steam/GOG edition and the 1996 CD release who use okplay's `wsock32.dll`.

## Roadmap

The current Windows build is 32-bit. Builds for Windows x64, Linux and other platforms, including
PS Vita, are planned.

Follow what we're working on next on the **[RR95 roadmap board](https://github.com/users/xzyxzy/projects/2)**.

## Credits

### Contributors

- **xzy** ([@xzyxzy](https://github.com/xzyxzy))
- **peemosa** ([@peemosa](https://github.com/peemosa))

### Thanks

- **Maarten**, for convincing us to decompile instead of port, consulting and providing reviews

### Built on

- The game source comes from the [rr95decomp](https://github.com/xzyxzy/rr95decomp/tree/main/src) decompilation,
  verified against the retail executable with [reccmp](https://github.com/isledecomp/reccmp).

## License

rr95 is licensed under the [GNU Affero General Public License v3.0](LICENSE) (AGPLv3).
The bundled JPEG code retains the [Independent JPEG Group's license and notices](src/game/jpeg/README), and the bundled [dr_mp3](third_party/dr_mp3/LICENSE.txt) code retains its own notice.

<sub>Road Rash is a trademark of Electronic Arts. rr95 is not affiliated with or endorsed by Electronic Arts.</sub>
