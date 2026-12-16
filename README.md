# pi-VAntAGE 0.4.1: VAntAGE for Raspberry Pi

**0.4.1 installation:** this package builds the emulator and menu from source on the Pi. Allow approximately 15–20 minutes on a Pi Zero.

**New in 0.4.1:** a gamepad now works for leaving a game or reaching the System menu straight after a fresh install, with no setup. Hold **SELECT + START** together (found by name, so it works on any pad SDL knows), or hold **B1 + Down for 3 seconds** from any input: a USB pad or stick, a keyboard, or a keyboard encoder such as a PiTrackCoder Pico with a CX-40, even with only one button. The first time the menu starts with a pad connected it says what the defaults are and offers the button setup. *System > Reset joystick settings* now gives a completely clean start for trying another pad. See *Default buttons*, below.


- **pi-VAntAGE:** a Raspberry Pi port of VAntAGE (the Vertical ANTiquated Arcade Game Emulator), the DOS emulator Brian Lewis created in 2001. It's built from VAntAGE 1.13p1, a later update by a contributor, moved from DOS to Linux and SDL2.
- **Raspberry Pi Zero / Zero W:** the target (ARM1176, ARMv6); it also runs on any other Pi or Linux PC.
- **92 supported games** with a joystick-driven game menu, including two original games written for this port: **Exile** and **TKO Tommy**.
- **ROMs are not included**, except those of the two original games (`data/roms/exile.zip` and `data/roms/tkotommy.zip`, source in `source/exile/` and `source/tkotommy/`). VAntAGE's licence (VANTAGE.DOC) allows non-commercial distribution with source and without ROMs or other copyrighted material.
- **Release name:** 0.4.1, a small update to 0.4. The only official public releases before it are 0.1, 0.2 and 0.4. Version 0.3 was for internal use only and was never publicly released. 0.1 was the first release as a project of its own, after 62 test builds (r1 to r62, listed in `RELEASE-HISTORY.md`). Set in `source/src/version.h` and shown at the top right of the menu and by `vantage -listgames`.

## Contents

| Path | What it is |
|---|---|
| `install.sh` | Installer: puts everything in `/opt/vantage` and can start the menu on boot. |
| `bin/vantage`, `bin/vantage-menu` | Prebuilt emulator and menu for 32-bit Raspberry Pi OS (armhf, ARMv6 hard-float). |
| `data/` | Folder layout, font, default `vantage.cfg`, game catalogue, and the ROM sets of Exile and TKO Tommy. |
| `source/` | Source of the emulator (`src/`), the menu (`frontend/`), Exile (`exile/`) and TKO Tommy (`tkotommy/`). |
| `announcement/` | Announcement PDF file for the 0.4 pi-VAntAGE release and the two new games created for pi-VAntAGE - Exile and TKO Tommy. |
| `VANTAGE.DOC` | The original VAntAGE documentation and licence. It must stay with the program. |
| `source/exile/COPYING`, `source/tkotommy/COPYING` | The GNU GPL, version 3, which Exile and TKO Tommy are released under. |
| `web/exile.html` | Exile in a web browser: one self-contained page to download and open, online or off. See `web/README.md`. |
| `RELEASE-HISTORY.md` | What each release of the port changed. |

## Installing

1. Use Raspberry Pi OS Lite or Desktop (Buster, Bullseye or Bookworm). Bookworm already has the KMS driver on; on older images add `dtoverlay=vc4-kms-v3d` to `config.txt`.
2. Copy this folder to the Pi and run `./install.sh`, or `./install.sh --autostart` to start the game menu on boot (console, no desktop). On 64-bit Raspberry Pi OS it builds from source automatically; `--build` forces that anywhere (15–20 minutes on a Pi Zero).
3. Copy your ROM zips into `/opt/vantage/roms`, named as in the **ROM set** column below. Sample sets go in `/opt/vantage/sounds`.
4. Log out and back in (for the new `video`/`input`/`audio` groups), then run `vantage-menu`, or reboot if you chose `--autostart`.

- **Upgrading:** run the new `./install.sh` over the old install. ROMs, samples, settings, joystick setup, high scores and screenshots are kept; the ROM sets and menu screenshots of Exile and TKO Tommy are refreshed.
- **Packages:** the installer installs only what's missing, remembers which packages it added itself, and finishes with `apt-get autoremove`, so packages that are no longer needed are removed. When you switch from `--build` back to the prebuilt binaries, the compiler and SDL headers it added are removed too, unless something else on the system still uses them. `--remove-build-tools` also covers build tools from installs before 0.2, and `--no-autoremove` skips the clean-up. Packages you installed yourself are never removed.
- **One game without the menu:** `vantage galaga`, optionally followed by options such as `-scanlines`. `vantage -help` lists them all.

## Starting the game menu

- **Terminal or SSH:** `vantage-menu` (full screen on the console or desktop).
- **Desktop:** *Menu > Games > VAntAGE Arcade*, or the desktop icon.
- **On boot:** `./install.sh --autostart` starts it on the console (tty1), the fastest way on a Pi Zero. `./install.sh --uninstall-autostart` undoes it.

Without the installer: `/opt/vantage/vantage-menu /opt/vantage`.

## The game menu

The menu is a full-screen, joystick-driven list of games that scrolls smoothly over a darkened screenshot of the selected game, with a "pi-VAntAGE" logo on a badge that cycles through your screenshots.

For the selected game it shows:
- **High score** above the screenshot, with the initials in games that keep them, e.g. "HIGH SCORE  50,100   TOM".
- **Trivia:** the year and maker, or for well-known games a production figure or a fact. Production figures appear only where a published one exists; `frontend/gen_trivia.py` lists the sources.
- **ROM set**, clone parent and number of Z80 CPUs.
- **Players, joystick and buttons**, e.g. "1-2 players, alternating - 4-way joystick · Button 1: Laser · Button 2: Bombs". Names come from controls.dat; for 22 games it lacks, the menu shows only what VAntAGE's input tables give (no button names).
- **Status:** VERIFIED, ORIGINAL (Exile, TKO Tommy), UNTESTED, ROMS MISSING or ROADMAP, and any options you've set.

- **Tabs:**
  - *Ready to play*: ROMs present and verified, plus Exile and TKO Tommy.
  - *All supported*: all 92.
  - *Roadmap*: games not emulated yet.
- **Portrait layout:** set *Monitor rotation* to 90 or 270.

### Controls in the menu

| Action | Keyboard | Joystick function | Pad button before configuring |
|---|---|---|---|
| Move / page | Up, Down / Left, Right | stick or hat | stick or hat |
| Play | Left Ctrl or Enter | BUTTON 1 | 0 |
| Game options | Left Alt or Space | BUTTON 2 | 1 |
| Next tab / back | 1 or Tab / 5 or Backspace | START / COIN | START / SELECT (see below) |
| System menu | Esc | EXIT, or START + COIN | GUIDE (home) if the pad has one, or SELECT + START together |

Pad buttons are numbered from 0, as the pad reports them. BUTTON 1, BUTTON 2 and so on are game functions you can put on any button. Before you configure anything, every other button does nothing in the menu (in 0.4 they all selected).

### Default buttons (before any setup)

With no `joystick.cfg`, a pad works like this on a fresh install:

- **Button 0 = B1** (play, fire) and **button 1 = B2** (game options, jump), as the pad reports them.
- **SELECT, START and GUIDE** are found by name in SDL's game controller database, which knows most USB pads (Xbox, PlayStation and many more), so the combination works whatever the pad's button numbers. You can add pads to `/opt/vantage/gamecontrollerdb.txt`. A pad SDL doesn't know uses its last two buttons: 8 and 9 on a pad with ten or more buttons (button 10, if there is one, acts as GUIDE), otherwise the last two.
- **SELECT + START together** open the System menu in the menu and leave a game. A **GUIDE / home** button on its own does the same in a game.
- **B1 + Down held for 3 seconds** leaves a game with no SELECT, START or Esc needed: the way out for a Sega 3-button pad or a one-button Atari CX-40. It is the same on every input, because it reads the keys the emulator ends up with: Left Ctrl + Down arrow (player 2: A + F) on a keyboard or an encoder such as a PiTrackCoder Pico, or the pad's BUTTON 1 + Down wired straight to the Pi. A CX-40 on a Pico and on a USB adapter therefore behave the same. It is always on, and letting go cancels it. In the menu, B1 plays the selected game, so the gesture is for games only.
- **New pads:** each pad is recognised by its GUID (listed in `vantage-menu.log`). The first time the menu sees a pad it hasn't met before, at start-up or when you plug it in, it shows *Gamepad found* with *Use the default buttons* or *Set up the buttons now*. A pad with too few buttons for SELECT + START is offered the setup first. Every pad's choice and button setup is kept in `joypads/`, so a pad you've used before gets its own settings back whenever it is connected, and a different pad doesn't change them.
- **Trying another pad:** *System > Reset joystick settings* clears `joystick.cfg`, every pad's saved setup in `joypads/`, any per-game or default pad setups made in VAntAGE's Tab menu (`keys/*.joy`) and the memory of which pads were offered the choice, keeping the old files with a `.old` ending. The connected pad is offered the choice again straight away.

Some USB adapters number the buttons differently from the pad they are built for; *System > Configure joystick* is the answer if the defaults land on the wrong buttons. `vantage-menu.log` lists each pad's name, button count, default SELECT, START and GUIDE, and its GUID.

### Game options

Saved per game in `/opt/vantage/fe.cfg`:
- **Picture:** *Auto* (upright on a TV), *Original rotation* (for a monitor on its side), or *Rotate left/right*.
- **Scanlines:** *default*, *off*, or 25–100% strength. *default* follows *System > Scanlines, all games*, which follows `scanlines=` in `vantage.cfg` (off as shipped). *off* stays off whatever the all-games setting is.
- **Frame skip.**
- **Smoothing.**
- **Speed:** 100% = arcade speed.
- **Joystick:** *default* (8-way, unless `fourway=yes` makes the 38 maze games 4-way), *4-way* or *8-way*.
- **Turn assist:** *default* (`turnassist`, 20), *off*, or 10–50. Only acts in 4-way.
- **Attract sound:** *default*, *off* or *on*. Off keeps the game silent until COIN or START, and silent again after 60 seconds without input. *default* follows *System > Attract sound, all games*, which follows `attractsound=` (on as shipped).
- **Start this game at boot:** `VANTAGE_NOAUTO=1` skips it once.
- **Reset high scores.**
- **Download screenshot.**
- **Make a new screenshot from the game.**
- **Rename:** changes the name shown in the menu, with an on-screen keyboard for the pad (or type on a keyboard). Up to 48 characters; an empty name, or *Original*, goes back to the catalogue's name. Kept in `fe.cfg` as `title <rom set> <name>`.

### Screenshots

None are shipped. The menu downloads them (with `curl`) from [libretro-thumbnails](https://github.com/libretro-thumbnails/MAME), then the [Arcade Database](https://adb.arcadeitalia.net), one at a time, saving `snaps/<game>.png` and logging to `snaps/download.log`. Or it makes them from your ROMs offline: the emulator plays the game invisibly for about 20 seconds and keeps the most colourful frame as `snaps/<game>.ppm` (up to three at once on multi-core Pis; `VANTAGE_FE_JOBS=1` stops that).

*System > Auto screenshots* chooses: *download, else make* (default), *download*, *make from the game* or *off*. *Download / Make screenshots for all games* do the whole list on request. A downloaded picture replaces a made one.

The picture shown is, best first:
1. Your own F12 screenshot (`snapshot/<game>.pcx`, set by `snap=`).
2. A `.png`/`.jpg` in `snaps/` (JPEG needs `libsdl2-image-2.0-0`).
3. A made `.ppm`.

Clones use their parent's picture until they have one. If the menu can't save screenshots, run `sudo chown -R $USER: /opt/vantage` or `./install.sh` again.

Text uses DejaVu Sans through SDL2_ttf (the installer adds both); without them the menu uses VAntAGE's 8x8 font. `font=` and `fontregular=` in `fe.cfg` choose others.

### Configuring the joystick

*System > Configure joystick* asks for each function in turn: BUTTON 1–3, START, COIN, EXIT / MENU, PAUSE, VANTAGE MENU, then SHIFT and the shifted functions. Press the button you want.
- **Skip a function:** hold any button for 2 seconds (at BUTTON 1 that assigns the held button; SHIFT then takes START, and SHIFT + exit takes COIN).
- **Go back:** press two buttons together.
- **Leave unchanged:** hold two buttons for 2 seconds.
- **On a keyboard:** Backspace and Esc do the same.
- **One function per button:** a button can't serve two ordinary functions. The stick or d-pad always gives the directions.

The setup is saved in `/opt/vantage/joystick.cfg` and used in the menu and every game: fire buttons, coin, start, EXIT (back to the menu), PAUSE and VAntAGE's Tab menu. A second stick plays as player 2. A game given its own setup in VAntAGE's Tab menu (`keys/<game>.joy`, up to 10 buttons) keeps it. Keyboard encoders such as the I-PAC use the keyboard keys.

- **SHIFT (hotkey):** one button, START by default, gives other buttons a second function while held, like the hotkey in RetroArch. The default is START + COIN = exit the game (the System menu, in the menu). Shifted functions: exit game, pause, VAntAGE menu, insert coin, reset game and screenshot. SHIFT's own function happens on release if no combo was used. *System > SHIFT functions* locks combos you don't want, e.g. reset on a public cabinet; exit can't be locked while it's the only way out of a game.
- **Resetting:** *System > Reset joystick settings* goes back to the defaults (0 selects, 1 is options, SELECT and START found as above, SELECT + START or GUIDE for the System menu), keeps the old file as `joystick.cfg.old` and also clears the per-game pad setups (see *Default buttons*). If a setup leaves a menu function without a button, its default button still works, so you can't be locked out.
- **No keyboard needed:** START + COIN (SELECT + START before any setup) leaves a game and opens the System menu, which has *Configure joystick*, *Exit to Linux*, *Reboot* and *Shut down*. A keyboard is only needed if the pad has no COIN, no EXIT and no exit combo; *Configure joystick* warns when it saves such a setup.

### System menu

- *Configure joystick*, *Reset joystick settings*, *SHIFT functions* (above).
- *Monitor rotation* (0/90/180/270) for cabinets with a rotated screen.
- *Emulator settings (vantage.cfg)* (below).
- *Pixel-perfect scaling* (below).
- *Scanlines, all games* and *Attract sound, all games* (a game's own option overrides them).
- *Screensaver*: off, or after 1–60 idle minutes (10 by default), as a slideshow, a dimmed menu or a blank screen.
- *Hide launch screen* (on by default): keeps the screen black while a game starts and ends instead of showing the console. The emulator's messages then go to `vantage-last.log` (or the journal with autostart). Add `quiet` to `cmdline.txt` to hide kernel messages too.
- *Auto screenshots*, *Download / Make screenshots for all games*.
- *Kiosk mode* (below).
- *Exit to Linux*, *Reboot*, *Shut down*.

### Emulator settings (vantage.cfg)

Every option in `vantage.cfg` can be changed from the System menu with the joystick, grouped as *Picture*, *Sound*, *Speed and timing*, *Controls and high scores*, *Folders* and *Other settings*.
- **Changing a value:** Left / Right step through the values; B1 steps on and goes round, so B1 alone reaches every value. The line under the list explains the option and gives its default.
- **Saved at once:** each change rewrites only that line of `vantage.cfg` (comments and other lines are kept) and is used from the next game.
- **Folders:** *ROM sets*, *Samples* and *F12 screenshots* open the on-screen keyboard. The menu also looks for ROMs in the *ROM sets* folder.
- **What wins:** a game's own options, and *Scanlines, all games* / *Attract sound, all games* in the System menu, override these; the list marks an option that's overridden. *Monitor rotation* and *Pixel-perfect scaling* are the same settings as in the System menu.
- **Reset all to defaults:** keeps *Monitor rotation* and saves the old file as `vantage.cfg.old`.
- *Other settings* includes the original DOS options (VESA modes, vertical scanlines, arcade monitor mode, screen centring, joystick type); they're kept in the file but have no effect on the Pi.

### Screen captures

Hold **Up** on the joystick and press **Coin**, or hold **Coin** and press **Up**, to save the screen as a PNG in `/opt/vantage/capture/`, in the game menu or in a game. Coin on its own waits 0.6 s for Up before it does its usual job (back in the menu, a coin in a game), so it still works as normal. In TKO Tommy, where Coin is the super punch's SELECT button, only Up first, then Coin captures.
- **In the menu:** the menu exactly as shown, screenshots of the games included. The selection that Up moved goes back first, so the capture shows the screen as it was. Upright even on a rotated monitor.
- **In a game:** the whole screen as shown, scaled and with scanlines. That press of Coin doesn't reach the game, so it doesn't add a credit.
- **File names:** `menu-YYYYMMDD-HHMMSS.png` or the game's ROM set name, e.g. `pacman-20261212-143153.png`. The menu's log notes each one.
- F12 (or its SHIFT combo) still saves the game's own picture, unscaled, in `snapshot/`.

### Kiosk mode

For a cabinet that others play: settings are locked so nothing can be changed by accident.
- **Turning it on:** *System > Kiosk mode*, then confirm.
- **While it's on:** the System menu shows only *Return to games* and *Kiosk mode: on*; B2 (game options) does nothing in the game list; and VAntAGE's in-game Tab menu (DIP switches, remapping) doesn't open. Games, high scores and the exit button work as usual.
- **Turning it off:** *System > Kiosk mode: on*, then enter the unlock code on the joystick: **Up, Up, Down, Down, then B1**. The code isn't shown on screen. Without a joystick, set `kiosk=0` in `/opt/vantage/fe.cfg`.

### Pixel-perfect scaling

- **Off** (default, recommended): fills the screen's height at the arcade monitor's shape; some game lines get one more screen line than others, which is hard to see at TV sizes.
- **On:** enlarges the height only by whole numbers, for perfectly even lines, but the picture can be much smaller:

| Screen height | 256-line games (most vertical) | 224-line games (most horizontal) |
|---|---|---|
| 480 | 1× = 53% | 2× = 93% |
| 576 | 2× = 89% | 2× = 78% |
| 720 | 2× = 71% | 3× = 93% |
| 768 | 3× = 100% | 3× = 88% |
| 1080 | 4× = 95% | 4× = 83% |
| 2160 (4K) | 8× = 95% | 9× = 93% |

## Logs and troubleshooting

All in `/opt/vantage`:
- `vantage-menu.log`: each menu start, the pads found with their default SELECT / START / GUIDE and GUID, every game launched and how it ended, the screen being taken back after each game, and why the menu stopped, with a backtrace if it crashed. Rotated to `.old` past 1 MB.
- `vantage-last.log`: what the emulator printed during the last game (written when the menu was started from a shell with *Hide launch screen* on).

If the menu drops back to the command line it says why on the terminal. To report a problem, copy both logs before playing again: `cp /opt/vantage/vantage-*.log ~/`. With autostart, see also `journalctl -u vantage-menu -b`.

## In-game controls

VAntAGE's defaults match MAME and most arcade encoders such as the PiCoder:

| | Player 1 | Player 2 |
|---|---|---|
| Move | Arrow keys | R F D G |
| Buttons 1/2/3 | Left Ctrl / Left Alt / Space | A / S / Q |
| Start | 1 | 2 |
| Coin | 5 (also 6, 7) | |

Other keys:
- **Esc:** back to the menu.
- **Tab:** VAntAGE's own menu (DIP switches, remapping, volume).
- **P:** pause.
- **F3:** reset.
- **F9:** frame skip.
- **F10:** throttle on/off.
- **F11:** show FPS.
- **F12:** screenshot.

Gamepads are detected automatically and use the menu's joystick setup, or the default buttons if there is none (see *Default buttons*). **B1 + Down held for 3 seconds** leaves a game from any input (keyboard, encoder or pad). On a pad with no joystick setup, **SELECT + START** does too.

- **Trackball:** a USB trackball (or any mouse) works with no setup, for a Centipede-style cabinet with a ball and one button. In the menu, roll up and down to browse and across to turn the page; the left button plays the game, the right button opens its options. In every game it moves player 1: rolling the ball presses the joystick that way (a flick moves a step, a steady roll keeps going, rolling two ways at once gives a diagonal), and left mouse button is action 1; right mouse button is action 2. A joystick, d-pad or key direction always takes priority: while one is held, the ball is ignored. 4-way games still get one direction at a time. TKO Tommy reads the ball directly (see below). `trackball=no` turns it off, `tballspeed` sets how far a roll goes.
- **D-pads in maze games:** Pac-Man, Donkey Kong, Mr. Do! and the other 36 maze games were built for a 4-way stick. With a d-pad or 8-way stick, a change of direction passes through a diagonal. Everything is set up for an 8-way stick by default. For a d-pad, turn on `fourway=yes` (*System > Emulator settings > Controls and high scores*, or per game with *Joystick: 4-way*), which makes only the newest direction count, and turn assist (`turnassist`, 0–50, default 20) remembers a quick turn tap so it still turns at the next junction (0 = off, as the arcade; each 10 adds 6 frames, so 20 is about 0.2 s and 50 half a second). Built for d-pads such as the Gravis GamePad Pro: a thumb landing on the diagonal counts as a turn, and rolling back onto the way you were going doesn't cancel a turn you've just made. Both settings can be set per game in its options.

## Settings (`/opt/vantage/vantage.cfg`)

All original VAntAGE options remain (`scanlines`, `throttle`, `frameskip`, `vol`, `ror`/`rol`/`origrotate`, `samplerate`...). The port adds:

| Key | Default | Meaning |
|---|---|---|
| `fullscreen` | yes | Fullscreen; `-window` for a window on a desktop. |
| `pixelperfect` | no | Whole-number scaling of the height (see above). |
| `smooth` | no | Bilinear filtering when scaling. |
| `aspect` | yes | 4:3 arcade monitor shape (`no` = square pixels). |
| `rotdisplay` | 0 | Rotate the whole picture 0/90/180/270. |
| `autoskip` | yes | Skip drawing a late frame (up to 3 in a row) to keep arcade speed. |
| `pacing` | 0 | 0 = auto (the screen paces the game when both run at 60 frames/s, otherwise a timer), 1 = timer, 2 = screen. |
| `soundpace` | yes | Let the sound hold the game back slightly, as DOS VAntAGE did (about 58.8 frames/s). `no` = exactly 60. |
| `speed` | 100 | Game speed in percent, for every game. |
| `vsync` | yes | Tear-free picture; turns itself off on screens that aren't 60 Hz. |
| `hiscore` | yes | Keep high scores between sessions in `hi/<game>.hi`. |
| `attractsound` | yes | `no`: silent until COIN or START, and again after 60 s without input. |
| `fourway` | no | 4-way stick in the maze games (off: 8-way, the default). |
| `fourwayall` | no | 4-way in every game. |
| `turnassist` | 20 | Turn assist in 4-way games, 0–50. |
| `trackball` | yes | Use a USB trackball (or mouse): it browses the menu and moves player 1 in every game (the joystick takes priority); left mouse button is action 1; right mouse button is action 2. |
| `tballspeed` | 100 | Trackball speed in percent, 25–400. |
| `scanlevel` | 25 | Scanline strength when scanlines are on without a strength (25 light ... 100 black gaps). |
| `soundcard` | 1 | 0 = silent, 1 = SDL audio. |
| `soundfilter` | 1 | Gentle 7.5 kHz low-pass, like a cabinet's speaker. 0 = off. |
| `audiorate` | 48000 | Rate the sound device is opened at; the game's sound is converted to it with a high-quality filter. |

Options given on the command line or by the menu apply to that run only.

## High scores

High score tables are kept between sessions, through reboots and power cuts. They work in 77 tested games (plus Exile and TKO Tommy); seven more have an entry but couldn't be tested, and The Glob, Jump Shot, Catacomb, Lucky Today and Triple Draw Poker aren't covered.
- `hiscore.dat` (from MAME) says where each game keeps its table. Your saved table is loaded once the game has set up its own, and saved to `hi/<game>.hi` when it changes (checked every two seconds, at most every 15 seconds, and when the game ends).
- Games that rewrite their table (1943 restarts in attract mode) get yours put straight back; their built-in table is never saved over yours.
- Files are written in full and flushed before replacing the old one, so a power cut can't corrupt them. The format is MAME's, so `.hi` files can be swapped with MAME.
- The menu shows the top score for 75 games, and the initials for the 31 that keep them.
- *Reset high scores* in a game's options goes back to the game's own table; `hiscore=no` turns the feature off.

## Sound

- 16-bit output from every sound chip (SN76496, AY-3-8910, YM2203, the Galaxian tone generator), where the original cut them to 7 or 8 bits.
- Smooth rate conversion for samples, wavetables and streams, and a proper filter to the device's 48 kHz.
- Steady pitch, DC blocking, an optional cabinet low-pass (`soundfilter`) and soft limiting.
- Original-hardware fixes: Konami's RC filters (Frogger, Scramble, Super Cobra, Amidar), the AY's real volume curve, the Galaxian/Moon Cresta waveform, and the 1943/Gunsmoke FM channels.

The mixer uses about 1–2% of a Pi Zero's CPU.

## Samples

Some games play recorded effects for sounds their boards made with analogue circuits. None are included (they're copyrighted). Put MAME-style sample sets (8- or 16-bit mono WAV, zipped or in a folder) in `/opt/vantage/sounds`; a game without its set just plays without those sounds.

| Sample set | Used by |
|---|---|
| `invaders.zip` | Space Invaders and its relatives, Lunar Rescue, Balloon Bomber, Galaxy Wars, Space Phantom |
| `galaxian.zip` | Galaxian and its clones, Pisces, Orbitron, War of the Bugs, Moon Cresta |
| `dkong.zip`, `dkongjr.zip` | Donkey Kong, Donkey Kong Jr. (both sets each) |
| `phoenix.zip`, `zaxxon.zip` | Phoenix, Zaxxon |
| `galaga.zip` | Galaga and its hacks (the explosion, `bang.wav`) |

## Performance and speed

- **Pacing:** by default the sound paces the game at about 58.8 frames/s, as DOS VAntAGE did; `soundpace=no` gives exactly 60, locked to the screen.
- **F11:** shows the speed in a game; quitting from a terminal prints a summary.
- **Speed:** *Speed* in a game's options, or `speed=`, adjusts it.

On a Pi Zero:
1. **Run from the console**, not the desktop (`./install.sh --autostart`, or boot to console in `raspi-config`).
2. **Use the GPU:** the `Video:` line should say `renderer opengles2 (GPU)`; if not, add `dtoverlay=vc4-kms-v3d` to `config.txt`.
3. **Use 720p at 60 Hz:** add `video=HDMI-A-1:1280x720@60` to `cmdline.txt`.
4. **Lighter sound** for 1943: `samplerate=11025`.
5. **Frame skip** 1 or 2 if a game still can't keep up.

Measured on a Pi Zero, Galaga runs at 58.70 frames/s against its 58.80 target.

## How the port was done, and checked

- **CPU core:** VAntAGE's x86-assembly MZ80 core was replaced with a C Z80 core (`src/cz80.c`) that reproduces MZ80 exactly, quirks included, checked against the original on 61,080 randomised instruction cases. `-DCZ80_REAL_FLAGS` gives real-Z80 flags (passes ZEXDOC/ZEXALL).
- **Graphics and platform:** the x86 blitters and inline assembly were rewritten in C and checked byte for byte; the DOS video, input and sound code was replaced with SDL2 (KMS/DRM, ALSA, evdev).
- **Whole-game check:** every game with an available ROM set (79) was run for 2,400 frames of scripted play and is **pixel-identical** to a build using the original MZ80 core, on x86 and on ARMv6. AddressSanitizer runs found and fixed five latent driver bugs without changing the picture.
- **Prebuilt binaries:** cross-compiled with zig for the ARM1176 (VFPv2) against Raspberry Pi OS Buster's libraries (glibc 2.28, SDL 2.0.9), so they also run on Bullseye and Bookworm. If they don't run on your system, use `./install.sh --build`.

## Supported games (92)

"Verified" means pixel-identical to DOS VAntAGE 1.13p1 over the scripted test. The 11 "not yet tested" sets couldn't be checked for lack of a ROM set; they run the same driver code as under DOS.

| ROM set | Game | Clone of | Status on the Pi port |
|---|---|---|---|
| `1942` | 1942 |  | Verified |
| `1943` | 1943 |  | Verified |
| `1943kai` | 1943 Kai |  | Verified |
| `600` | 600 | turtles | Verified |
| `amidar` | Amidar |  | Verified |
| `amidaru` | Amidar US | amidar | Verified |
| `anteater` | Anteater |  | Verified |
| `armorcar` | Armored Car (set 1) |  | Verified |
| `ballbomb` | Balloon Bomber |  | Verified |
| `atlantis` | Battle of Atlantis (set 1) |  | Verified |
| `blkhole` | Black Hole | galaxian | Not yet tested |
| `bombjack` | Bomb Jack |  | Verified |
| `calipso` | Calipso |  | Verified |
| `catacomb` | Catacomb |  | Not yet tested |
| `checkman` | Checkman |  | Verified |
| `cosmo` | Cosmo | invaders | Not yet tested |
| `crush2` | Crush Roller (Kural Esco - bootleg?) | crush | Verified |
| `devilfsh` | Devil Fish |  | Verified |
| `dkong` | Donkey Kong (America) |  | Verified |
| `dkongjp` | Donkey Kong (Japan) | dkong | Verified |
| `dkongjr` | Donkey Kong Jnr |  | Verified |
| `dkjrjp` | Donkey Kong Jnr (Japan) | dkongjr | Verified |
| `earthinv` | Earth Invaders |  | Verified |
| `eggor` | Eggor |  | Not yet tested |
| `exile` | Exile (original game for this port, 2026) |  | Included, tested |
| `eyes` | Eyes |  | Verified |
| `frogger` | Frogger |  | Verified |
| `galaga` | Galaga |  | Verified |
| `galaga84` | Galaga 84 | galaga | Verified |
| `galagads` | Galaga Fast Shot Hack | galaga | Verified |
| `galaxian` | Galaxian |  | Verified |
| `galapx` | Galaxian Part X | galaxian | Verified |
| `galturbo` | Galaxian Turbo | galaxian | Verified |
| `galxwars` | Galaxy Wars |  | Verified |
| `gunsmoke` | GunSmoke |  | Verified |
| `hangly` | Hangly Man | pacman | Verified |
| `hotshock` | HotShocker |  | Verified |
| `invrvnge` | Invaders Revenge |  | Not yet tested |
| `jrpacman` | Jr Pac-Man |  | Verified |
| `jumpshot` | Jump shot |  | Not yet tested |
| `jumpbug` | JumpBug |  | Verified |
| `jjack` | Jumping Jack |  | Verified |
| `ladybug` | LadyBug |  | Verified |
| `levers` | Levers |  | Verified |
| `lizwiz` | Lizard Wizard |  | Verified |
| `losttomb` | Lost Tomb (easy) |  | Verified |
| `luctoday` | Lucky Today |  | Not yet tested |
| `lrescue` | Lunar Rescue |  | Verified |
| `mooncrst` | Moon Cresta |  | Verified |
| `mrdo` | Mr Do |  | Verified |
| `docastle` | Mr Do's Castle |  | Verified |
| `mrtnt` | Mr TNT |  | Verified |
| `mspacman` | Ms Pac-Man |  | Verified |
| `mspacatk` | Ms Pac-Man Plus | mspacman | Verified |
| `nmouse` | Naughty Mouse |  | Not yet tested |
| `orbitron` | Orbitron |  | Verified |
| `pacman` | Pac-Man |  | Verified |
| `pacheart` | Pac-Man (Hearts) | pacman | Verified |
| `pacmanbl` | Pac-Man Bootleg | pacman | Verified |
| `pacplus` | Pac-Man Plus |  | Verified |
| `pengo2u` | Pengo Set 2 Unencrypted | pengo | Verified |
| `phoenix` | Phoenix |  | Verified |
| `piranha` | Piranha | pacman | Verified |
| `pisces` | Pisces |  | Verified |
| `pooyan` | Pooyan |  | Verified |
| `puckman` | PuckMan | pacman | Verified |
| `redufo` | Red UFO | galaxian | Verified |
| `rescue` | Rescue |  | Not yet tested |
| `scramble` | Scramble |  | Verified |
| `schasrcv` | Space Chaser (CV version) | invaders | Not yet tested |
| `invaders` | Space Invaders |  | Verified |
| `invadpt2` | Space Invaders Part II |  | Verified |
| `spaceph` | Space Phantom |  | Verified |
| `spdcoin` | Speed Coin (prototype) |  | Verified |
| `superbon` | Super Bond |  | Verified |
| `scobra` | Super Cobra |  | Verified |
| `superg` | Super Galaxians | galaxian | Verified |
| `swarm` | Swarm | galaxian | Verified |
| `tazmania` | Tazz-Mania (Scramble hardware) |  | Verified |
| `theend` | The End |  | Verified |
| `theglob` | The Glob |  | Verified |
| `tdpgal` | Triple Draw Poker |  | Not yet tested |
| `tkotommy` | TKO Tommy (original game for this port, 2026) |  | Included, tested |
| `triplep` | Triple Punch |  | Verified |
| `turtles` | Turtles |  | Verified |
| `uniwars` | UniWar S | galaxian | Verified |
| `vanvan` | Van Van Car |  | Verified |
| `hustler` | Video Hustler |  | Verified |
| `warofbug` | War of the Bugs |  | Verified |
| `yankeedo` | Yankee Do | mrdo | Verified |
| `zaxxon` | Zaxxon |  | Verified |
| `zigzag` | ZigZag (Galaxian Hardware) |  | Verified |

## Exile


- **Original game:** written for this port in Z80 assembly.
- **Scramble hardware:** runs on the emulated Konami 1981 board (two Z80s, two AY-3-8910 sound chips, tiles, 8 sprites and hardware shells).
- **To play:** pick it in the menu, or run `vantage exile`. It's always free play.

Keith and Mick, two fighters pointing down the screen, fly at the top. Keith's is a twin-cannon interceptor, Mick's a smaller arrowhead. An alien formation rises from below, creeps up toward them and sends fighters diving upward to hunt them.

| Control | What it does |
|---|---|
| Joystick | Fly anywhere in the upper part of the screen; your room shrinks as the formation creeps up. |
| Button 1 | Keith's grenade: fast and quick to reload (up to 4 a second). Flies down until it meets a fighter, at any depth in the formation, and destroys that one. |
| Button 2 | Mick's grenade: half as fast and half as often (up to 2 a second), but its blast takes out up to 3 fighters in a row. |
| Buttons 1 + 2 | Keith's guitar pick (4 per wave, one at a time, 4 seconds each). Works even while grenades are flying; press both within about a tenth of a second to throw the pick without a grenade. Fighters break formation to swarm it, and the Crossfire Hurricane circles it instead of chasing you. **After 4 seconds it goes off**, destroying every fighter swarming it and the formation fighters beside it (full diving points); the Hurricane is unharmed. |
| START or COIN | Start a game. |

- **Keith and Mick are hit separately.** If one is shot, the other carries on to the end of the wave, and both are back for the next. You lose a ship only when both go down in the same wave. Extra ship at 20,000 points, then every 30,000.
- **The Crossfire Hurricane**, a spinning hurricane seen from above with a glowing red eye, comes out when a wave takes too long (after 20 seconds on wave 1, half a second less each wave, never under 15) or when Keith and Mick loiter: 6 seconds without destroying a fighter brings it out at once. After a lost ship it returns 8 seconds before its deadline. It can't be destroyed; grenades bounce off it.
- **Escape tunnel:** when the Crossfire Hurricane comes out, flashing arrows open an exit at the top of the screen. Fly into it to escape to the next wave, as in Berzerk, but without the wave bonus.
- **Difficulty:** rises gradually, wave by wave. Wave 1 sends one diver at a time, waves 2–5 two, waves 6–9 three and later waves four. Divers aim near you rather than at you; in waves 1 and 2 each diver fires at most two slow shots, later three, and shots get a little faster and more frequent from wave to wave. From wave 5 wardens fire three-way spreads. A heartbeat speeds up as the formation thins and closes in.
- **Intermissions:** after waves 2, 4, 6 and so on, a short cut scene plays. The acts are numbered on (Act 1, 2, 3, 4 ...) while three scenes take turns:
  - **On the Run** (Acts 1, 4, 7 ...): a fighter chases Keith & Mick, then the tables turn.
  - **The Pick** (Acts 2, 5, 8 ...): three fighters forget the chase to swarm a dropped pick.
  - **Crossfire Hurricane** (Acts 3, 6, 9 ...): it hunts them across the screen.
  - **Skipping:** any button skips an act after its first second.
- **Attract mode:** the title page, the top-10 table and one of the intermissions take turns. Every 7th time through, starting with the first, the attract mode plays its sounds: a volley of "pewwww" shots (tones sliding smoothly down, like Space Invaders) on the title page, another on the table, and the intermission's effects. *Attract sound* in the game menu turns them off altogether. In play, throws use the same kind of pew: a light, high one for Keith and a heavier, lower one for Mick. `source/exile/pew_preview.py` renders them all to a WAV.
- **Jingles:** short power-chord stabs at the start and end of a wave and for an extra ship, on the second sound chip so they never cut off the effects. `source/exile/render_preview.py` renders them to a WAV.

**Scoring**

| Fighter | In formation | Diving |
|---|---|---|
| Drone (green) | 30 | 60 |
| Stinger (red) | 50 | 100 |
| Warden (yellow) | 80 | 160 |

Clearing a wave earns:
- **Wave bonus:** 1,000 × the wave number (up to 9,000 from wave 9).
- **Speed bonus:** 2,000 more if you clear it before the Crossfire Hurricane comes out.

Escaping through the tunnel earns neither; you keep only the points already scored. For example, on wave 3:

| How the wave ends | Bonus |
|---|---|
| Cleared before the Crossfire Hurricane comes out | 5,000 |
| Cleared after it comes out | 3,000 |
| Escape tunnel | 0 |

- **High scores:** a top-10 table with 3 initials (up/down change the letter, button 1 or right moves on, button 2 or left goes back), kept in `hi/exile.hi` and shown in the menu.
- **Hardware note:** Exile uses the Scramble board as it is, except that this port draws its enemy shells 2×3 pixels (Scramble draws single pixels) so they stay visible on a modern screen.
- **Rebuilding the ROM set:** in `source/exile/`, `python3 build.py exile` assembles `exile.asm` (main CPU) and `sound.asm` (sound CPU) with `z80asm` and draws the graphics and colour PROM with `build_gfx.py` (the title logo comes from `logo.py`, the intermissions from `cutgen.py`); zip the files in `exile/` as `exile.zip`.

## TKO Tommy


An original boxing game written for pi-VAntAGE in 2026 (working title: Ringside Riot). It runs on Capcom's 1943 board, which pi-VAntAGE emulates at full speed on a Pi Zero, and plays with a joystick or with a trackball and one button. You are Tommy, the little guy in red-and-white striped trunks, seen from behind and springing up to land his punches, fighting your way up a ladder that never ends. The ladder runs in laps of four bouts: the four regulars below, then four made-up challengers, then the regulars again, and so on. Every lap, whoever steps in is more aggressive than the last time round. Each bout is up to three rounds of 30 seconds, with a five-second animated round-card introduction before each round. Normal punches take 24 frames; opponent wind-ups and recovery allow more time to react. Lose once and the game's over: if your score makes the top ten, enter your initials. The crowd gets to its feet when the punches land.

| Bout | Opponent | Build | How they fight |
|---|---|---|---|
| 1 | **Brick Slabchest**, the Scrapyard Kid | Short and skinny | Slow wind-ups, mostly jabs, a glass jaw (every punch hurts him a little more). Loves to stop and show off, which leaves him wide open. |
| 2 | **Buck Rockgroin**, the Shark | Lean, never still | Quick on his feet and with his hands. Fakes his hooks (starts on one side, switches to the other), follows a jab with a fast hook, and slips more punches than anyone. |
| 3 | **Angus Beefknuckle**, the Bruiser | Long arms, huge biceps, an auburn mane | The fastest hands on the ladder: big hooks with barely any wind-up that often come in pairs, and uppercuts that really hurt. Once he's below half strength he winds up faster. |
| 4 | **Big McLargeHuge**, the champion | The biggest by far, slow | Body shots that reach his armored guard inflict one health unit of damage, he shrugs off part of every punch, a blocked punch can bring a jab straight back, and he hits hardest. |

Each regular has his own game plan:

- **Brick Slabchest, the showboat:** jab, jab, hook, then a taunt you can punish. Hurt, he backs off.
- **Buck Rockgroin, the hit-and-runner:** quick bursts of two or three punches, then he's off to the far side of the ring. Watch for fake hooks.
- **Angus Beefknuckle, the pressure fighter:** keeps walking you down and chains hook, hook, uppercut, with little rest between. Stop paying attention and he'll put you on the canvas.
- **McLargeHuge, the counter-puncher:** stays planted and waits for you to miss, then answers with an uppercut, more often when he's hurt.

- **To play:** pick it in the menu, or run `vantage tkotommy`. Free play by default; switch it off in the DIP settings to use coins.
- **Joystick:**
  - *Left / right:* dodge.
  - *Down (hold):* block (crouching guard).
  - *Button 1 / button 2:* right / left punch to the body.
  - *Up + button:* punch to the face.
  - *Game options > Swap Buttons 1 & 2:* reverse the two action assignments for this game, including mouse buttons. The setting is saved without changing joystick configuration.
  - *Hold Coin (SELECT), then button 1:* super punch, (see below). In a game, Coin is SELECT: coins only count on the title and initials pages.
- **Trackball and one button** (a Centipede-style cabinet):
  - *Roll left / right:* Tommy slides across; far enough out, he's clear of a punch from that side.
  - *Roll back toward you:* he crouches into a block. *Roll away:* he leans in.
  - *Let the ball rest:* he drifts back to the middle.
  - *The button:* punches with the right hand (button 1) or left hand (button 2). Leaning in, the punch goes to the face; otherwise to the body.
  - *Hold the button:* power up a super punch.
  - *Spin the ball (or tap the button):* get up after a knockdown.
  - The fire button also starts a game from the title page.
- **How they fight back:** every opponent moves around the ring - circling, stepping in and out, stepping in square to throw, knocked back a step when a punch lands - Buck Rockgroin quick and all over the ring, McLargeHuge slow and close. Tommy turns to keep facing them. They defend, too:
  - *Evading:* a punch thrown into his guard can find nothing as he sways out of the way, and he may come straight back with a quick jab or hook. Even wide open after a miss he sometimes gets away.
  - *Reading you:* when you start a punch, he may move his guard to cover where it's going.
  - *No free beatings:* three clean hits in a row and he covers up, then jabs back.
  - Each man evades and reads at his own rate (Buck Rockgroin most, Brick Slabchest least), and everyone gets better at both every lap.
- **How to win:**
  - Every opponent winds up before he punches. Hooks and jabs can be blocked for one health unit of chip damage or evaded entirely; uppercuts must be evaded.
  - When he misses or is successfully blocked, he is open for a longer counterattack opportunity. Opponent wind-ups and pauses are slightly longer, and Tommy’s normal punch and evade cycles are 24 and 22 frames.
  - A punch to the face during his wind-up stops the punch and earns a star (up to 3).
  - *Super punch:* hold Coin (SELECT) and Tommy crouches and powers up at once, with a yellow meter immediately to the right of the three star indicators beneath Tommy’s name: under a second, ticking as it builds, until he flashes. Then press button 1 (press it early and he throws as soon as he's ready): he springs into a punch worth a third of the opponent's strength and 500 points. On the trackball with one button, keep holding the button after a punch instead, and let go to throw. He can't dodge while he charges, but nothing is lost: let go early or get hit, and the charge stays on the meter until the next time you power up (it empties when the bout ends). A star makes it ready at once.
  - His guard covers either his face or his body: aim for the open one. McLargeHuge’s armored body takes one health unit from a body shot that reaches his guard. Three guard hits in a row and he covers up, then answers with a jab.
  - The card before each bout gives a tip about the man you're facing.
- **Knockdowns:**
  - Knock him down three times for a T.K.O., or keep him down for a count of 10 for a K.O.
  - When Tommy goes down, tap action buttons repeatedly to get up before 10; faster taps raise Tommy sooner and make him visibly struggle. Only three knockdowns in the same round count as a T.K.O. against him.
  - Tommy is quick and tough for his size: he rolls with punches (taking only about five eighths of their force), shakes off a hit fast, gets his breath back (a point every two seconds) while he isn't being hit, much faster (about 2 points a second) while the other man is down for the count, and gets one third of his strength back in the corner between rounds.
  - After three rounds, the decision goes to the fighter with more judges’ points: 1 per landed normal punch, 3 per landed super punch (opponent uppercut), and 5 per knockdown scored, in addition to the punch points. Misses and blocks score zero. Remaining health breaks a tie; an exact tie goes to Tommy. Judges’ points are separate from arcade score. The default high-score table starts at 30,000; saved scores are retained. The ring girl, Stacy, wears a red, blue or purple bikini for rounds 1, 2 and 3 respectively.
- **The laps:** bouts 1-4 are the regulars; beat McLargeHuge and you're champion. Bouts 5-8 are made-up challengers: one of the four bodies in another fighter's colours (or a fifth set), an exaggerated boxer name, such as "Slab Hammerjaw" (the scoreboard shows just the surname when the whole name won't fit), a nickname, one of the four game plans and two or more of the abilities above (one more every couple of bouts, up to five). Bouts 9-12 bring the regulars back for title defences, then new challengers again, and so on.
- **More aggressive every lap:** quicker wind-ups (2 frames a lap), harder punches, less rest between attacks, shorter openings after a miss, better evading and reading, and up off the canvas sooner. It stops climbing after 12 laps (bout 49).
- **High scores:** TKO Tommy uses initialization signature `e100,46,03,01` (30,000 default). Existing installations should update `/opt/vantage/hiscore.dat` without deleting `/opt/vantage/hi/tkotommy.hi`. The top ten (score, initials and the bout reached) are kept between sessions and shown in the menu. On the title page the instructions and the table take turns. To enter initials: up/down or roll the ball to change a letter, button 1 for the next, button 2 to go back.
- **Difficulty:** DIP setting (easy, normal, hard, very hard). Every opponent also winds up faster each round.
- **Attract mode:** the title page (the logo, then the instructions and the top-ten table in turn) and, after 10 seconds, a demo bout against one of the four regulars, fighting his own way, with sound if *Attract sounds* is on. The computer's Tommy dodges, counters, and powers up super punches in the quiet moments to throw when the opponent is open. START, a coin or the fire button ends it.
- **Rebuilding the ROM set:** in `source/tkotommy/`, `python3 build.py <folder>` draws the graphics and colour PROMs (`art.py`), assembles `tkotommy.asm` (main CPU) and `sound.asm` (sound CPU, YM2203) with `z80asm`, and writes `<folder>.zip`. Each opponent's abilities are a record in `tkotommy.asm` (wind-up times, damage, punch mix, special moves); their look is an entry in `art.py`.

## Roadmap: games VAntAGE could support

From the [VAntAGE unofficial development roadmap](https://greg-kennedy.com/vantage/roadmap.html). None are emulated yet; they appear in the menu's ROADMAP tab. Most would be new drivers on boards VAntAGE already emulates; Crazy Climber, Bagman, CVS and Turbo would need new boards.

- **New boards:** Crazy Climber, Bagman, CVS (Century) games, Turbo
- **Galaga board:** Xevious, Dig Dug *(partial)*
- **Pac-Man board:** Big Bucks, Cannon Ball *(partial)*, Dream Shopper *(partial)*, MTV Rock 'n Roll Trivia 2, Naughty Mouse *(partial)*, Shoot the Bull *(trackball)*, Woodpecker
- **Galaxian board:** Bongo, King & Balloon *(DAC speech)*, Moonwar *(partial, spinner)*, Ozon I, Streaking
- **Moon Cresta board:** Azurian Attack *(partial)*, Moon Quasar *(partial)*, Sky Base
- **Space Invaders board:** Bowling Alley *(trackball)*, Laguna Racer *(spinner)*, Shuffleboard *(trackball)*, Space Invaders II (Midway, cocktail), Indian Battle, Lupin III, Ozma Wars, Polaris, Rolling Crash / Moon Base, Shuttle Invader, Sky Love, Space Laser *(preliminary)*, Yosaku To Donbei
- **Donkey Kong board:** Donkey Kong 3 (bootleg), Drakton, Eight Ball Action, Herbie at the Olympics, Hero in the Castle of Doom, Hunchback, Pest Place, Radar Scope, Shooting Gallery, Special Forces, Special Forces II, Street Heat, Super Bike
- **Zaxxon board:** Congo Bongo, Future Spy, Ixion (prototype), Jackson, Razzmatazz, Super Zaxxon, Tip Top
- **Scramble board:** A. D. 2083, Cavelon, Crazy Kong, Hunchback, Hunchback Olympic, Mariner, Mars, Mr. Kougar, New Sinbad 7
- **Lady Bug board:** Dorodon (sets 1 and 2), Space Raider
- **Phoenix board:** Pleiads, Survival
- **Super Cobra board:** Mighty Monkey, Minefield
- **The Glob board:** IGMO, Megadon, Super Glob

To add a game, write a driver in `source/src` like the existing ones, add it to `boards.c`, and re-run `frontend/gen_catalogue.py`.

## Building by hand

```
sudo apt install build-essential libsdl2-dev zlib1g-dev
cd source && make PI=1      # PI=1 = ARM1176 tuning for Pi Zero / Pi 1; omit elsewhere
```

This builds `src/vantage` and `frontend/vantage-menu`. Copy both into `/opt/vantage`, or let `./install.sh --build` do it.

## Licences

- **The emulator and the game menu** (`source/src/`, `source/frontend/`, `bin/`) stay under the original VAntAGE licence in `VANTAGE.DOC`: free for non-commercial use, distributed with source, no ROMs.
- **The browser player** (`web/`) is part of pi-VAntAGE and stays under the VAntAGE licence, since it compiles in the emulator's Z80 core; the Exile ROM set inside it is GPL.
- **Exile** (`source/exile/` and its ROM set, `data/roms/exile.zip`) is free software under the GNU General Public License, version 3 or later, © 2026 TomServo. The licence text is in `source/exile/COPYING`, every Exile source file starts with the GPL notice, and the title page carries the copyright line.
- **TKO Tommy** (`source/tkotommy/` and its ROM set, `data/roms/tkotommy.zip`) is likewise GPL-3.0-or-later, © 2026 TomServo, with the licence text in `source/tkotommy/COPYING`. All its characters and art are original.

## Credits

- **Raspberry Pi port, Exile and TKO Tommy:** TomServo-Mst3k.
- **VAntAGE:** created by Brian Lewis (2001), the original DOS emulator this port is built on. Version 1.13p1 is a later update by a contributor. Z80 core behaviour follows Neil Bradley's MZ80; the sound cores contain MAME code. The original licence applies: free for non-commercial use, distributed with source, no ROMs.
- **Menu trivia:** years and makers from the [MAME 2003-Plus](https://github.com/libretro/mame2003-plus-libretro) metadata; production figures and facts from Wikipedia, The Strong National Museum of Play, the International Arcade Museum, EBSCO Research Starters, the Video Game Sales Wiki and Tri-Billiards' arcade list (sources per figure in `frontend/gen_trivia.py`).
- **Players, joystick and button names:** the [controls.dat](http://controls.arcadecontrols.com) project (SirPoonga and contributors, 0.141.1) via [yo1dog/controls-dat-json](https://github.com/yo1dog/controls-dat-json).
- **Downloaded screenshots:** [libretro-thumbnails](https://github.com/libretro-thumbnails) and the [Arcade Database](https://adb.arcadeitalia.net) by motoschifo. The pictures belong to their owners and are fetched to your Pi on request; none are included.
