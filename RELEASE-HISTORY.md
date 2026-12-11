# VAntAGE for Raspberry Pi – Release History (r1 to 0.1)

Nov 29, 2026 · @KR

## Overview

Sixty-two releases of the Raspberry Pi port of VAntAGE 1.13p1 (Brian Lewis's emulator, as updated by a later contributor) were delivered between 28 November and 11 December 2026. r1 was the complete port. r2 to r37 fixed speed, smoothness, display and gamepad issues found while testing on a Pi Zero, redesigned the game menu, made its screenshots much faster to get, and rebuilt the sound for quality. r38 added Exile, an original game written for the port on Scramble hardware, r39 an attract-sound switch for every game, r40 Exile's escape tunnel, new controls and power-chord music, r41 an easier start and a new attract riff, r42 cleaner music, r43 guitar picks that draw a swarm, r44 a shorter README, r45 grenade and pick fixes, r46 an earlier Crossfire Hurricane, r47 grenades on a quick tap, r48 a new Exile logo, r49 a faster grenade for Keith, r50 a gentler difficulty curve after wave 3, r51 "pew pew" attract sounds, r52 pews for Keith's and Mick's throws, r53 intermissions, r54 a whirlwind for the Crossfire Hurricane, r55 attract sounds every 7th round, r56 Exile on the Ready to play tab, r57 more enemy fire and an impatient Crossfire Hurricane, r58 an earlier Hurricane and numbered acts, r59 the Hurricane's timing settled at 20 to 15 seconds, r60 an exploding guitar pick and faster fighters, r61 a spinning hurricane, a guitar and a microphone, and r62 Exile under the GNU GPL. With so much changed, and the port now a new release on a new platform, it was then released on GitHub as **pi-VAntAGE 0.1**, the first numbered release, with new ships for Keith and Mick; r1 to r62 count as its test builds.

| Release | Delivered | Package | Main theme |
| --- | --- | --- | --- |
| 1.13p1r17 | 29 Nov 2026, 16:35 | vantage-pi-1.13p1r17.zip | D-pad control in Pac-Man and other maze games: 4-way stick emulation and turn assist |
| 1.13p1r18 | 29 Nov 2026, 17:35 | vantage-pi-1.13p1r18.zip | Menu named pi-VAntAGE, build information moved under the tabs; credit to Brian Lewis |
| 1.13p1r19 | 29 Nov 2026, 17:40 | vantage-pi-1.13p1r19.zip | Command-line banner, emulator window and vantage.cfg header renamed pi-VAntAGE |
| 1.13p1r20 | 29 Nov 2026, 17:55 | vantage-pi-1.13p1r20.zip | Command-line banner shortened to a single line |
| 1.13p1r21 | 29 Nov 2026, 18:35 | vantage-pi-1.13p1r21.zip | Game menu shows each game's saved high score above the screenshot |
| 1.13p1r22 | 29 Nov 2026, 19:40 | vantage-pi-1.13p1r22.zip | Hide launch screen: black screen instead of console text around games |
| 1.13p1r23 | 29 Nov 2026, 20:05 | vantage-pi-1.13p1r23.zip | 4-way joystick and turn assist selectable per game in the game options |
| 1.13p1r24 | 29 Nov 2026, 20:15 | vantage-pi-1.13p1r24.zip | Turn assist shown and set on a 0 to 50 scale instead of frames |
| 1.13p1r25 | 29 Nov 2026, 21:25 | vantage-pi-1.13p1r25.zip | SHIFT (hotkey) button for second button functions; README sections on samples and joystick limits; HIGH SCORE in capitals |
| 1.13p1r26 | 29 Nov 2026, 22:10 | vantage-pi-1.13p1r26.zip | Fixes r25's emulator not loading on older systems (games wouldn't start); Reset joystick settings; menu can't be locked out |
| 1.13p1r27 | 29 Nov 2026, 23:05 | vantage-pi-1.13p1r27.zip | No keyboard needed: START + COIN exit by default, pad-only joystick setup, SHIFT functions screen with locks |
| 1.13p1r28 | 29 Nov 2026, 23:35 | vantage-pi-1.13p1r28.zip | Pixel-perfect scaling explained in the README and menu |
| 1.13p1r29 | 29 Nov 2026, 23:55 | vantage-pi-1.13p1r29.zip | Smaller logo on an oval badge of cycling screenshots, with speed stripes |
| 1.13p1r30 | 30 Nov 2026, 00:25 | vantage-pi-1.13p1r30.zip | Logo badge 40% larger; its screenshots change 50% faster |
| 1.13p1r31 | 30 Nov 2026, 01:15 | vantage-pi-1.13p1r31.zip | Players, joystick and button names under the screenshot; logo badge resumes at once after a game |
| 1.13p1r32 | 30 Nov 2026, 01:50 | vantage-pi-1.13p1r32.zip | Trivia blurb (release year, maker, production estimates, facts) in place of the title under the screenshot |
| 1.13p1r33 | 30 Nov 2026, 02:00 | vantage-pi-1.13p1r33.zip | Menu program renamed vantage-menu throughout; README reviewed and brought up to date |
| 1.13p1r34 | 30 Nov 2026, 13:40 | vantage-pi-1.13p1r34.zip | Rename option for games, with an on-screen keyboard for the pad |
| 1.13p1r35 | 30 Nov 2026, 15:40 | vantage-pi-1.13p1r35.zip | Menu log (vantage-menu.log) with crash backtraces; the menu says why it stopped; retries taking the screen back after a game |
| 1.13p1r36 | 30 Nov 2026, 17:05 | vantage-pi-1.13p1r36.zip | Initials next to the menu's high score; 1943 and Mr. Do! high scores no longer lost |
| 1.13p1r37 | 30 Nov 2026, 17:25 | vantage-pi-1.13p1r37.zip | Fix: r36 didn't save new high scores in 1943, Galaga and other games |
| 1.13p1r38 | 11 Dec 2026, 05:30 | vantage-pi-1.13p1r38.zip | New game: Exile, an original Z80 game on Scramble hardware, with its ROM set |
| 1.13p1r39 | 11 Dec 2026, 06:45 | vantage-pi-1.13p1r39.zip | Attract sound on/off for every game, in the menu; Exile's attract mode gets sounds |
| 1.13p1r40 | 11 Dec 2026, 07:20 | vantage-pi-1.13p1r40.zip | Exile: escape tunnel, a grenade button each for Keith and Mick, power-chord music |
| 1.13p1r41 | 11 Dec 2026, 07:25 | vantage-pi-1.13p1r41.zip | Exile: easier early waves, new rock riff for the attract mode and tunes |
| 1.13p1r42 | 11 Dec 2026, 07:35 | vantage-pi-1.13p1r42.zip | Exile: cleaner music, plucked with the AY's decay envelope |
| 1.13p1r43 | 11 Dec 2026, 07:45 | vantage-pi-1.13p1r43.zip | Exile: picks draw a swarm, and the Crossfire Hurricane circles them |
| 1.13p1r44 | 11 Dec 2026, 08:10 | vantage-pi-1.13p1r44.zip | README trimmed by half, Exile scoring and bonuses documented, credits revised |
| 1.13p1r45 | 11 Dec 2026, 08:25 | vantage-pi-1.13p1r45.zip | Exile: grenades reach every row, picks always throw |
| 1.13p1r46 | 11 Dec 2026, 08:35 | vantage-pi-1.13p1r46.zip | Exile: the Crossfire Hurricane comes out after 30 seconds |
| 1.13p1r47 | 11 Dec 2026, 08:50 | vantage-pi-1.13p1r47.zip | Exile: a quick tap of a button throws a grenade |
| 1.13p1r48 | 11 Dec 2026, 09:05 | vantage-pi-1.13p1r48.zip | Exile: new rounded, slanted title logo |
| 1.13p1r49 | 11 Dec 2026, 09:10 | vantage-pi-1.13p1r49.zip | Exile: Keith throws fast, light grenades; Mick slow, heavy ones |
| 1.13p1r50 | 11 Dec 2026, 09:30 | vantage-pi-1.13p1r50.zip | Exile: enemies slower and less aggressive after wave 3 |
| 1.13p1r51 | 11 Dec 2026, 09:40 | vantage-pi-1.13p1r51.zip | Exile: attract mode plays "pew pew" shots instead of the rock riffs |
| 1.13p1r52 | 11 Dec 2026, 09:45 | vantage-pi-1.13p1r52.zip | Exile: Keith's and Mick's throws pew too, light and heavy |
| 1.13p1r53 | 11 Dec 2026, 10:55 | vantage-pi-1.13p1r53.zip | Exile: intermissions between waves and in attract mode |
| 1.13p1r54 | 11 Dec 2026, 11:00 | vantage-pi-1.13p1r54.zip | Exile: the Crossfire Hurricane is a whirlwind, not a tank |
| 1.13p1r55 | 11 Dec 2026, 11:35 | vantage-pi-1.13p1r55.zip | Exile: attract sounds every 7th round, intermissions included; tagline removed |
| 1.13p1r56 | 11 Dec 2026, 12:05 | vantage-pi-1.13p1r56.zip | Exile on the Ready to play tab, new menu screenshot, a little more enemy fire in waves 1–2 |
| 1.13p1r57 | 11 Dec 2026, 12:25 | vantage-pi-1.13p1r57.zip | Exile: more enemy fire, more dives, Hurricane after 20–25 s or 8 s of loitering |
| 1.13p1r58 | 11 Dec 2026, 12:45 | vantage-pi-1.13p1r58.zip | Exile: Hurricane after 10–15 s or 6 s of loitering; acts numbered on past 3 |
| 1.13p1r59 | 11 Dec 2026, 12:55 | vantage-pi-1.13p1r59.zip | Exile: Hurricane after 20 s on wave 1, half a second sooner each wave, never under 15 s |
| 1.13p1r60 | 11 Dec 2026, 13:40 | vantage-pi-1.13p1r60.zip | Exile: Keith's pick goes off, destroying the fighters swarming it; faster fighters |
| 1.13p1r61 | 11 Dec 2026, 14:00 | vantage-pi-1.13p1r61.zip | Exile: the Hurricane is a spinning hurricane seen from above; Keith is a guitar, Mick a microphone |
| 1.13p1r62 | 11 Dec 2026, 14:15 | vantage-pi-1.13p1r62.zip | Exile released under GPL-3.0-or-later; copyright line on its title page |
| 0.1 | 11 Dec 2026, 16:25 | vantage-pi-0.1.zip | First numbered release, on GitHub: new ships for Keith and Mick, roomier text, softer sound, Exile in a web browser |
| 1.13p1r16 | 29 Nov 2026, 16:10 | vantage-pi-1.13p1r16.zip | Joystick configuration screen (global buttons for menu and games); port credit |
| 1.13p1r15 | 29 Nov 2026, 15:45 | vantage-pi-1.13p1r15.zip | High scores kept between sessions; Ready to play lists only verified games |
| 1.13p1r14 | 29 Nov 2026, 15:30 | vantage-pi-1.13p1r14.zip | Scanline strength 25–100% (even lines), menu screensaver |
| 1.13p1r13 | 29 Nov 2026, 14:50 | vantage-pi-1.13p1r13.zip | Screenshots from libretro-thumbnails (tested live), Arcade Database as fallback, download log |
| 1.13p1r12 | 29 Nov 2026, 10:40 | vantage-pi-1.13p1r12.zip | Downloads now replace screenshots made from ROMs; snapshot folder explained |
| 1.13p1r11 | 29 Nov 2026, 09:25 | vantage-pi-1.13p1r11.zip | Screenshot downloads fixed when a folder isn't writable (curl error 23) |
| 1.13p1r10 | 29 Nov 2026, 04:20 | vantage-pi-1.13p1r10.zip | Sound quality: 16-bit chips, clean resampling, steady pitch, original-hardware fixes |
| 1.13p1r9 | 29 Nov 2026, 03:25 | vantage-pi-1.13p1r9.zip | Screenshots downloaded from the Arcade Database, and made faster from ROMs |
| 1.13p1r8 | 29 Nov 2026, 02:32 | vantage-pi-1.13p1r8.zip | Game menu redesigned in the style of Game Launcher, with screenshots |
| 1.13p1r7 | 29 Nov 2026, 02:10 | vantage-pi-1.13p1r7.zip | Gamepad no longer scrolls the menu at startup |
| 1.13p1r6 | 29 Nov 2026, 01:55 | vantage-pi-1.13p1r6.zip | VSync made to work, on by default |
| 1.13p1r5 | 28 Nov 2026, 23:56 | vantage-pi-1.13p1r5.zip | Release name shown in the menu |
| r4 | 28 Nov 2026, 23:42 | vantage-pi-1.13p1-r4.zip | Sound holds the game back, as in DOS VAntAGE |
| r3 | 28 Nov 2026, 23:39 | vantage-pi-1.13p1-r3.zip | Steadier timing, correct pitch, Speed option |
| r2 | 28 Nov 2026, 22:58 | vantage-pi-1.13p1-r2.zip | Speed and drawing performance, desktop shortcut |
| r1 | 28 Nov 2026, 19:11 | vantage-pi-1.13p1.zip | Initial port, game menu, catalogue, installer |

Each revision below lists what it:
- **added**
- **changed**
- **fixed**
- **removed**

Updating to any release means re-running `./install.sh`; ROMs and settings are kept. Emulation output never changed between releases: every release was re-checked as pixel-identical to the original MZ80 core on all 79 games with available ROMs.

The name "1.13p1r5" was introduced in r5. Earlier packages were labelled 1.13p1 inside the program, with r2 to r4 only in the zip file names.

## r1 – Initial Raspberry Pi port (1.13p1)

r1 turned the DOS source into a Linux/SDL2 program for the Pi Zero, with a game menu, the 90-game catalogue, the roadmap list and an installer.

**Added**

- **New Z80 CPU core in C** (`cz80.c`), replacing Neil Bradley's 22,000-line x86-assembly MZ80. It copies MZ80 exactly, including its quirks:
  - its instruction timing, its idle-loop handling (HALT, `JR $`), its interrupt and EI sequencing, and its way of computing the R register
  - its handling of invalid opcodes, of memory handlers on word and stack accesses, and its flag results bit for bit
  - a build switch (`-DCZ80_REAL_FLAGS`) for true Z80 behaviour, which passes the ZEXDOC/ZEXALL CPU tests 67/67
- **C versions of the x86 graphics code**: `VIDASM.ASM`, `BLIT.S` and 20 inline-assembly blocks, each checked byte-for-byte against the original.
- **SDL2 platform layer** replacing DOS hardware code:
  - display: KMS/DRM or desktop window, VGA palette emulation, 4:3 aspect, rotation, scanlines
  - sound: a software mixer replacing the SEAL Sound Blaster library
  - input: keyboard, joysticks and gamepads
- **Game menu** (`vantage-fe`), driven by joystick or keyboard. It has three tabs: Ready to play, All supported and Roadmap. Per-game options cover picture rotation, scanlines, frame skip, smoothing and start-at-boot. The system menu has monitor rotation, pixel-perfect scaling, exit, reboot and shut down.
- **Game catalogue** of the 90 supported games with a test status for each, plus the 73 games on the unofficial VAntAGE roadmap, grouped by board.
- **Installer** (`install.sh`): installs to `/opt/vantage`, adds the `vantage` and `vantage-menu` commands, has an optional `--autostart` boot service, and builds from source on 64-bit systems.
- **New settings**: `fullscreen`, `pixelperfect`, `smooth`, `aspect`, `rotdisplay`; `soundcard=1` became SDL audio, on by default.
- **Machine-readable game list** (`vantage -listdata`), used to build the catalogue.
- **Prebuilt ARMv6 binaries** for 32-bit Raspberry Pi OS, plus full source and the original `VANTAGE.DOC` licence. No ROMs are included.

**Fixed (bugs in the original driver code, found with AddressSanitizer)**

- 1942 drew sprites past the end of the screen buffer and crashed on ARM. The buffer now has a margin.
- Zaxxon's background setup wrote past its buffer and read before another one.
- The Moon Cresta volume register used a negative shift, which would crash with sound on.
- Sound buffers overran when a CPU ran slightly past the end of its frame (SN76496 and the other sound chips).
- Running with `-headless` saved `soundcard=0` to `vantage.cfg`.
- Choosing original rotation for one game saved `rol=yes` and changed every other game.

**Verified**

- All 79 games with available ROMs are pixel-identical to a build using the original MZ80 assembly, over 2,400 frames of scripted play.
- The ARMv6 build gives the same frames as x86.
- Galaga and The Glob also match on full register and cycle traces.

## r2 – Speed and drawing performance

r2 answered the report that play was extremely slow. The causes were three clocks fighting over the game's pace, and slow drawing when no GPU renderer was in use.

**Changed**

- **Frame pacing**: one fixed 60 Hz schedule. It sleeps between frames instead of busy-waiting, which matters on the Pi Zero's single core. Before, the frame timer, the display's vsync and the sound card each paced the game, and together they could halve the frame rate.
- **Sound sync**: DOS VAntAGE stopped the game until the sound card caught up. Sound now plays slightly faster or slower to stay in step with the game.
- **GPU first**: the emulator and menu ask for the Pi's OpenGL ES 2 renderer and fall back automatically if it is missing.
- **Startup message**: the terminal now shows the video driver and renderer in use, for example `Video: ..., renderer opengles2 (GPU)`.
- **Game menu**: it redraws only when something changes, instead of continuously.

**Added**

- **Fast software drawing**: without a GPU, the picture is drawn at 2x or 3x straight into the window. This is about 30 times cheaper than SDL's full-screen software scaling.
- **`autoskip` setting** (default yes): late frames are not drawn, so the game keeps its speed.
- **Menu shortcut**: a desktop entry under *Menu > Games > VAntAGE Arcade* and a desktop icon.
- **README sections**: "Starting the game menu" and "Performance and speed".

**Fixed**

- The SEAL emulation slept 1 ms on every audio update. That sleep is removed.
- A buffer overrun when sound resynchronised. It surfaced at the 11025 and 44100 Hz sample rates.

**Removed**

- The sound card's blocking wait, the busy-wait timer and the per-frame sleep in the audio update.

## r3 – Steadier timing, correct pitch, Speed option

r3 answered the report that games were now too fast. It removed bursts of extra speed, corrected the sound pitch, and added a speed control.

**Changed**

- **No catch-up bursts**: after a slow frame, the game now catches up by at most one frame and lets any further lost time go. r2 could run several frames back to back, undrawn, which looked like spurts of speed.
- **Display-paced timing**: on a screen of about 60 Hz, the game can follow the screen's refresh. Other screens use the timer. A safety limit keeps the game under about 61 frames/s if a driver claims vsync but doesn't wait for it.
- **Exact sound per frame**: each frame now gets exactly one frame's worth of sound (samplerate ÷ 60). The DOS extra-samples trick had raised the pitch about 2%.
- **Steadier sound sync**: a slow correction holds the sound buffer at its target level.

**Added**

- **`speed` setting** (percent, default 100), and a per-game *Speed* option in the menu: 100, 98, 96, 94, 92, 90, 85, 80, 105, 110%.
- **`pacing` setting**: 0 auto, 1 timer, 2 display.
- **Speed report**: when you quit from a terminal, a line like `Game speed: 58.8 frames/s (target ...), N% of frames drawn, pacing: ...`.

**Fixed**

- **An original VAntAGE bug**: numeric command-line options (`-frameskip`, `-samplerate`, `-vol` and others) were saved into `vantage.cfg` permanently. A typo marked the wrong table, `configs[]` instead of `configvals[]`.
- **Setting leaks**: `speed`, `pacing` and `autoskip` given on the command line are no longer saved to `vantage.cfg`.

## r4 – Sound holds the game back, as in DOS VAntAGE

r4 set the default speed to the original DOS VAntAGE pace: about 58.8 frames/s at 22050 Hz, roughly 2% slower than r3. This followed the request that the sound hold the game back a little.

**Added**

- **`soundpace` setting** (default yes). Each frame again gets the DOS amount of sound (samplerate ÷ 60 plus a few samples), played at the true sample rate. The game runs at samplerate ÷ samples-per-frame: 58.8 frames/s at 22050 Hz, about 59.0 at 11025 or 44100 Hz. `soundpace=no` gives exactly 60 frames/s.

**Changed**

- **All games, one pace**: the slower speed applies to every game, including those without streamed sound, such as Pac-Man and Galaga.
- **Timer pacing with soundpace on**: 58.8 frames/s isn't the screen's rate, so with `soundpace=yes` the timer paces the game instead of the display.
- **`speed` applies on top**: `speed=95`, for example, gives 95% of 58.8 frames/s.
- **Speed report**: now names the pacing as "timer" or "display vsync".

**Replaced from r3**

- The r3 default of exactly one 60 Hz frame of sound per frame. It is still available as `soundpace=no`.

## 1.13p1r5 – Release name in the menu

r5 changed no game behaviour: speed, sound and picture are as in r4. It put the release name where you can see it.

**Changed**

- **Menu title bar**: now reads "VAntAGE 1.13p1r5 for Raspberry Pi"; before, it said "VAntAGE 1.13p1 for Raspberry Pi". The menu's window title shows the name too.
- **Other places the name appears**: the emulator's startup banner (`vantage -listgames`) and the header line of `vantage.cfg`. Before, these showed `1.13p1-pi1` and `1.13p1`.
- **Package name**: now `vantage-pi-1.13p1r5.zip`.

**Added**

- **`source/src/version.h`**: the single place the release name is set, read by the emulator, the menu, the Makefiles and the config file.

**Unchanged on purpose**

- Each game's "Verified: identical to DOS VAntAGE 1.13p1" note still names 1.13p1, the original version the port was checked against.

## 1.13p1r6 – VSync made to work, on by default

r6 connected the *VSync Display* option to the new display code, so the picture is tear-free, and made it the default. In r2 to r5 the option did nothing.

**Fixed**

- **VSync Display had no effect**: the option in the Tab menu and `vsync=` in `vantage.cfg` changed nothing. The r2 display rewrite replaced what they controlled without reconnecting them, and with sound pacing on, the setting was also overridden at startup.
- **Tab-menu choice not remembered**: changing VSync in the in-game menu is now saved for next time.

**Changed**

- **`vsync` defaults to yes.** Each picture is shown at the screen's refresh, with no tearing line.
- **Instant toggle**: switching VSync in the Tab menu now takes effect immediately; the display is set up again without restarting the game.
- **Pacing with vsync on**:
  - At the default 58.8 frames/s (`soundpace=yes`), the timer paces the game and vsync keeps the picture tear-free. One picture is shown twice about once a second.
  - With `soundpace=no` and `speed=100` on a 60 Hz screen, the screen paces the game at exactly 60 frames/s, which is perfectly smooth.
- **Late-frame tolerance**: with vsync on, a frame may wait up to one screen refresh, so the timer allows that much lateness before skipping a picture.
- **Non-60 Hz screens**: on 30, 50 or 75 Hz screens vsync turns itself off and a reminder to choose a 60 Hz mode in raspi-config is printed.
- **Startup and quit messages**: they now say `vsync on (tear-free, timer paces the game)`, `vsync on (display paces the game)` or `vsync off`.
- **Release name**: VAntAGE 1.13p1r6.

**Installer**

- When upgrading from r5 or earlier, `install.sh` changes `vsync=no` to `vsync=yes` in your existing `vantage.cfg`, once. Earlier releases had saved it as no. Your other settings are left alone.

## 1.13p1r7 – Gamepad no longer scrolls the menu at startup

r7 fixed the game menu scrolling on its own when a USB Gravis GamePad Pro was connected at startup, until a button was pressed.

**Fixed**

- **Phantom scrolling in the menu**: the Gravis GamePad Pro USB reports its stick on a 0–255 scale and sends nothing until something on it changes. Until then Linux reads the stick as 0, which means full up and left, and SDL passes that on as stick movement right after the pad is opened. The menu took it as the stick held up, so it scrolled until a button press made the pad send its real centred position.
  - The menu now ignores stick values replayed in the first moments after a pad is opened.
  - It uses a pad's stick only after that pad has sent real input, or when the stick already reads centred.
  - A button press always counts as real input.
  - Normal joysticks, whose sticks read centred from the start, work immediately as before.
- **Same safeguard in the emulator**: a pad's stick is treated as centred until that pad reports a change. This matters when a game starts straight from boot (start-at-boot), before anyone has touched the pad.
- **Duplicate pad handles**: SDL announces already-connected pads again at startup, and the menu opened each one a second time. It now checks for pads it already has.

**Changed**

- **Menu stick and d-pad input**: the menu now reads them by checking their state, instead of reacting to each movement event. Holding a direction still auto-repeats, and releasing a keyboard key no longer cancels a direction held on the pad.
- **Release name**: VAntAGE 1.13p1r7.

**Tested**

- With a simulated pad whose stick reads full up/left at startup:
  - the r6 menu redrew 39 times in 3 seconds (constant scrolling)
  - the r7 menu redrew 3 times (idle)
  - after the simulated pad reported, one press down moved the selection by exactly one entry.

## 1.13p1r8 – Redesigned game menu, in the style of Game Launcher

r8 redesigned the game menu after Dave Dribin's Game Launcher. It keeps all the per-game information and adds screenshots made from your own ROMs. The emulator itself is unchanged.

**Changed**

- **New look**:
  - drawn at the screen's full resolution instead of a 320x240 picture scaled up
  - smooth DejaVu Sans text with drop shadows, and a large gold "VAntAGE" title
  - the tabs (Ready to play, All supported, Roadmap) drawn as rounded buttons
- **Game list**:
  - eases smoothly from one game to the next
  - the selected game is shown larger on a blue highlight bar with a gold edge
  - the other entries fade out towards the top and bottom
- **Details panel**: a sharp, framed preview of the game's screenshot, then its title, ROM set and clone parent, number of Z80 CPUs, original monitor rotation, a coloured status badge (VERIFIED, UNTESTED, ROMS MISSING or ROADMAP) and any per-game options you have set.
- **Background**: a soft, blurred and darkened screenshot of the selected game fills the screen and cross-fades as you move through the list.
- **Portrait layout**: with *Monitor rotation* at 90 or 270, the preview and details stack above the list.
- **Menus**: the game-options and system menus are panels over the dimmed main screen.

**Added**

- **Screenshots from your own ROMs**: when a game stays selected without a screenshot, the menu runs the emulator invisibly in the background (`-headless`, low priority) for 1,500 frames. It keeps the most colourful of six captured frames as `snaps/<game>.ppm`. No game images are shipped with the package.
- **F12 screenshots**: one taken in a game (`snapshot/<game>.pcx`) is used in preference; clones use their parent's screenshot.
- **System menu**: *Make screenshots automatically* (on by default), plus *Make screenshots for all games*, which becomes *Stop making screenshots* while it runs.
- **Game options**: *Make a new screenshot*.
- **`fe.cfg` settings**: `autosnaps`, `font` and `fontregular`.
- **Installer**: installs `libsdl2-ttf-2.0-0` and `fonts-dejavu-core` and creates the `snaps` folder. If SDL2\_ttf is missing, the menu falls back to VAntAGE's 8x8 font, so it still runs.
- **Release name**: VAntAGE 1.13p1r8.

**Kept**

- All controls, tabs, per-game options, start-at-boot, the r7 gamepad fix, and the `fe.cfg` file from earlier releases.

**Tested**

- Screenshots were made automatically for all 79 games with ROMs.
- Checked in the landscape layout at 1280x720, the portrait layout at 720x1280, and with the 8x8 fallback font.
- The ARMv6 build of the menu was checked under emulation.

## 1.13p1r9 – Faster screenshots, and downloads from the Arcade Database

r9 makes the menu's screenshots much quicker to get. It can now download them from the Arcade Database (adb.arcadeitalia.net, by motoschifo), and screenshots made from your own ROMs are produced faster. Emulation is unchanged: all 79 games still give the same frames on ARM as on the x86 reference.

**Added**

- **Screenshot downloads** from the Arcade Database:
  - Each game takes about a second, against several seconds or more to make one on a Pi Zero.
  - The menu uses `curl` and asks for one game at a time, as the site requests.
  - It downloads the in-game picture, or the title screen if there is no in-game picture.
  - If a clone isn't listed, the menu tries its parent.
  - Pictures are saved as `snaps/<game>.png`.
  - Games the database doesn't have are noted in `snaps/notonline.txt` and not asked for again.
  - If there is no connection, or no curl, the menu says so once and stops trying for that session.
  - The credit to the Arcade Database is shown under the System menu.
- **PNG screenshots:** the menu now shows `.png` pictures in `snaps/`, whether downloaded or your own, using a built-in decoder. JPEG pictures, and the rare interlaced PNG, need SDL2\_image (`libsdl2-image-2.0-0`), which is loaded only if present.
- **System menu:**
  - *Auto screenshots* has four settings: *download, else make* (the default), *download*, *make from the game* and *off*.
  - New item: *Download screenshots for all games*.
  - The menu panel now widens to fit long items.
- **Game options:** *Download screenshot (Arcade Database)*. The existing item is renamed *Make a new screenshot from the game*.
- **Emulator:** a new `-snapshot <file>` switch plays the game headless, scores the frames in memory and writes only the most colourful one.

**Changed**

- **Making screenshots from your ROMs** is faster:
  - The emulator scores the frames itself, so the six full-size frames r8 wrote to the SD card and read back are no longer needed.
  - It runs 1,200 frames (about 20 seconds of game time) instead of 1,500.
  - On multi-core Pis (Zero 2 W, 3, 4, 5), up to three games are made at once. `VANTAGE_FE_JOBS` overrides this.
  - On a single-core Pi Zero each game takes about 20% less time. On a Zero 2 W the whole list is made about three times faster.
- **Which picture is shown**, best first:
  1. Your F12 screenshot.
  2. A downloaded picture, or your own in `snaps/`.
  3. A picture made from your ROMs.
- **When the menu starts,** with the default setting, it quietly downloads pictures for games that don't have one yet. While a game is being played, the download pauses and then picks up where it left off.
- **Progress** ("Downloading screenshots 12 of 90") and short status messages appear under the tabs, and the screen now refreshes as each one completes.
- **fe.cfg:** `autosnaps` is replaced by `snapmode` (0 off, 1 make, 2 download, 3 download, else make). An r8 setting of `autosnaps=1` becomes 3.
- **Installer:** adds `curl`, and `libsdl2-image-2.0-0` if available.
- **Release name:** VAntAGE 1.13p1r9.

**Tried and left out**

- Skipping the drawing of frames that aren't candidates for the screenshot was only about 5% faster. It also changed the picture in five games (Levers, Mr. Do!, Pooyan, Uniwars, Yankee Doodle), so every frame is still drawn.

**Tested**

- The ARM build was compared with the x86 reference over 2,400 frames of scripted play: all 79 games are identical.
- The download flow was tested end to end with a stand-in for the Arcade Database. This covered the parent fallback, games not found, no connection, a missing curl, pausing while a game runs, and one request at a time (no overlaps). The live site can't be reached from the build machine, so it hasn't been tested directly. Its answer format and picture URLs were checked against the real service.
- The PNG decoder matched a reference decoder exactly on RGB, RGBA, grey, grey+alpha, 1-bit, 4-bit and 8-bit palette, and 16-bit files. It also survived 2,100 corrupted files under AddressSanitizer.
- `-snapshot` was checked on ARM under emulation, and the ARMv6 menu displayed downloaded PNGs.

## 1.13p1r10 – Sound quality

r10 answers the report that the sound was poor in most games, especially Mr. Do!, Galaxian and Frogger ("scratchy, and not the correct sounds"). Recordings of r9's output showed several separate causes. Each was fixed, along with some bugs in the original VAntAGE sound code. The picture and game play are unchanged: all 79 games still give identical frames.

**Fixed (in the port's mixer)**

- **Rough rate conversion.** When a sound's rate didn't match the mixer's, the mixer repeated or dropped whole samples. This affects samples played at a set pitch (Galaxian's background hum), Namco wavetables (Pac-Man, Galaga), and the sound streams during their small speed corrections. It added harsh noise across the whole spectrum. Each mixer sample is now the average of the source over the time it covers, the way a DAC's stepped output is heard.
- **ALSA's converter.** Sound was sent to the device at 22050 Hz, so on the Pi ALSA converted it to the HDMI rate with plain linear interpolation. The device is now opened at 48 kHz (setting `audiorate`), and the port converts with a 32-tap windowed-sinc filter.
- **Wavering pitch.** The speed correction that keeps sound in step with the picture reacted to timing jitter in every frame, swinging the pitch by a percent or more. The buffer level is now smoothed, so corrections glide. The stream buffer was doubled (4 to 8 frames) to give it room; the delay is still 2 frames.
- **Harsh clipping and DC offset.** Most sound chips output only positive values. There is now DC blocking (like the cabinet's AC-coupled amplifier) and a soft limiter. The output level was raised (gain 0.5 to 0.7) to make up for the removed offset.

**Fixed (in the original VAntAGE sound code)**

- **7- and 8-bit sound chips.** The SN76496, AY-3-8910 and YM2203 cores and the Galaxian tone generator were cut down to 8-bit samples. In practice the SN76496 used 7 bits and the YM2203 FM only 6, so quiet notes were grainy. All four now deliver 16-bit samples to 16-bit stream voices.
- **Galaxian/Moon Cresta tone.** The four-step waveform (-63, -12, 12, 63) was kept in unsigned bytes and had its top bit flipped on output. What played was 65, 116, -116, -65: a different, harsher shape with a large jump. It is now signed, as in MAME.
- **AY-3-8910 volume curve.** VAntAGE flattened MAME's 3 dB per volume step to about 2.3 dB, probably so the quiet steps survived 8-bit output. At 16 bits the real curve fits, so envelopes and fades now sound as on the hardware.
- **Konami RC filters** (Frogger, Scramble, Super Cobra, Amidar and their relatives). The sound CPU switches a low-pass filter on each AY channel by writing to an address range. VAntAGE declared the handler (`scramfiltw`) but never wrote it. Frogger's filter writes at 0x6000 and the others' at 0x9000 are now emulated as in MAME (R1 = 1 kΩ, R2 = 5.1 kΩ, 0.047/0.22 µF).
- **YM2203** (1943, 1943 Kai, Gunsmoke):
  - Mid-frame updates were written to the start of the buffer instead of where the frame had reached, losing part of the FM sound every frame.
  - The FM channels were sent on streams 0 and 1, overwriting the first chip's AY channels A and B. They now have streams of their own.
- **Zaxxon** (found with AddressSanitizer while testing): the background drawing read up to about 9 KB past the end of a buffer near the end of a level. The buffers now have a zeroed margin. The picture is unchanged.

**Added**

- **`soundfilter`** (default 1): a gentle 7.5 kHz low-pass, like an arcade cabinet's amplifier and speaker. Set 0 for the brightest sound.
- **`audiorate`** (default 48000): the rate the sound device is opened at. `VANTAGE_AUDIO_RATE` overrides it for one run.
- A startup line: `Audio: 48000 Hz device, sound made at 22050 Hz, cabinet filter on`.
- **Release name:** VAntAGE 1.13p1r10.

**Cost**

- The mixer uses roughly 1–2% of a Pi Zero's CPU, against about 0.3% for r9. The resampling filter uses 16-bit fixed point, which the Pi Zero's ARM11 multiplies in a single cycle.

**Tested**

- **Frames:** all 79 games are identical on ARM and x86 over 2,400 frames of scripted play.
- **Recordings:** Galaxian, Mr. Do!, Frogger, Pac-Man, 1942, 1943, Gunsmoke, Scramble, Donkey Kong, Lady Bug, Phoenix and Pooyan were recorded before and after. Noise above 9 kHz fell by 5 to 25 times (for example 0.52% to 0.04% of the energy in Mr. Do!), and the DC offset is gone. Frogger is now a clean square wave.
- **Buffer:** the level holds near its target without the frequent resyncs an early r10 build showed.
- **Memory safety:** all games were run with sound under AddressSanitizer. The only problem found was Zaxxon's over-read, now fixed.
- **Not tested:** the result has not been heard on a Pi. Frogger "not the correct sounds" may also involve details that can't be checked without the real board.

## 1.13p1r11 – Screenshot downloads: curl error 23

r11 fixes the report that downloading screenshots failed with "No connection to the Arcade Database (curl error 23)". Error 23 means curl reached the site but couldn't save the file. The likely cause was a `snaps/dl` (or `snaps/tmp`) folder owned by root, left behind when the menu or an older installer ran under `sudo`. The menu runs as the normal user, and the installer only fixed ownership of `/opt/vantage` itself, not the folders inside it. Emulation and sound are unchanged.

**Fixed**

- **Working folders:** the menu checks that `snaps/dl` and `snaps/tmp` can be written. If not, it uses a private folder in `/tmp` and copies the finished picture into `snaps/`, so downloads and made screenshots still work.
- **Clear messages:**
  - If `snaps` itself can't be written, the menu says so and gives the fix: `sudo chown -R <user>: /opt/vantage`.
  - Curl error 23 is now reported as a save problem (folder not writable, or the SD card is full) instead of "No connection".
  - Problems appear in red on their own full-width line above the footer for 20 seconds, so the whole message fits.
- **Installer:** `./install.sh` now gives the user ownership of everything under `/opt/vantage` (`chown -R`).

**Changed**

- **Release name:** VAntAGE 1.13p1r11.

**Tested**

- **Reproduced the failure:** a normal user ran the menu with `snaps/dl` owned by root. The old menu showed exactly the reported "curl error 23". The r11 menu (x86, and ARM under emulation) saved all the pictures.
- **Unwritable `snaps`:** with `snaps` itself owned by root, the menu showed the fix-it message.
- **Frames:** all 79 games are still identical on ARM and x86.

## 1.13p1r12 – Downloads replace made screenshots

r12 answers two questions: why `vantage.cfg` points screenshots at `snapshot` when the pictures are in `snaps`, and why scraping from the Arcade Database seemed not to work. Emulation and sound are unchanged.

**Fixed**

- **Downloads skipped games that already had a made screenshot.** The menu downloaded only for games with no picture of their own, and a `.ppm` made from the ROMs counted as one. Anyone who had made screenshots in r8 or r9 (here, all 79 games) got no downloads at all. The `.ppm` format itself wasn't the problem; any made picture blocked the download. Now:
  - Only an F12 screenshot, or a `.png`/`.jpg` already in `snaps/`, stops a download.
  - A downloaded picture replaces the made one, and the `.ppm` is deleted.
  - This applies to *Download screenshots for all games*, the quiet download when the menu starts, and the download when a game stays selected.

**Changed**

- **`snap=` in `vantage.cfg`** is VAntAGE's original setting for F12 screenshots taken in a game (`.pcx`). It was never the menu's folder. Its description in `vantage.cfg` now says so, and that the menu keeps its pictures in `snaps/`.
- **F12 folder:** the menu now reads `snap=`, so F12 screenshots are found even if that setting is changed. Before, the menu only looked in `snapshot/`.
- **Release name:** VAntAGE 1.13p1r12.

**Tested**

- **Reproduced:** a folder where all 79 games had a made `.ppm`. The r11 menu sent no requests at all. The r12 menu (x86, and ARM under emulation) downloaded 82 pictures, left no `.ppm` behind, and noted the 8 games the stand-in database lacked.
- **Frames:** all 79 games are still identical on ARM and x86.

## 1.13p1r13 – Screenshots from libretro-thumbnails

r13 answers the report that the scraper still didn't replace the existing screenshots, with the suggestion to try another online source. The Arcade Database could never be reached from the build machine, so r9 to r12 were only tested against a stand-in. Its media folder also refuses automated fetches, so its picture responses could not be checked. r13 adds a source that could be tested live, keeps the Arcade Database as a fallback, and logs every request. Emulation and sound are unchanged.

**Added**

- **libretro-thumbnails as the main source.** `github.com/libretro-thumbnails/MAME` has free PNG in-game snaps and title screens, with no account or key needed.
  - Its files are named after MAME's full game titles, so a new file, `vantage-snaps.txt`, gives each romset's file names.
  - The names were matched from MAME game lists (libretro-database DATs from MAME 2000 to 2017), falling back to the parent romset.
  - 88 of the 90 games have a picture. Only Catacomb and Lucky Today don't.
  - `gen_snapnames.py` (in the source) remakes the file.
- **Order of attempts for each game:**
  1. libretro in-game snap.
  2. libretro title screen.
  3. Arcade Database, by the game's own name.
  4. Arcade Database, by its parent's name.
- **`snaps/download.log`:** every request, with the HTTP code, content type, size, final address and curl's exit code, plus where each picture was saved. If downloads fail on a Pi, this shows why.
- **More picture formats:** a download may be PNG, JPEG, GIF, WebP or BMP. r12 accepted only PNG and JPEG and threw anything else away as "not found". The menu also shows such files when put in `snaps/` by hand (formats other than PNG need SDL2\_image).

**Fixed**

- **Stale "not online" lists.** Games recorded as not found by earlier releases stayed skipped for good. r13 ignores `snaps/notonline.txt` and keeps its own list. *Download screenshots for all games* now always retries every game.
- **Being polite:** a quarter-second pause between requests. GitHub answered one burst with "429 Too Many Requests".
- **Network failures:** if GitHub can't be reached, the menu tries the Arcade Database before giving up, and the message points to the log.

**Changed**

- A new download also removes an older one in another format, as well as the made `.ppm`.
- Game options: *Download screenshot* (it no longer names one site).
- The System menu credits both sources.
- **Release name:** VAntAGE 1.13p1r13.

**Tested**

- **Live downloads:** the real menu with real curl, against the live GitHub, in a folder where all 79 games had a made `.ppm` and an old `notonline.txt` listed Galaxian, Mr. Do! and Frogger. It downloaded 88 pictures, replaced every `.ppm`, and ignored the old list.
  - The x86 build took 48 seconds.
  - The ARMv6 build, under emulation, took 34 seconds, with no rate-limit errors.
  - The pictures were checked by eye (Frogger, Mr. Do!, Galaxian, Pac-Man, Galaga, 1943, Zaxxon, Donkey Kong, Scramble, Pengo, Lady Bug, Phoenix).
- **Per game:** *Download screenshot* fetched 1943 Kai, whose title contains a colon.
- **Frames:** all 79 games are still identical on ARM and x86.
- **Not tested live:** the Arcade Database fallback is still blocked from the build machine.

## 1.13p1r14 – Scanline strength and a screensaver

r14 answers the requests for MAME-style scanline levels (the scanlines were too strong) and for a screensaver on the main menu. Emulation and sound are unchanged.

**Added**

- **Scanline strength (`scanlevel`, percent, default 25).**
  - Game options: *Scanlines* cycles default → off → 25% → 50% → 75% → 100% (black gaps between lines).
  - System menu: *Scanlines, all games* (as vantage.cfg, off, 25–100%). A game's own choice overrides it.
  - The menu passes `-scanlines -scanlevel N` or `-noscanlines` when starting a game, which is not saved to `vantage.cfg`.
- **Screensaver** (System menu):
  - *Screensaver*: off, or after 1, 2, 5, 10 (default), 15, 30 or 60 idle minutes on the main screen.
  - *Screensaver style*: a slideshow of the games' screenshots, the menu dimmed, or a blank screen.
  - The slideshow shows a sharp screenshot over its own blurred copy, with the game's title. It moves to a new game every 8 seconds with a 1-second cross-fade, shifting slightly each time against burn-in, and only redraws during fades.
  - Downloads and screenshot making carry on underneath. Any key or button wakes the menu, and that press does nothing else.
  - New `fe.cfg` keys: `scanlines=`, `saver=`, `saverstyle=`.

**Fixed**

- **Uneven, heavy scanlines.** r13 darkened every other row of a texture with twice the game's line count by a fixed 44%, then stretched it to the screen. At 720p the stretch isn't a whole number, so the dark bands alternated between thin and thick. The overlay is now made at the picture's real height on screen: each screen row is darkened by how close it lies to the gap between two game lines, averaged over the row and scaled by `scanlevel`, so every line looks the same at any size. The software path (no GPU) darkens by `scanlevel` too, instead of a fixed half.
- **Long menus fit the screen.** With 12 items, the System menu now tightens its rows, and uses a smaller font if it still doesn't fit.

**Changed**

- System menu order: rotation, pixel-perfect, scanlines (all games), screensaver, screensaver style, auto screenshots, download, make, exit, reboot, shut down.
- Old per-game "scanlines on" (value 1) still works, at the `scanlevel` strength.
- **Release name:** VAntAGE 1.13p1r14.

**Tested**

- **Scanline overlay:** checked on a 720p Donkey Kong frame at r13's setting and at 25/50/75/100% (brightness kept: 79% in r13; 89, 78, 66 and 55%). The new lines are even.
- **Software path:** ran at every level.
- **Launch arguments:** checked with a stand-in emulator. A game set to 50% got `-scanlines -scanlevel 50`, and one set to off got `-noscanlines`. `vantage.cfg` stays unchanged after a `-scanlevel 100` run.
- **Screensaver:** slideshow, dim and blank captured at 1280x720. The System menu was checked at 1280x720 and 1024x768.
- **Frames:** all 79 games are still identical on ARM and x86.
- **Not tested:** the GPU scanline overlay could not be drawn on the build machine (no GPU). Its maths was checked offline.

## 1.13p1r15 – High scores kept, Ready to play tidied

r15 answers two requests: save each game's high scores so they survive a reboot, and list untested games only under All supported. Emulation is unchanged.

**Added**

- **High score saving** (`hiscore.c`, setting `hiscore`, default yes). It uses `hiscore.dat` from MAME (`plugins/hiscore`, maintained by Leezer and contributors), trimmed to VAntAGE's games by `gen_hiscore.py`.
  - **How it works:**
    1. Once the game has written its default table (its check bytes match), the emulator copies `hi/<game>.hi` over it, only where bytes differ.
    2. Every two seconds it looks at the table. When the table has changed, it saves, at most every 15 seconds, and always when the game ends.
  - **Power-cut safe:** the file is written to a temporary name, flushed (`fsync`) and renamed.
  - **MAME format:** `.hi` files can be exchanged with MAME.
  - **Clones** without an entry use their parent's: Pengo, Ms. Pac-Man Plus, the Japanese Donkey Kong sets and Space Chaser.
  - **Overrides:** The End, Earth Invasion and Zig Zag use MAME 2003-Plus's entries, because the current ones never match on VAntAGE's versions or don't exist.
  - **Board-specific memory:** values are read and written through each board's memory handlers. On the Pac-Man boards, video and colour RAM are read from the driver's own buffers, because the CPU's banked memory doesn't hold them.
  - **Off in headless runs,** so screenshot making and the checks are unaffected.
- **Game options:** *Reset high scores* deletes the game's saved table.
- **Installer:** copies `hiscore.dat` and creates the `hi` folder.

**Changed**

- **Ready to play** now lists only games that have ROMs and are verified on the Pi port. The 11 untested games, whose ROM sets weren't available for testing, appear only under All supported.
- **Release name:** VAntAGE 1.13p1r15.

**Tested**

- **Every game with ROMs:** each was run once to find and save its table, then again loading it.
  - 77 games saved and reloaded with frames identical to the reference, so loading disturbs nothing.
  - Crush Roller differs only because its attract demo sets a high score of 3,000, which is then correctly restored.
  - The Glob's entry never matches, so it has no saved scores.
- **Restoring a score:** Galaga's saved top score was edited to 999999. The next session showed HIGH SCORE 999999 on x86 and on ARM.
- **Tabs:** with a dummy ROM for an untested game, Ready to play showed 79 games and All supported 90.
- **Frames:** all 79 games are still identical on ARM and x86.
- **Not tested:** the 7 untested games with entries (no ROMs available), and saving during real play on a Pi.

## 1.13p1r16 – Joystick configuration, port credit

r16 answers two requests: credit the port's author in the README, and let users assign joystick buttons globally from the menu. Before, the System menu was fixed to button 11, which many pads don't have. Emulation is unchanged.

**Added**

- **System > Configure joystick**, in the manner of EmulationStation.
  - **Steps:** press the button for each function in turn:
    - BUTTON 1 (fire · play/select)
    - BUTTON 2 (jump · options/back)
    - BUTTON 3
    - START (1P start · next tab)
    - COIN (insert coin · previous tab)
    - EXIT / MENU (leave the game · System menu)
    - PAUSE
    - VANTAGE MENU (the in-game Tab menu)
  - **Controls on this screen:** hold any button for 2 seconds to skip a function. Backspace goes back a step, and Esc on the keyboard leaves without saving. A button already used is refused with a message, and the pad's name is shown.
  - **Saved in `joystick.cfg`** as SDL button numbers, so any button works, not only the first ten. The file is written to a temporary name, then renamed.
- **Global use:**
  - **Menu:** maps the buttons from the file. Unassigned buttons do nothing; before, any unknown button meant "play".
  - **Emulator** (`control.c`): reads the same file for every game. Stick 1 plays player 1 and stick 2 player 2 (buttons, start and coin); EXIT, PAUSE and the Tab menu work from either stick. BUTTON 1 also selects in VAntAGE's Tab menu.
  - **Exceptions:** a game with its own setup from VAntAGE's Tab menu (`keys/<game>.joy`) keeps the original model.
  - **No file:** the previous fixed layout applies, unchanged.
- **README:** credit for the Raspberry Pi port to TomServo (tomservo.mst3k@gmail.com), and a section on configuring the joystick.

**Changed**

- System menu: *Configure joystick* is the second item. The controls table now names the EXIT button for the System menu.
- **Release name:** VAntAGE 1.13p1r16.

**Tested**

- **Setup screen:** driven with synthetic button presses on x86 and ARM. `0,1,2,9,8,0,h,11,h` saved button1=0, button2=1, button3=2, start=9, coin=8, exit=-1 (skipped), pause=11 and vmenu=-1; the repeated 0 was refused.
- **In a game:** with a virtual SDL joystick, coin and start on buttons 13 and 12 started Frogger, while unassigned buttons did nothing. EXIT on button 14 left Galaga.
- **Frames:** all 79 games are still identical on ARM and x86.
- **Not tested:** a physical joystick, which couldn't be used on the build machine.

## 1.13p1r17 – D-pad control in maze games

r17 answers the report that a d-pad felt sluggish in Pac-Man and Ms. Pac-Man. With Pac-Man going right, a quick change to up was ignored and Pac-Man kept going right. Emulation is otherwise unchanged.

**Cause**

- These games were built for a 4-way arcade stick, which can never report two directions at once. A d-pad (or keyboard, or 8-way stick) passes through a diagonal when the direction changes. Rolling from right to up gives right+up for a moment. Pac-Man's code doesn't turn on a diagonal (the test below showed Pac-Man stuck against a wall going right), and a quick tap that is let go before the junction is lost.
- VAntAGE only had an opposite-direction filter (`mutex`, in four games), which doesn't resolve diagonals.

**Added**

All in `key.c`, on a filtered copy of the key states, so the keyboard and joystick code keep their own.

- **4-way joystick emulation (`fourway`, default yes)**, as in MAME: when more than one direction is held, only the most recently pressed counts.
- **Turn assist (`turnassist`, frames, default 8, about 0.13 s):** a direction is kept briefly after it is let go, unless a newer one is pressed, so a quick tap just before a junction still turns. Set 0 for the arcade's exact behaviour.
- **Which games:** 33 games built for a 4-way stick (from MAME's input definitions): Pac-Man, PuckMan, Ms. Pac-Man (and Plus), Pac-Man Plus, Pac-Man (Hearts), Hangly-Man, Piranha, Pac-Man Bootleg, Crush Roller, Eyes, Mr. TNT, The Glob, Jr. Pac-Man, Eggor, Naughty Mouse, Van-Van Car, Donkey Kong and Donkey Kong Jr. (both sets each), Mr. Do!, Lady Bug, Pengo, Amidar (both), Turtles, 600, Frogger, Anteater, Checkman, Zig Zag and Jump Shot. Other games are unaffected.

**Changed**

- **Release name:** VAntAGE 1.13p1r17.

**Tested**

- **The reported problem:** in Pac-Man, holding right and then adding up (a d-pad roll).
  - Old behaviour: Pac-Man stayed against the wall on the right and never turned.
  - New: it turned up the corridor and kept eating dots (score 140 → 360).
- **Filter alone:** with `turnassist=0`, all 79 games are identical to the reference frames, so nothing changes unless two directions overlap.
- **Turn assist:** with the default, only the 4-way games that move in the test script change (22 games); the other 57 are identical.
- **ARM:** the ARM build matches x86 exactly with the new defaults, in all 79 games.
- **Not tested:** feel on a real d-pad, which couldn't be tried on the build machine.

## 1.13p1r18 – pi-VAntAGE name, build line, original author credited

r18 changes how the port names itself, so it isn't confused with the original DOS VAntAGE, and credits that emulator's creator. Emulation is unchanged.

**Changed**

- **Menu title:** the large name at the top left reads **pi-VAntAGE** instead of VAntAGE. The window title matches.
- **Build information:** moved from beside the title (towards the centre) to the top right, under the Ready to play / All supported / Roadmap tabs. It's in the smallest type, in a muted blue-grey, right-aligned with the tabs: “Build 1.13p1r18 · Raspberry Pi”. On a portrait screen it's centred under the tabs.
- **Progress messages** (“Making screenshots…”, “Downloading screenshots…”) moved to the left, under the title, so they never overlap the build line. The download message no longer names the Arcade Database, since libretro-thumbnails is now tried first.
- **Fit:** with the built-in 8×8 font (used when no TrueType font is installed), the longer title would run into the tabs. The title now drops a size whenever it would reach them.
- **README:** the credits name Brian Lewis (2001) as the creator of VAntAGE, the original DOS emulator, with version 1.13p1 by Greg Kennedy (“Brian Lewis 2001” is the sign-off in VANTAGE.DOC). The README title and introduction use the pi-VAntAGE name.
- **Release name:** VAntAGE 1.13p1r18.

**Tested**

- **Menu screens** captured at 1280×720 landscape and 720×1280 portrait, with the TrueType fonts and with the built-in font: the title, tabs, build line and progress message don't overlap in any of them.
- **Builds:** the PC build, both ARM builds and the package's source all build cleanly. The ARM emulator reports 1.13p1r18 under qemu.

## 1.13p1r19 – pi-VAntAGE in the emulator too

r19 carries the pi-VAntAGE name from the menu into the emulator itself. Emulation is unchanged.

**Changed**

- **Command-line banner** (printed by `vantage -listgames` and when a game is started from a terminal):
  - Was: “V.Ant.A.G.E. - Vertical ANTiquated Arcade Game Emulator - Version …” and “The VAntAGE Team - http://www.mameworld.net/pc2jamma/vantage.html”.
  - Now: “pi-VAntAGE - Vertical ANTiquated Arcade Game Emulator for Raspberry Pi - Version 1.13p1r19” and “Raspberry Pi port of VAntAGE, created by Brian Lewis (2001) - see VANTAGE.DOC”.
- **Emulator window title:** shows “pi-VAntAGE” until the game's name replaces it.
- **`vantage.cfg` header:** written as “pi-VAntAGE 1.13p1r19 - Config File” the next time the file is saved. Only the comment line changes, and existing files still load as before.
- **README:** says where the pi-VAntAGE name appears, and quotes the new banner.
- **Release name:** VAntAGE 1.13p1r19.

**Tested**

- **Banner:** checked on the PC build and on the ARM build under qemu. `vantage.cfg` was unchanged by the runs.
- **Builds:** the PC build, both ARM builds and the package's source all build cleanly. Only text strings changed, so the game frames weren't re-compared.

## 1.13p1r20 – One-line banner

r20 shortens the command-line banner. Emulation is unchanged.

**Changed**

- **Command-line banner:** the credit line added in r19 is removed. The banner is now a single line showing the current build: “pi-VAntAGE - Vertical ANTiquated Arcade Game Emulator for Raspberry Pi - Version 1.13p1r20”. Brian Lewis is still credited in the README.
- **Release name:** VAntAGE 1.13p1r20.

**Tested**

- **Banner:** a single line on the PC build and on the ARM build under qemu.
- **Builds:** all builds and the package's source build cleanly.

## 1.13p1r21 – High score in the game menu

r21 shows the selected game's saved top score in the menu. Emulation is unchanged.

**Added**

- **High score line:** “High score  26,540” in small purple type, centred just above the screenshot (or the empty picture frame), in the same quiet style as the build line. A line is always kept for it, so the picture doesn't jump between games. It appears once a game has a saved table in `hi/<game>.hi`, and is read again whenever the file changes, so it's current when you come back from a game. *Reset high scores* removes it.
- **Decoding table (`frontend/gen_hsfmt.py` → `hsfmt.h`):** the saved file is raw game memory, and every game stores its score its own way. The table records, for each game, which bytes hold the top score and how:
  - **Packed BCD**, either byte order (most games).
  - **One digit per byte**, either order, with the game's blank tiles allowed in front (Donkey Kong, Galaga, 1942, Jump Bug, Zig Zag, Phoenix).
  - **Binary** (Pengo).
  - **Fixed zeros the game prints after the stored value:** ×10 for Frogger, Crush Roller, Gun.Smoke, Pisces, Pengo, Space Invaders Part II and Lunar Rescue; ×100 for Battle of Atlantis and Super Earth Invasion.

**How it was checked**

- **Plant and read back:** for each game, a distinctive score such as 123456 was written into its saved file, the game was started, and the score it displayed was compared. That settled the byte order, the digit style and any fixed zeros. It also found three games that show the score from a different place than expected:
  - **Pengo:** a binary copy.
  - **Phoenix and Zig Zag:** the on-screen digits.
- **Defaults:** every entry decodes the default or attract-mode score that the game showed in testing (73 of 73).
- **Menu screens:** captured in landscape and portrait, with and without a screenshot. The line sits centred above the picture, and 1942's line (40,000) matches the score in its own screenshot.
- **Builds:** all builds and the package's source build cleanly. The table regenerates identically from the shipped `hiscore.dat`.
- **Not shown** (no line in the menu): Levers, Orbitron, Space Phantom, Speed Coin and The End, whose planted scores never appeared on screen, so they couldn't be checked; and The Glob, which doesn't save scores.

**Changed**

- **Release name:** VAntAGE 1.13p1r21.

## 1.13p1r22 – Hide launch screen

r22 keeps the screen black while a game starts and after it ends, like RetroArch's option to hide the run command. Emulation is unchanged.

**Cause**

- When the menu hands the screen to the emulator, and again when the game ends, the Linux text console shows through for a moment. It shows boot messages, a blinking cursor and, when the menu was started from a shell, the emulator's startup lines (banner, video and high score messages).

**Added**

- **System > Hide launch screen** (`hidelaunch` in `fe.cfg`, on by default). While it's on:
  - **Console:** cleared, including its scrollback, with the cursor hidden and the text colour set to black on black, so stray output stays invisible.
  - **Typing:** keys pressed during a game aren't echoed onto the console. They're discarded when the game ends, so they don't pile up at a shell prompt later.
  - **Emulator messages:** when they would land on the screen (menu started from a shell), they go to `vantage-last.log` in the VAntAGE folder, overwritten each game. With autostart they still go to the system journal.
  - **Restored:** the console's settings, cursor and colours come back when the menu exits (Exit to Linux, or a crash). Turning the option off restores them at once.
- **README:** describes the option, and `quiet` in `cmdline.txt` for kernel messages, which the option can't hide.

**Changed**

- **System menu:** *Hide launch screen* is the eighth item, after *Screensaver style*.
- **Release name:** VAntAGE 1.13p1r22.

**Tested**

- **In a pseudo-terminal**, with a stand-in emulator that prints a banner to standard output and to standard error:
  - **On:** no emulator text reached the terminal, and both lines were in `vantage-last.log`. Echo was off while the “game” ran, and keys typed then weren't echoed. When the menu exited, the cursor-on and reset sequences were sent.
  - **Off:** the banner appeared on the terminal as before, and no log was written.
- **System menu:** captured with the new item. All 14 items fit.
- **Builds:** all builds and the package's source build cleanly.
- **Not tested:** on a real Pi console (the build machine has none).

## 1.13p1r23 – Joystick options per game

r23 makes r17's 4-way joystick emulation and turn assist selectable for each game from its options menu (button 2). Until now they could only be set for all games, in `vantage.cfg`. Emulation is unchanged unless a game's options are changed.

**Added**

- **Game options > Joystick:** *default*, *4-way* or *8-way*.
  - *Default* follows `vantage.cfg`, and the menu says what that means for the game: “default (4-way)” for the 33 maze games, “default (8-way)” for the rest.
  - *4-way* now works in any game, not only the 33.
  - *8-way* turns the filter off, as the original VAntAGE.
- **Game options > Turn assist:** *default* (shows the `vantage.cfg` value, e.g. “default (8 frames)”), *off*, or 4, 8, 12, 16 or 24 frames. When the game isn't using 4-way, the item adds “4-way only”, since turn assist acts only then.
- **Saving:** both are saved with the game's other options in `fe.cfg`, as two new fields at the end of its `game` line. Older lines without them read as *default*. The details under the game list mention them when set (“4-way joystick”, “turn assist 12”).
- **Emulator setting `fourwayall`** (default no): 4-way in every game. The menu passes `-fourway -fourwayall` for *4-way*, `-nofourway -nofourwayall` for *8-way*, and `-turnassist N`. Switches given on the command line are never saved, so `vantage.cfg` keeps your global choice.
- **`src/fourway.h`:** the list of 4-way games, now shared by the emulator and the menu.

**Fixed**

- **Menu hang with the built-in font:** with the 8×8 font (no TrueType font installed), the line listing a game's options would loop for ever once any option was set. It was meant to adjust a separator that is now the same in both fonts, and has been removed.

**Changed**

- **Game options:** two items more, after *Speed*. A one-line note at the bottom explains them.
- **Release name:** VAntAGE 1.13p1r23.

**Tested**

- **Pac-Man, holding right and then adding up:**
  - Forced *4-way* gives exactly the default result.
  - *8-way* gives the old stuck-at-the-wall result.
  - Turn assist 0 gives a third, different result.
- **An 8-way game:** forcing 4-way changes 1942 from the moment the second direction is added (frame 1,050). Galaga, which only moves left and right, is unaffected.
- **Defaults:** all 79 games are identical to r17 to r22 with no game options set. `vantage.cfg` was unchanged after every run.
- **ARM:** the ARM build matches x86 in all four cases.
- **Menu:** with a stand-in emulator, 1942 set to *4-way* with turn assist 8 started with `-fourway -fourwayall -turnassist 8`, and `fe.cfg` saved `game 1942 0 -1 -1 -1 100 1 8`. The options screen was captured for 1942 (forced settings) and 600 (“default (4-way)”, “default (8 frames)”).
- **Builds:** all builds and the package's source build cleanly.

## 1.13p1r24 – Turn assist on a 0 to 50 scale

r24 replaces turn assist's “frames”, which meant little to a player, with a 0 to 50 scale. Emulation is unchanged: the default, 20, is exactly the old 8 frames.

**Changed**

- **Scale:** turn assist is now 0 to 50 everywhere: the game options, `turnassist` in `vantage.cfg` and `-turnassist` on the command line.
  - **0:** off, as the arcade.
  - **20:** normal, the default (about an eighth of a second).
  - **50:** most help (about a third of a second).
  - Each 10 adds four frames: frames = value × 2 ÷ 5.
- **Game options:** *Turn assist* steps through *default*, *off*, 10, 20, 30, 40 and 50, shown as plain numbers (“Turn assist: 30”, “default (20)”). The note at the bottom reads “Turn assist 0-50: how long a quick tap still turns.”
- **`vantage.cfg` comment:** now describes the scale.
- **README:** the game options, the d-pad section and the settings table use the scale.
- **Release name:** VAntAGE 1.13p1r24.

**Converted automatically**

- **`vantage.cfg` from r17 to r23**, recognised by the old comment: the value is converted once (8 frames → 20, 12 → 30), and the file is rewritten with the new comment at the end of the next game.
- **Per-game values saved by r23 in `fe.cfg`:** converted the same way when the menu starts (8 → 20, 24 → 50, off stays off). `fe.cfg` then records `assistscale=1`, so nothing is converted twice.

**Tested**

- **Default:** all 79 games are identical to r17 to r23. In the Pac-Man right-then-up test, `-turnassist 20` gives exactly the default result and `-turnassist 0` exactly r23's “off” result, on x86 and ARM.
- **Conversion:** an old-style `vantage.cfg` with `turnassist=12` and the old comment became `turnassist=30` with the new comment after one game, and stayed 30 after a second. In `fe.cfg`, r23 values 8, 24 and 0 became 20, 50 and 0, and the options screen showed “Turn assist: 20”.
- **Builds:** all builds and the package's source build cleanly.

## 1.13p1r25 – SHIFT button, samples and joystick notes

r25 adds a SHIFT (hotkey) button that gives other buttons a second function, as on an I-PAC encoder or in EmulationStation and RetroArch. It also documents samples and the joystick limits in the README, and puts the menu's high score label in capitals. Emulation is unchanged.

**Added**

- **SHIFT button** (`hotkey` in `joystick.cfg`, set in *System > Configure joystick*): hold it and press another button for that button's shifted function.
  - **Shifted functions:** *exit game*, *pause*, *VAntAGE menu*, *insert coin*, *reset game* and *screenshot* (`shift_exit`, `shift_pause`, `shift_vmenu`, `shift_coin`, `shift_reset`, `shift_screenshot`). Each takes any button, including ordinary ones: while SHIFT is held, that button does the shifted function instead.
  - **SHIFT's own function:** usually START. It is sent when SHIFT is let go without a combo, as a short press (6 frames in games), so a tap still starts a game or changes tab.
  - **Other buttons:** buttons with no shifted function work normally while SHIFT is held.
  - **Player 2:** the second stick has the same SHIFT, and its *insert coin* is player 2's coin.
  - **In the menu:** SHIFT + *exit game* opens the System menu, SHIFT + *insert coin* goes to the previous tab, and the in-game-only functions do nothing.
  - **No SHIFT set:** everything works exactly as before.
- **Configure joystick:** after the eight ordinary functions, the screen asks for SHIFT and then the six shifted functions, shown indented as “SHIFT + …”. Hold a button to skip one, as before. Skipping SHIFT skips the shifted functions too.
  - **Allowed:** SHIFT may share a button with an ordinary function (START, usually), and shifted functions may reuse ordinary buttons.
  - **Refused:** two shifted functions on one button, or a shifted function on SHIFT itself.
- **README:**
  - **Samples:** which sample sets are used by which games, how they're laid out, and what happens without them.
  - **SHIFT button.**
  - **How many joysticks and buttons:** two sticks in games (players 1 and 2) and up to four in the menu. Any button number can be assigned. Directions come from each pad's first stick and first d-pad. The original per-game Tab-menu setup is limited to 10 buttons per stick.
- **Test hooks:** `VANTAGE_VJOY` (the emulator presses buttons of a virtual pad) and `VANTAGE_FE_JOYEV` (pad button events for the menu).

**Changed**

- **High score line:** reads “HIGH SCORE  26,540” instead of “High score  26,540”.
- **`joystick.cfg` names:** may contain underscores. Older files load unchanged.
- **Release name:** VAntAGE 1.13p1r25.

**Tested**

- **Emulator, Galaxian with a virtual pad** (START = SHIFT, SHIFT + button 0 = exit, SHIFT + button 1 = coin, and in a second run SHIFT + 2 = screenshot, SHIFT + 3 = reset, SHIFT + 4 = pause):
  - **SHIFT + coin:** gave exactly the same game as the real coin button. Releasing SHIFT afterwards didn't start the game (“PUSH START BUTTON”, credit 1).
  - **SHIFT tapped alone:** started the game.
  - **SHIFT + exit:** left the game at about frame 300.
  - **SHIFT + screenshot:** saved `galaxian.pcx` without changing the game.
  - **SHIFT + reset:** restarted the game from that point.
  - **SHIFT + pause:** froze the picture.
  - **With no SHIFT set:** the buttons behaved as before.
- **Menu:** with synthetic pad events, SHIFT + button 0 opened the System menu, a SHIFT tap went to the next tab, and SHIFT + button 1 went to the previous tab.
- **Setup screen:** driven with synthetic presses, it saved the planned layout, and refused SHIFT itself as a shifted function. The screen with all 15 rows was captured.
- **Defaults:** all 79 games are identical to r17 to r24 (keyboard script, no joystick).
- **Builds:** all builds and the package's source build cleanly.
- **Not tested:**
  - **ARM build:** the SHIFT test couldn't run there, because that test build's SDL has no virtual joysticks (it does have the normal Linux joystick driver). The SHIFT code is plain C shared by both builds.
  - **A real pad.**

## 1.13p1r26 – Games start again; joystick reset

r26 fixes r25's emulator, which wouldn't load at all on older systems, so no game started from the keyboard or the pad. It also adds a way to clear the joystick settings, and makes sure the pad can't be locked out of the menu.

**Fixed**

- **Games wouldn't start (r25):** r25's test hook for the SHIFT tests called two SDL functions, `SDL_JoystickAttachVirtual` and `SDL_JoystickSetVirtualButton`, which SDL added in 2.0.14.
  - **Effect:** on a system with an older SDL, such as Raspberry Pi OS Buster (SDL 2.0.9, which this build targets), the emulator failed to load before it started, with “undefined symbol”. Every game failed, whatever the input.
  - **Why it went unseen:** *Hide launch screen* (r22) sent the error to `vantage-last.log`, so the menu simply came back.
  - **Fix:** the two functions are now looked up at run time, and only when the test hook is used, so the emulator no longer needs them.
- **Failures are now visible:** when the emulator ends with an error, the menu shows a red message. It includes the emulator's last line when that went to `vantage-last.log`, e.g. “The game couldn't start: the emulator didn't load - … undefined symbol: …”. Exit code 127 (couldn't load) and other error codes are told apart.
- **Pad locked out of the menu:** if a setup left BUTTON 1 (or BUTTON 2, START, COIN or EXIT) without a button, the pad had no way to select in the menu, so it couldn't even reach *Configure joystick* again. Now a menu function without a button falls back to the default button for it (0 select, 1 options/back, 9 next tab, 8 previous tab, 10 System menu), if that button isn't used for something else.
- **BUTTON 1 can't be skipped** in *Configure joystick*: holding a button there assigns it, instead of leaving the menu's select button unset.
- **Setup can't hang on a missed release:** a new press replaces a button still counted as held, so a release that never arrived can't stop the setup at “?”.
- **SHIFT can't stick in the menu:** before a press is treated as a SHIFT combo, the menu checks that SHIFT really is held, and it forgets SHIFT after a game. A missed release could otherwise leave the shifted buttons doing their shifted functions.

**Added**

- **System > Reset joystick settings:** back to the default buttons, after a confirmation. The old settings are kept as `joystick.cfg.old`.
- **`Release check (build tooling, not in the package)`:** fails if a new build needs any shared-library symbol the last known-good build didn't. It's run before each release from now on.

**Changed**

- **System menu:** *Reset joystick settings* is the third item.
- **README:** resetting the joystick, BUTTON 1 not skippable, and the failure messages.
- **Release name:** VAntAGE 1.13p1r26.

**Tested**

- **Symbols:**
  - **Emulator:** needs no SDL function newer than 2.0.0. The only new ones since r24 are `SDL_LoadObject` and `SDL_LoadFunction`, both in SDL since 2.0.0.
  - **glibc:** nothing newer than 2.17 in the emulator or 2.7 in the menu, within Buster's 2.28.
  - **Menu:** no new symbols.
- **End to end:** the menu started the real emulator from a keyboard Enter.
- **Failure message:** with a stand-in emulator that prints the r25 loader error and exits with 127, the menu showed “The game couldn't start: the emulator didn't load - ./vantage: symbol lookup error: ./vantage: undefined symbol: SDL\_JoystickAttachVirtual”.
- **SHIFT:** all of r25's SHIFT tests give identical results with the run-time lookup.
- **Defaults:** all 79 games are identical to r17 to r25.
- **Joystick fixes:**
  - **Fallback:** with BUTTON 1 unset, pad button 0 started the selected game. It didn't when button 0 was COIN.
  - **Reset:** *Reset joystick settings* renamed `joystick.cfg` to `joystick.cfg.old`.
  - **BUTTON 1:** holding a button at the BUTTON 1 step assigned it (button 15), and the rest of the setup carried on.
- **Builds:** all builds and the package's source build cleanly.
- **Not tested:** on a Pi running Buster. The symbol check stands in for it.

## 1.13p1r27 – No keyboard needed

r27 makes everything reachable from the pad, for setups with no keyboard attached. START + COIN now leaves a game by default, the joystick setup can be cancelled and stepped back from the pad, and a new screen shows the SHIFT functions and can lock any of them out. Emulation is unchanged.

**Cause**

- **Reported:** START and SELECT on the GamePad Pro didn't leave a game with the default settings.
- **Why:** without `joystick.cfg`, games use the original VAntAGE button layout, where only button 7 exits. In r25 and r26, SHIFT also had to be set up by hand before any combo worked.
- **Keyboard-only steps:** cancelling *Configure joystick* (Esc) and going back a step in it (Backspace).

**Added**

- **SHIFT defaults:** SHIFT is START and SHIFT + COIN exits a game (the System menu, in the menu), like Select + Start in RetroArch.
  - **When they apply:** whenever those two aren't set. That covers files from earlier releases, including r25/r26 files where they were skipped, and holding through those steps in *Configure joystick* (holding at SHIFT picks START, at SHIFT + exit picks COIN).
  - **Unset means default:** `-1` now means “use the default”, so the pad always keeps a way out of a game. Combos are turned off with locks instead.
- **No `joystick.cfg`:** buttons 9 + 8 held together (START and SELECT on many pads) leave a game and open the System menu. A file with no button set at all is treated as no file, so a setup stepped through without pressing anything can't leave the pad dead.
- **Configure joystick without a keyboard:**
  - **Back a step:** press any two buttons together.
  - **Leave without changing anything:** hold any two buttons together for 2 s.
  - The bottom line says so, and turns yellow while two buttons are held.
- **System > SHIFT functions:** lists the SHIFT button and each combo with its buttons, e.g. “SHIFT + COIN = exit game: on”.
  - **Locking:** select a combo to lock it out or unlock it. *Lock all except exit* and *Unlock all* are shortcuts.
  - **Effect:** a locked combo does nothing, in the menu or in games.
  - **Saved:** in `joystick.cfg` as `lock_exit=1` and so on.
  - **Safety:** SHIFT + exit can't be locked while it's the pad's only way out of a game (no EXIT button set).
- **Save warning:** *Configure joystick* warns when a setup leaves no pad way out of a game.
- **README:** *Playing without a keyboard*, a table of the pad controls for everything. The SHIFT and setup sections are updated.

**Changed**

- **System menu:** *SHIFT functions* is the fourth item.
- **Reset joystick settings:** the message now mentions START + COIN.
- **Release name:** VAntAGE 1.13p1r27.

**Tested**

- **Emulator, Galaxian with a virtual pad:**
  - **No `joystick.cfg`:** buttons 9 + 8 left the game, and button 9 alone didn't.
  - **r25/r26-style file with SHIFT unset:** START + COIN left the game.
  - **File with every button -1:** buttons 9 + 8 left the game.
  - **Exit locked with an EXIT button (7) set:** START + COIN no longer exited, and button 7 did.
  - **Older file with no SHIFT lines:** START + COIN exited, and not when locked.
- **Menu:**
  - **System menu:** START + COIN opened it with no file, with an older file and with SHIFT unset.
  - **All buttons unset:** button 0 still started a game.
- **Configure joystick:**
  - **Cancel:** two buttons held left `joystick.cfg` unchanged.
  - **Back:** two buttons pressed went back, so BUTTON 2 could be set again (to 5).
  - **Holds:** holding at SHIFT and SHIFT + exit saved START (9) and COIN (8).
- **SHIFT functions screen:** with no EXIT button, locking exit was refused. *Lock all except exit* saved `lock_exit=0` and the others 1. The screen was captured.
- **Symbols:** nothing new since r26, and nothing newer than SDL 2.0.0 or glibc 2.17.
- **Defaults:** all 79 games are identical to r17 to r26.
- **Builds:** all builds and the package's source build cleanly.
- **Not tested:** a GamePad Pro. Which numbers its START and SELECT send isn't confirmed here. *Configure joystick* shows them as you press.

## 1.13p1r28 – Pixel-perfect scaling explained

r28 explains *Pixel-perfect scaling* in the README and in the menu. Nothing else changes.

**Cause**

- **Reported:** after updating to r27, games showed in a small picture, “like a postage stamp”, and turning *Pixel-perfect scaling* off restored full screen.
- **Not a scaling change:** the video code is identical in r26 and r27.
- **Likely cause:** r26 and r27 each added an item near the top of the System menu, moving *Pixel-perfect scaling* two places down. A press on its old place probably switched it on.
- **Why it got so small:** with it on, the picture's height is enlarged only by a whole number. A 256-line vertical game on a 480-line screen fits only at 1× (53% of the height). At 720p it's 2× (71%).

**Changed**

- **Menu label:** reads “Pixel-perfect scaling: off (fill the screen)” or “on (whole sizes, can be small)”.
- **README:** a *Pixel-perfect scaling* section.
  - **What it does:** off fills the screen at the arcade monitor's shape, with a non-whole enlargement. On uses whole-number heights only, crisp and even but possibly much smaller, and only the height is exact.
  - **Which to use:** off on almost every screen. On only for screens whose height is a large multiple of the game's lines (1080p, 4K).
  - **How big:** a table of the picture height with it on, for 480, 576, 720, 768, 1080 and 2160-line screens and for 256 and 224-line games.
- **Settings table:** the `pixelperfect` description says the same.
- **Menu positions:** from r28 on, existing System menu items keep their places. New items go at the end of their group, so a remembered position stays right.
- **Release name:** VAntAGE 1.13p1r28.

**Tested**

- **System menu:** captured with the longer label, which fits.
- **Symbols:** no new dynamic symbols since r26.
- **Builds:** all builds and the package's source build cleanly. Only the menu text and the release name changed.

## 1.13p1r29 – New logo

r29 makes the “pi-VAntAGE” logo smaller and quieter, on an oval badge that shows your games' screenshots. The style is original, in the spirit of classic arcade badges. Emulation is unchanged.

**Changed**

- **Logo:** the name is about half its old height, in a softer gold with a shadow, centred on an oval badge (2.6 : 1) with a thin gold rim. Three tapered speed stripes trail to the right: gold, amber and red, each shorter and fading out.
- **Badge picture:** a crop of a game's screenshot, taken from a little above the middle where most playfields are. It's faded to transparent at the oval's edge, darkened towards the rim and dimmed overall, so the name stays readable.
  - **Cycling:** every 7 seconds the next game with a screenshot (in a shuffled order) cross-fades in over a second.
  - **Before any screenshots exist:** a plain dark-blue badge.
- **Fit:** the badge sits in the same header space, so the list, tabs and build line don't move. The name uses the largest size that fits inside the oval.
  - **Built-in 8×8 font:** the whole badge shrinks if it would reach the tabs.
  - **Portrait:** it sits above the tabs.
- **How it's made:** each screenshot's oval is built once on the CPU when the screenshot is loaded (208×80, with alpha), and drawn scaled. No special blend modes are needed, which matters for the older SDL on a Pi. The menu only redraws during the one-second fades.
- **README:** describes the logo.
- **Release name:** VAntAGE 1.13p1r29.

**Tested**

- **Menu screens:** captured with six screenshots present.
  - **Badge:** the picture kept its shape and the name fit inside.
  - **Cycling:** over about 9 seconds the badge changed from Pac-Man to Donkey Kong.
- **Also captured:** the blank badge (no screenshots), the portrait layout, and the built-in 8×8 font beside the tabs. All fit.
- **Symbols:** no new dynamic symbols since r26, and glibc 2.17 / 2.7 at most.
- **Builds:** all builds and the package's source build cleanly.

## 1.13p1r30 – Bigger logo, quicker badge

r30 enlarges r29's logo badge and speeds up its screenshots. Emulation is unchanged.

**Changed**

- **Logo badge:** 40% larger, with the name one size bigger to match. It still uses the largest font that fits inside the oval.
- **Badge screenshots:** change 50% faster, every 4.7 s instead of 7 s, with a cross-fade of about 0.7 s instead of 1 s.
- **Layout:**
  - **Landscape:** the larger badge still fits within the header's height, so the list doesn't move. The “Making/Downloading screenshots…” line moved from under the logo to the right, under the build line, so it doesn't overlap the badge.
  - **Portrait:** the tabs and build line move down to make room.
  - **Built-in 8×8 font:** the badge still shrinks if it would reach the tabs.
- **README:** the badge timing.
- **Release name:** VAntAGE 1.13p1r30.

**Tested**

- **Landscape:** captured with screenshots present. In about 7.5 s the badge showed two different games. “Making a screenshot…” appeared on the right, under the build line.
- **Also captured:** portrait, and the built-in 8×8 font. Nothing overlaps.
- **Symbols:** no new dynamic symbols since r26.
- **Builds:** all builds and the package's source build cleanly.

## 1.13p1r31 – Controls in the details; logo after a game

r31 shows each game's players, joystick and buttons under the screenshot, in place of the monitor rotation. It also fixes the logo badge pausing for a long time after a game. Emulation is unchanged, apart from five more games defaulting to 4-way.

**Added**

- **Controls in the details:** under the title and ROM set (which now also gives the CPU count), two lines:
  - **Players and joystick:** e.g. “1-2 players at once - 8-way joystick” (1943) or “1-2 players, alternating - 4-way joystick” (Donkey Kong). The joystick can also be left/right, up/down or two 8-way sticks.
  - **Buttons:** what each button does, as printed on the original control panel, in soft gold, e.g. “Button 1: Fire · Button 2: Special” (1943), “Button 1: Laser · Button 2: Bombs” (Scramble), or “No buttons - joystick only” (Pac-Man, Frogger).
- **Source:** the controls.dat project (SirPoonga and contributors, version 0.141.1), as converted to JSON by yo1dog/controls-dat-json. It covers 68 of the 90 games.
  - **Alternative names:** Pac-Man and its clones appear under “puckman”, and Super Earth Invasion under Space Invaders.
  - **1943 Kai:** its entry only names the buttons “A” and “B”, so it uses 1943's names.
  - **The other 22 games:** the menu shows what VAntAGE's input tables give: 1-2 players (any player 2 input), the joystick (the 4-way list, else the directions wired), and the number of buttons, unnamed.
  - `frontend/gen_controls.py` builds the table (`ctlinfo.h`).
- **4-way list:** Armored Car, Devil Fish, Mr. Do's Castle, Tazz-Mania and Yankee DO! join it (38 games), since controls.dat lists them as 4-way. Yankee DO! is a Mr. Do! clone, so it had been missed. Their default is now 4-way with turn assist.

**Fixed**

- **Logo badge paused after a game** (reported as starting about 20 s after returning):
  - **Cause:** handing the screen to a game restarts SDL, and SDL's clock starts again from zero. Timers set before the game waited until the new clock caught up, i.e. about as long as the menu had been open.
  - **Fix:** the menu now keeps its own clock that carries on across games. The badge changes about 2.6 s after returning instead of about 24 s.
  - **Also affected:** the same clock problem could start the screensaver at once after a game, and misjudge how long messages stay up.
- **Badge repeats:** clones that share their parent's screenshot no longer make the badge “change” to the same picture. It skips to a different one.

**Changed**

- **README:** the details panel, the 22 games without control names, the 4-way list, and a credit for controls.dat.
- **Release name:** VAntAGE 1.13p1r31.

**Tested**

- **Details panel:** captured for 10 games in landscape, and for 1943 in portrait (one line more, still fits).
- **Logo after a game:** the menu sat idle 20 s, ran a 2 s stand-in game, then was watched for 7.5 s.
  - **r31:** the badge changed 2.6 s and 7.5 s after returning, each time to a different picture.
  - **r30:** it didn't change at all in that time.
- **Defaults:** all 79 games are identical to r17 to r30. The test script doesn't use the input the 4-way filter changes in the five new 4-way games.
- **Symbols:** no new dynamic symbols since r26.
- **Builds:** all builds and the package's source build cleanly.
- **Phoenix (reported as slow), checked with no change needed:** it ran at full speed (58.7 frames/s, the same as Galaxian). Its game sees the vertical blank nearly every frame. Its tune matched PHOENIX2.WAV at exactly the recorded speed (99% waveform match).

## 1.13p1r32 – Trivia under the screenshot

r32 replaces the game's title under the screenshot with a short trivia blurb. The list already shows the name. Emulation is unchanged.

**Added**

- **Trivia blurb:** one per game, picked at random each time the game is selected, in soft gold.
  - **Every game:** when it came out and who made it, e.g. “Galaga was released in 1981 by Namco.”
  - **Production estimates,** only where a published figure exists: Donkey Kong (about 132,000: 65,000 in Japan and 67,000 in the US), Donkey Kong Junior (30,000-35,000 in the US), Pac-Man (about 400,000), Ms. Pac-Man (115,000-125,000), Galaxian (40,000-50,000 in the US), Space Invaders (over 360,000), Frogger (about 97,000), Mr. Do! (about 30,000 in the US, nearly all kits), Scramble (15,136 US cabinets in five months) and Super Cobra (12,337 in four months). Sources disagree, so some are ranges.
  - **Fun facts** for the best-known games, e.g. “Donkey Kong began as a rescue mission for 2,000 unsold Radar Scope cabinets”, “Donkey Kong Junior is the only game where Mario plays the villain”, “Mr. Do! was the first arcade game sold as a conversion kit”.
  - **Clones and hacks** name the game they're based on (“Swarm is a hack of Galaxian from 1979”) and share its trivia.
- **Sources:** release years and makers from the MAME 2003-Plus metadata; figures and facts from Wikipedia, The Strong museum, the Museum of the Game, EBSCO, the Video Game Sales Wiki and Tri-Billiards. `frontend/gen_trivia.py` lists the source for each and builds the table (`trivia.h`).

**Changed**

- **Details layout:** the blurb takes up to three lines (four with the 8x8 fallback font), sitting at the bottom of its space so the lines below don't move. In landscape the screenshot area is slightly smaller (55% of the height, was 58%) to make room.
- **README:** the details panel and a credit for the trivia sources.
- **Release name:** VAntAGE 1.13p1r32.

**Tested**

- **Fit:** a new test hook (`VANTAGE_FE_TRIVIACHECK`) measured every blurb at 1024x768, the narrowest case, with the TrueType font and the 8x8 fallback: none is cut short.
- **Layout:** captured in landscape (Donkey Kong, Frogger, Swarm and others), portrait, and with the 8x8 font.
- **Defaults:** all 79 games are identical to r17 to r31.
- **Symbols:** no new SDL symbols since r26.
- **Builds:** all builds and the package's source build cleanly.

## 1.13p1r33 – One name for the menu; README brought up to date

r33 makes the game menu `vantage-menu` everywhere and reviews the README for out-of-date content. The menu and emulator work exactly as in r32.

**Changed**

- **Menu program renamed** from `vantage-fe` to `vantage-menu`. Until now only the launcher command was `vantage-menu`; the program, its boot service and its sudoers file still used the old name. Now all of them use the new one:
  - **Program:** `/opt/vantage/vantage-menu` (`bin/vantage-menu` in the package; source `frontend/vantage-menu.c`).
  - **Boot service:** `vantage-menu.service`, so the log is `journalctl -u vantage-menu`.
  - **Sudoers file** for Reboot and Shut down: `/etc/sudoers.d/vantage-menu`.
  - **Messages** the menu prints now start “vantage-menu:”.
- **Upgrading from r32 or earlier:** `install.sh` removes the old `vantage-fe` program, its boot service and its sudoers file, but only once the new menu is in place. If the old menu started on boot, the new one does too. A menu already running carries on until the next boot. `--uninstall-autostart` removes either service.
- **README reviewed:**
  - Every mention of `vantage-fe` updated; a new **Upgrading** paragraph.
  - **Pi hardware:** the claims that the port hadn't been run or measured on a Pi were replaced. It's tested on a Pi Zero, and Galaga's measured 58.70 frames/s is given. The prebuilt binaries are described as built for Buster (glibc 2.28, SDL 2.0.9), not “glibc ≥ 2.17”.
  - **Menu controls table:** separate columns for the function (BUTTON 1, START...) and the pad button it is on until you configure the joystick. Pad buttons are numbered from 0, as *Configure joystick* shows them. The old table said “button 11” for EXIT where the menu uses button 10.
  - **In-game controls:** the pad's buttons are set in *Configure joystick*, with the Tab menu for a single game.
  - **Wording:** “since r9”, “r8's behaviour”, “as before” and similar history removed from descriptions of how things work now; that history is in this document.
  - **Fixes:** a “see below” that pointed up; supported systems listed as Buster, Bullseye and Bookworm; the roadmap notes that high-score saving is done; *Building by hand* says what it builds and where it goes.
- **Release name:** VAntAGE 1.13p1r33.

**Tested**

- **Installer,** run with stand-ins for `sudo`, `systemctl` and `apt-get`, over a simulated r32 install:
  - **Autostart on:** old program, service and sudoers file removed; `vantage-menu.service` installed and enabled.
  - **Autostart off:** cleaned up the same way, and no boot service added.
  - **Prebuilt binary failing its check:** the installer stops and the old `vantage-fe` files are left in place.
  - **Source build** (`--build`): builds and installs `vantage-menu`, which starts.
- **Menu:** both builds start (the static one under QEMU); every trivia blurb still fits.
- **Defaults:** all 79 games are identical to r17 to r32.
- **Symbols:** no new SDL symbols since r26.

## 1.13p1r34 – Rename a game

r34 adds a *Rename* option to each game's options, to change the name the menu shows. Emulation is unchanged.

**Added**

- **Rename** (game options, above *Done*): opens a *Rename game* screen with the current name and, in small type, the ROM set and the catalogue's original name.
  - **On-screen keyboard** for the pad, so no keyboard is needed: capitals, small letters, digits and punctuation in 13-key rows, then *Space*, *Delete*, *Clear*, *Original*, *Save* and *Cancel*. The stick moves the highlight, wrapping at the edges; BUTTON 1 types the highlighted key.
  - **Shortcuts:** BUTTON 2 or COIN deletes, START saves, EXIT (or SHIFT + COIN) cancels.
  - **Keyboard:** typing works too (US layout); Backspace deletes, Enter saves, Esc cancels.
  - **Rules:** up to 48 characters; no leading, trailing or double spaces; an empty name goes back to the original.
- **Where the name shows:** the list, which re-sorts with the selection kept on the renamed game; the options title; the screensaver; messages.
- **Where it's kept:** `fe.cfg`, as `title <rom set> <name>`. The catalogue and ROM set are untouched, and *Rename* shows the original name once a game has been renamed.

**Changed**

- **README:** the *Rename* option in Game options.
- **Release name:** VAntAGE 1.13p1r34.

**Tested**

- **Rename:** typed “Kong” for Donkey Kong with the on-screen keyboard and saved with START. The list re-sorted with Kong selected, `fe.cfg` gained `title dkong Kong`, and the name came back after a restart. *Original* then *Save* removed the line; *Cancel* changed nothing.
- **Keyboard typing:** letters with Shift and Caps Lock, shifted digits and punctuation, and keys that don't type (F1, Ctrl) checked.
- **Layout:** landscape, portrait (smaller labels on the bottom row and a shorter help line) and the 8x8 font.
- **Defaults:** all 79 games are identical to r17 to r33.
- **Symbols:** no new SDL symbols since r26.

## 1.13p1r35 – Menu log; no more silent exits

Reported: after leaving a game (1943), the menu sometimes dropped back to the command line with nothing in `vantage-last.log` or `dmesg`. r35 doesn't yet know the cause, but makes the next occurrence traceable and closes the silent ways out that were found. Emulation is unchanged.

**Found**

- **Messages wiped:** when the menu stopped, it put the console back by clearing the screen, which erased any message it had just printed. While a game runs, the console is also set to black on black, so earlier messages were invisible too.
- **Silent exit when taking the screen back:** after each game the menu reopens the screen. If that failed (opening the window or the renderer), it quit at once with no message and no retry.
- **No crash record:** the Pi's kernel doesn't log user-program segfaults by default, so a menu crash leaves nothing in `dmesg`.
- **Signals:** a SIGHUP (the terminal or SSH session closing) or SIGINT during a game stopped the menu silently.

**Added**

- **`vantage-menu.log`** in `/opt/vantage`, flushed line by line:
  - **Start:** release, how it was started (terminal or systemd), SDL version, video driver, renderer, screen size, joysticks, and memory use.
  - **Each game:** the command line, then how it ended (exit code, or the signal and whether it dumped core) and how long it ran.
  - **Screen:** each reopen after a game, with the menu's memory use, and every failed try with SDL's error.
  - **Why the menu stopped:** Exit to Linux, Reboot or Shut down, a signal by name, or the error.
  - **Crashes:** signal and backtrace (glibc build). Unstripped binaries are kept to turn the addresses into function names.
  - **Size:** past 1 MB it becomes `vantage-menu.log.old` at the next start.
- **Exit message on the terminal,** printed after the console is restored, so it stays readable, e.g. “vantage-menu: stopped - received signal 1 (Hangup): the terminal or SSH session it was started from closed (details in /opt/vantage/vantage-menu.log)”.

**Changed**

- **Taking the screen back:** up to 8 tries over about 4 s before giving up, each failure logged.
- **Signals:** SIGINT, SIGTERM and SIGHUP now stop the menu cleanly (settings saved), including during a game, and are logged. SIGFPE and SIGILL join SIGSEGV, SIGABRT and SIGBUS in the crash handler.
- **Build:** the menu is built with unwind tables so the backtrace is complete.
- **README:** a new **Logs and troubleshooting** section.
- **Release name:** VAntAGE 1.13p1r35.

**Tested**

- **Game exits:** 30 launch-and-exit cycles of 1943, and 6 of 1943 Kai on the ARM build under QEMU, each game leaving by its Esc key. All returned to the menu, and memory stayed flat (24,120 to 24,184 kB over 30 cycles).
- **Memory errors:** 50 launches across 40 games with browsing in between, under AddressSanitizer and UndefinedBehaviorSanitizer: no errors.
- **Exit reasons:** SIGHUP, SIGTERM, a forced SIGSEGV (logged with a backtrace) and a screen that can't be opened each gave the right message on the terminal and in the log.
- **Not reproduced:** the reported drop-out. It may depend on the Pi's KMS display or GPU, which the test setup doesn't have.
- **Defaults:** all 79 games are identical to r17 to r34.
- **Symbols:** the new SDL and glibc functions all exist in SDL 2.0.9 and glibc 2.28 (Buster).

## 1.13p1r36 – Initials with the high score; scores no longer lost

r36 shows the top entry's initials after the high score above the screenshot, and fixes two ways a saved high score was lost. Emulation is unchanged.

**Added**

- **Initials** after the menu's high score, e.g. “HIGH SCORE  50,100   TOM”, for the 29 games that keep a name or initials with each score: 1942, 1943, 1943 Kai, Gun.Smoke, Galaga (3 sets), Bomb Jack, Donkey Kong (2), Donkey Kong Junior (2), Zaxxon, Pooyan, Mr. Do!, Yankee DO!, Mr. Do's Castle, Jumping Jack, Lady Bug, Eyes, Mr. TNT, Lizard Wizard, Lost Tomb, Super Bond, Anteater, Calipso, Tazz-Mania, Armored Car and Pengo.
  - **Where they are:** found in each game's saved table, with its character set (four kinds: letters from 0x0a, as Galaga with “.”, from 0x11 as Donkey Kong, or ASCII). Pengo keeps its table lowest first, so its best entry is the fifth.
  - **Checked on the game's own screen:** test initials (XYZ, ABC) were written into the saved table, and the game's high score screen showed them, for every one of the 29.
  - **Built-in names** show too (Galaga “N.N”, 1942 “CAPCOM”, Lady Bug “UNIVERSAL”); blanks and symbols (Pooyan's hearts) show nothing.
  - `frontend/gen_hsfmt.py` lists them and builds the table in `hsfmt.h`.

**Fixed**

- **1943 lost high scores** (reported: a saved 50,100 went back to 20,000):
  - **Cause:** in attract mode 1943 and 1943 Kai restart themselves about every 80 s (the warning screen comes back), clearing memory and writing their built-in table, whose top score is 20,000. The emulator took that as a changed table and saved it over the player's.
  - **Fix:** the game's built-in table is remembered when the saved one is loaded. When the game writes it again, the saved table is put straight back. A change must also hold for one 2 s check before it's saved, so the cleared moment is never saved, and leaving a game mid-restart keeps the file as it was.
- **Mr. Do! and Yankee DO! lost high scores:** the saved table went in before the game set up its own, which then replaced it. `hiscore.dat` now has `@delay=2` for them.
- **Scanlines “default” was unclear** (reported: it looked off, while the docs suggested 25%): *default* follows *Scanlines, all games*, which follows `scanlines=` in `vantage.cfg`, and that is `no` as shipped, so *default* was off. `scanlevel=25` is only the strength used once scanlines are on. The menu now says what *default* comes to, e.g. “Scanlines: default (off)” and “Scanlines, all games: as vantage.cfg (off)”. The README explains *default* versus *off*: *off* stays off for that game whatever the all-games setting, while *default* follows it.

**Changed**

- **README:** initials in the menu, the restart fix, and the Mr. Do! delay.
- **Test hook:** `VANTAGE_HISCORE_TRACE` prints each change of a game's table with its frame number.
- **Release name:** VAntAGE 1.13p1r36.

**Tested**

- **Scores kept:** for all 75 games with saved scores, a changed score was put in the saved file and the game run for 20,000 frames (5.5 minutes). Before the fix, 1943, 1943 Kai, Mr. Do! and Yankee DO! lost it. Now every game keeps it, and 1943 kept test initials through repeated restarts.
- **Menu:** high score lines captured for all 79 games, with initials where expected.
- **Defaults:** all 79 games are identical to r17 to r35.
- **Builds:** all builds and the package's source build cleanly; no new SDL symbols.
- **Scanlines labels:** game options and System menu captured, showing “default (off)” and “as vantage.cfg (off)”.

## 1.13p1r37 – New high scores saved again

Reported: in r36, a new 1943 high score (over 40,000, with initials) wasn't saved; after a restart the menu still showed 20,000 TAE.

**Fixed**

- **Cause:** r36's guard against saving a table caught mid-restart also required the table's start marks from `hiscore.dat` to match. For some games (1943, Galaga, Donkey Kong and others) those marks include the HI-SCORE digits on screen. A new high score changes those digits, so the marks stopped matching and nothing was saved, during play or on leaving.
- **Fix:** saving no longer checks those marks. A table is saved once a change has held for a 2 s check, unless it's all zeros (cleared during a restart) or it's the game's built-in table coming back over a saved one (put back instead, as in r36). The marks are still used for what they're for: knowing when the game has set up its table, so the saved one can be loaded.

**Added**

- **Test hook:** `VANTAGE_HISCORE_POKE=frame:offset:hex` changes the table during a game as if the player had set a score. The play-and-save test uses it.

**Tested**

- **The report:** 1943 was played (coin, start), then the top entry was set to 50,100 “XYZ” and the HI-SCORE digits on screen changed to match. In r36 this wasn't saved; in r37 it was saved on leaving, and kept through a 20,000-frame run with the game's restarts.
- **Every game:** in all 73 games with a known score format, a score set during play was saved on leaving and survived a following 20,000-frame run in attract mode. Galaga was also checked with its on-screen digits changed.
- **Loaded scores:** all 75 games still keep a saved score through 20,000 frames.
- **Defaults:** all 79 games are identical to r17 to r36.
- **Release name:** VAntAGE 1.13p1r37.

## 1.13p1r38 – Exile

**Added**

- **New game: Exile** (`exile`), an original game written for the port in Z80 assembly, running on the emulated Scramble board (two Z80s, two AY-3-8910s). Keith and Mick fly at the top of the screen, hunted by a formation rising from below. Button 1 throws grenades (Mick's take out up to 3 fighters, Keith's one), button 2 throws Keith's guitar picks (4 per wave) that lure divers away. The Crossfire Hurricane, which can't be destroyed, comes out when a wave takes too long. Waves 1 and 2 are a warm-up; a heartbeat speeds up as the danger grows. Top-10 table with initials, free play.
- **ROM set included:** `data/roms/exile.zip`, copied to `/opt/vantage/roms` by the installer if it isn't there. Source in `source/exile/` (`exile.asm`, `sound.asm`, graphics and colour PROM builders).
- **Driver entry:** `exile` on the Scramble board (`boards.c`, `scrambrd.h`), using the Scramble memory map without its protection read. Its enemy shells are drawn 2×3 pixels instead of Scramble's single pixel (`drawexilebullets` in `scramvid.c`).
- **Menu:** catalogue entry, control labels ("Grenade", "Guitar pick"), trivia, screenshot (`snaps/exile.png`), and high-score format, so the menu shows Exile's top score and initials. `hiscore.dat` has the table area (`4200`, 70 bytes).
- **VANTAGE.DOC:** Exile added to the game list.

**Tested**

- **Emulation:** title screen and both attract pages; scripted play through waves 1 to 6 (formation entering, creeping and swaying, divers, picks, grenades of both sizes, shells, Mick and Keith shot separately, wave clear and bonus, Crossfire Hurricane); game over; initials entered with the joystick and saved to the table.
- **High scores:** a table entry set during play was saved to `hi/exile.hi` and loaded on the next run (shown as the HIGH SCORE).
- **ROM set:** loads from `exile.zip` and from an unzipped `roms/exile/` folder.
- **Builds:** the x86-64 Linux build was used for the tests above. The ARM binaries in `bin/` were cross-built for the ARM1176 (ARMv6, VFPv2, the same CPU attributes as r37) from the same source, but weren't run on a Pi before release.
- **Other games:** Scramble's own driver entry, memory map and screen code are unchanged.
- **Release name:** VAntAGE 1.13p1r38.

## 1.13p1r39 – Attract sound

**Added**

- **Attract sound for every game:** a new `attractsound` setting (default `yes`). Turned off, a game is silent until COIN or START is pressed, and silent again after 60 seconds with no joystick or button input, when it has gone back to its attract mode. The sound fades in and out over about 40 ms. It works the same way for all 91 games, since the emulator can't see inside a game whether it's in attract mode.
- **In the game menu:** *System > Attract sound, all games* (as vantage.cfg / off / on), and *Attract sound* in each game's options (default / off / on). They're saved in `fe.cfg`; the menu passes `-attractsound` or `-noattractsound` when it starts a game.
- **Exile:** its attract mode now has sound. A short original theme plays when the title page comes up, and a two-note chime on the top-10 page.
- **Installer:** Exile's ROM set is now always refreshed (r38 only copied it when missing), so updating installs gets the new attract sounds.
- **Test hook:** `VANTAGE_ATTRACT_TRACE=1` prints when attract muting turns on and off.

**Tested**

- **Muting:** with `-noattractsound`, Exile was quiet from the start, sound came on when START was pressed (frame 600), and went quiet again 60 seconds after the last input (frame 4,320). With the default `attractsound=yes`, nothing is muted.
- **Menu:** built and checked that old `fe.cfg` files still load (games without the new value get *default*).
- **Builds:** tests ran on the x86-64 Linux build; the ARM binaries were cross-built for the ARM1176 as in r38 and weren't run on a Pi before release.
- **Release name:** VAntAGE 1.13p1r39.

## 1.13p1r40 – Exile: escape tunnel, controls, music

**Added**

- **Escape tunnel:** when the Crossfire Hurricane comes out, flashing arrows open an exit at the top of the screen (left, middle or right, picked at random). Flying Keith and Mick into it ends the wave at once ("ESCAPED!") and starts the next one, as in Berzerk, with no wave bonus.
- **Power-chord music:** the start, wave-clear, extra-ship and attract tunes are original rock power-chord stabs (root, fifth, octave) on AY #0's three tone channels. Effects stay on AY #1, so music never cuts them off. The sound program now drives six channels.

**Changed**

- **Controls:** button 1 throws Keith's grenade (hits one fighter), button 2 throws Mick's (up to 3 in a row), and both together throw Keith's guitar pick. A single button waits 4 frames before throwing, so a pick press doesn't also throw a grenade. Keith's throw has its own sound.
- **Attract sounds:** the theme and chime play every 8th title round (about every 2 minutes) instead of every round.
- **Menu:** Exile's buttons are labelled "Keith's grenade" and "Mick's grenade".

**Tested**

- **Emulation:** button 1, button 2 and both together threw Keith's grenade, Mick's grenade and a pick; with the Crossfire Hurricane out, the exit arrows flashed and flying into them gave "ESCAPED! NO WAVE BONUS" with the score unchanged and wave 2 starting.
- **Builds:** tests ran on the x86-64 Linux build; the ARM binaries were cross-built for the ARM1176 as before and weren't run on a Pi before release.
- **Release name:** VAntAGE 1.13p1r40.

## 1.13p1r41 – Exile: easier start, new riff

**Changed**

- **Difficulty:** wave 1 sends one diver at a time, waves 2 to 4 two (was two from the start, then up to four by wave 4). Dives come every 3.3 to 4.3 seconds in wave 1, a little faster each wave. Divers aim within 24 pixels of Keith and Mick instead of straight at them, steer more gently, climb more slowly and stop steering once they're close, so they can miss. Shots are slower in waves 1 to 3 and rarer (waves 1 and 2 fire a quarter as often as wave 4 on). Collision boxes are a little tighter. The formation creeps a row every 14 seconds in waves 1 to 3 (was 10). The Crossfire Hurricane waits 49 seconds on wave 1, 3 seconds less each wave, at least 24 (was 40, 2 less a wave, at least 22).
- **Music:** the attract theme, start, wave-clear, extra-ship and high-score tunes are new original riffs in the style of 60s and 70s British rock: choppy A power-chord stabs on eighth notes, a suspended lift, a push from the flat seventh, a climbing answer and a ringing finish.

**Tested**

- **Survival:** a player who doesn't move or fire now lasts about 60 seconds (was 30), mostly lost to the Crossfire Hurricane, which the escape tunnel answers; a simple bot that fires and sweeps lasts about 80 seconds.
- **Builds:** tests ran on the x86-64 Linux build; the ARM binaries were cross-built for the ARM1176 as before and weren't run on a Pi before release.
- **Release name:** VAntAGE 1.13p1r41.

## 1.13p1r42 – Exile: cleaner music

**Fixed**

- **Scratchy music:** r40 and r41 played each chord as three square waves at full volume, stepped down by hand every frame, which sounded harsh. Each chord is now a bass root under a two-note chord (root and fifth, or the suspended note), plucked with the AY-3-8910's hardware decay envelope (one envelope, retriggered on each chord, on the music chip only). Short stabs decay in about 0.15 s, held chords in about 0.5 s. The tempo is slightly slower (an eighth note is 14 frames).

**Added**

- **Sound program:** a step whose volume byte is `0xff` plays with the envelope; its next byte is the envelope period.
- **Preview:** `source/exile/render_preview.py` renders the attract theme, start and wave-clear tunes to a WAV, 8x oversampled with the chip's volume curve and envelope.

**Tested**

- **Envelope:** the sound program sets the music chip's three voices to envelope mode and retriggers it on each chord (checked in the browser build, which runs the same ROM).
- **Builds:** the ARM binaries were cross-built for the ARM1176 as before and weren't run on a Pi before release.
- **Release name:** VAntAGE 1.13p1r42.

## 1.13p1r43 – Exile: picks draw a swarm

**Changed**

- **Swarm:** a guitar pick now sends three fighters out of formation at once and another every 14 frames, up to four (the sprite limit). They circle the pick in two rings: even slots tight and one way, odd slots 1.5 times wider and the other way.
- **Crossfire Hurricane:** while a pick is out it leaves Keith and Mick, swings over to the pick at double speed and circles it wide until the pick runs out. It no longer eats picks, so each one buys the full 4 seconds.

**Fixed**

- **Picks blocked while the Crossfire Hurricane was out:** only one grenade or pick could be in the air then, so a grenade in flight stopped a pick. Two are allowed again; there are no divers while it's out, so the 8-sprite limit still holds.
- **Invisible diver:** a pick thrown while the Crossfire Hurricane was out could launch a diver hidden behind its sprites. No divers launch while it's out.

**Tested**

- **Emulation:** a pick drew fighters out of formation to circle it; with the Crossfire Hurricane out, a pick pulled it away from Keith and Mick to circle the pick.
- **Builds:** the ARM binaries were cross-built for the ARM1176 as before and weren't run on a Pi before release.
- **Release name:** VAntAGE 1.13p1r43.

## 0.1 – The first release

pi-VAntAGE 0.1 is the first numbered release, published on GitHub at github.com/tomservo-mst3k/pi-vantage. It is r62 with new ships for Keith and Mick.

**Changed**

- **Release name:** pi-VAntAGE 0.1 (was 1.13p1r62). With so much changed since VAntAGE 1.13p1, and the port now a new release on a new platform, it gets its own numbering. r1 to r62 count as its test builds.
- **Shown everywhere:** the menu's top right, `vantage -listgames`, the command-line banner, the crash log and `vantage.cfg`'s header now say 0.1. Set in `source/src/version.h`.
- **Keith and Mick:** no longer a guitar and a microphone. Both are white fighters pointing down the screen, the way they fire:
  - **Keith:** a twin-cannon interceptor with forward-swept wings, red cannon tips and engine marks, and a cyan cockpit.
  - **Mick:** a smaller arrowhead with a red stripe and a cyan cockpit.
  - **Everywhere they appear:** in play, on the title page and in the intermissions. Their hit areas are unchanged.
- **Text spacing:** stacked lines of text now have a blank row between them instead of 1 pixel:
  - **Messages and act titles** in play and in the intermissions (WAVE 1 / THEY ARE COMING, ACT 2 / THE PICK and the rest): the second line moved from row 7 to row 8.
  - **Title page:** CROSSFIRE / HURRICANE / CANNOT DIE are on every other row, with the Hurricane centred beside them.
  - **The Top 10 table** keeps one row per entry, as there isn't room for ten spaced entries between the logo and PRESS START.
- **Softer, cleaner sound:**
  - **Pews:** every shot is now a smooth "pewwww" that slides down in three stages, slowing as it falls, instead of a harsh high chirp. Keith's runs from about 1.4 kHz to 350 Hz in 0.3 s; Mick's, heavier, from about 900 Hz to 200 Hz in 0.45 s. The attract-mode volleys use the same shape.
  - **Filters:** the sound program switches on the Scramble board's RC filters: 0.047 µF (about a 4 kHz low-pass) on five channels, and 0.267 µF (about 700 Hz) on the explosion channel.
  - **Explosions:** a deep "boom" instead of a scratchy crackle: a low tone dropping in pitch, with the AY's deepest noise underneath, filtered to a rumble and fading smoothly. The pick going off and Keith or Mick being hit are fuller, longer booms. The grenade's tink off the Hurricane is softer too.
  - **Explosion crackle measured** on the emulator's output: in the busiest moments, the share of sound above 1.5 kHz fell from 24% to 7%.
  - **Measured** on the emulator's output over 11 seconds of play: sound above 2 kHz fell from 11.4% to 3.4% of the total, above 4 kHz from 2.2% to 0.6%.
- **Browser version:** `web/exile.html`, one self-contained page that plays the 0.1 ROM set in any modern browser, online or off, with keyboard, gamepad and touch controls. It runs a Scramble-type board compiled to WebAssembly around pi-VAntAGE's Z80 core; checked frame by frame against the emulator, it matched pixel for pixel over two minutes of attract mode (apart from 6 pixels in one frame) and 46 seconds of scripted play.
- **Menu screenshot:** retaken with the new ships and spacing.
- **Published:** the README, this history, the full source, Exile's ROM set and the browser version.

Checked on the VAntAGE emulator: the title page, play and the intermissions. Rebuilt from unchanged source, the ROM set matched r61's byte for byte; only the two graphics ROMs changed for the ships.

**Unchanged**

- **Gameplay and scoring.**
- **The prebuilt binaries:** r61's, with only the release name changed.

## 1.13p1r62 – Exile under the GNU GPL

r62 releases Exile as free software under the GNU General Public License, version 3 or later.

**Changed**

- **Exile's licence:** GPL-3.0-or-later, © 2026 TomServo:
  - **Licence text:** `source/exile/COPYING`.
  - **Notices:** every Exile source file starts with the standard GPL notice.
  - **README:** a new **Licences** section; the VAntAGE emulator and menu stay under the original VAntAGE licence.
- **Exile's title page:** a copyright line, "(C) 2026 TOMSERVO GPL-3.0+", in grey above PRESS START; the roster moved up two rows to make room.
- **Menu screenshot:** retaken with the new title page.

r62's browser player isn't in the GitHub repository; 0.1 has a new one in `web/`.

**Unchanged**

- **Gameplay and sound.**
- **Release name:** VAntAGE 1.13p1r62.

## 1.13p1r61 – A real hurricane; a guitar and a microphone

**Changed**

- **Crossfire Hurricane sprite:** a hurricane as a weather satellite sees it, instead of a side-on tornado:
  - **Three curling arms of cloud** around a single glowing red eye, the eye of the storm.
  - **It spins:** each of its two drawings is also shown turned half way round (the board's flip bits), giving four steps of rotation, a new step every 8 frames, at no cost in graphics memory.
  - **Everywhere it appears:** in play, on the title page (where it now spins too) and in Act 3. Its size and hit area are unchanged.
- **Keith and Mick:** Keith is now his guitar (red body, cyan pickups, white neck and headstock) and Mick his microphone (a round vintage mic with a mesh grille on a red stand), in play, on the title page and in the intermissions. Their hit areas are unchanged.
- **Menu screenshot:** retaken with the new sprites.

Checked on the VAntAGE emulator (title page spin and Act 3) and in the browser build (play, attract mode and the reshot GIFs).

**Unchanged**

- **Gameplay, sound and scoring.**
- **Release name:** VAntAGE 1.13p1r61.

## 1.13p1r60 – The pick goes off

**Changed**

- **Keith's guitar pick:** it still lures fighters out of formation to swarm it and draws the Crossfire Hurricane away from you, and now it has a payoff:
  - **It goes off after 4 seconds** with a blast that destroys every fighter swarming it, scored at full diving points.
  - **The blast also catches formation fighters** within 24 pixels across and 12 up or down, which usually means one or two in the front row, since the pick settles just above it.
  - **The Hurricane is unharmed**, as before.
  
  With up to four fighters drawn to each pick and four picks a wave, picks now help clear a wave before the Hurricane arrives instead of only buying time.
- **Faster fighters:** divers climb faster (50 + 2 × wave, at most 90; was 40 + 2 × wave, at most 80) and swerve sideways up to 1.75 pixels a frame (was 1.5).

Checked in the browser build: on waves 1, 3 and 6 a pick drew four fighters, and when it went off all four were destroyed along with one or two formation fighters (480 to 540 points). With the pair parked for 3 minutes, the faster divers gave 6.7 hits a minute in wave 1 (r59: 4.7), 8.0 in wave 3 (9.3) and 10.0 in wave 6 (10.0).

**Unchanged**

- **Enemy fire, the Hurricane's timing, intermissions and sound.**
- **Release name:** VAntAGE 1.13p1r60.

## 1.13p1r59 – Hurricane timing: 20 seconds down to 15

**Changed**

- **Crossfire Hurricane, timer:** it comes out 20 seconds into wave 1, half a second sooner each wave, and never sooner than 15 seconds, which it reaches at wave 11 (r58: 15 seconds on wave 1, a second sooner each wave, down to 10).

| Wave | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11+ |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Seconds | 20 | 19.5 | 19 | 18.5 | 18 | 17.5 | 17 | 16.5 | 16 | 15.5 | 15 |

Checked in the browser build by starting waves 1 to 14 in turn and reading the deadline the game set for each, and by watching it come out at 20.0 seconds on wave 1.

**Unchanged**

- **Loitering:** 6 seconds without destroying a fighter still brings it out at once.
- **After a lost ship:** it still returns 8 seconds before its deadline.
- **Enemy fire, intermissions, sound and scoring.**
- **Release name:** VAntAGE 1.13p1r59.

## 1.13p1r58 – Hurricane sooner, acts numbered on

**Changed**

- **Crossfire Hurricane, timer:** it comes out after 15 seconds on wave 1, a second sooner each wave, never later than 10 seconds (r57: 25, at least 20). A good player could clear nine waves in r57 without ever seeing it.
- **Crossfire Hurricane, loitering:** 6 seconds without destroying a fighter brings it out at once (r57: 8).
- **Crossfire Hurricane, after a lost ship:** if it was out when Keith and Mick lost a ship, it returns 8 seconds before its deadline (was 12, which the shorter deadlines can't allow).
- **Intermission numbers:** acts are numbered on through the game, Act 1, 2, 3, 4, 5 ... after waves 2, 4, 6, 8, 10 ..., while the three scenes take turns (On the Run, The Pick, Crossfire Hurricane). Before, the fourth intermission was titled Act 1 again. The attract mode still shows Acts 1 to 3.

Checked in the browser build: the Hurricane came out at 15.0 seconds while fighters kept being destroyed and after 6.0 seconds of loitering; clearing waves 2 to 12 played Acts 1 to 6 with the scenes in turn.

**Unchanged**

- **Enemy fire, sound and scoring.**
- **Release name:** VAntAGE 1.13p1r58.

## 1.13p1r57 – Harder: more fire, an impatient Hurricane

**Changed**

- **Enemy fire:** each diver may now fire 2 shells per dive in waves 1–2 (was 1) and 3 after that (was 2), which turned out to be what limited fire, not the chance per frame. The chance per frame (out of 128) is 5 in waves 1–2, 3 in waves 3–6, 4 in 7–10 and 5 after. Shells stay slow in the early waves.
- **Dives:** fighters dive about 0.5 s sooner after each other in waves 1–3, and from wave 4 the gap is 140 − 5 × wave frames, at least 85 (was 160 − 5 × wave, at least 100), plus up to a second.
- **Crossfire Hurricane:** comes out after 25 seconds on wave 1, a second sooner each wave, never later than 20 seconds (was 30 seconds, 2 sooner a wave, at least 18). And, as with Berzerk's Evil Otto, loitering brings it out at once: 8 seconds without destroying a fighter. The 8-second count restarts with every fighter destroyed, at the start of each wave and after losing a ship. The escape tunnel opens with it as before, and the 2,000 speed bonus still needs the wave cleared before it appears.

Measured in the browser build with the pair parked in one place for 3 minutes per wave (loitering switched off for the test):

| Wave | Shells a minute, r56 → r57 | Hits a minute on a player who doesn't move, r56 → r57 |
|---|---|---|
| 1 | 10 → 19 | 4.3 → 4.7 |
| 2 | 14 → 27 | 5.7 → 9.3 |
| 3 | 18 → 33 | 5.3 → 9.3 |
| 4 | 12 → 25 | 6.3 → 6.0 |
| 6 | 34 → 48 | 7.3 → 10.0 |

The Hurricane came out at 25.0 seconds when fighters kept being destroyed, and after 8.0 seconds of loitering.

**Unchanged**

- **Sound, scoring and the intermissions.**
- **Release name:** VAntAGE 1.13p1r57.

## 1.13p1r56 – Exile ready to play

**Changed**

- **Game menu:** Exile is listed on the *Ready to play* tab (it was only under *All supported*, because that tab took only games verified against DOS VAntAGE). Its status badge now reads ORIGINAL ("written for pi-VAntAGE, tested") instead of UNTESTED.
- **Exile's menu screenshot:** replaced with the current title page (new logo and the whirlwind Crossfire Hurricane), taken on the VAntAGE emulator. The installer now always refreshes it, and removes a screenshot the menu made of Exile from an older ROM; before, it only copied it when none was there, so upgrades kept the original. An F12 screenshot of your own (`snapshot/exile.pcx`) still takes priority.
- **Exile, waves 1 and 2:** divers fire a little more. Each frame a diving fighter in range fires with a chance of 3 in 128 (was 1); each diver still fires at most one slow shell in these waves. With the pair parked in one place for 3 minutes: wave 1 went from about 6 enemy shells a minute to 10, wave 2 from 6 to 14, leading into wave 3's 18 (unchanged). Dives and their speed are unchanged.

**Unchanged**

- **Sound and waves 3 onward.**
- **Release name:** VAntAGE 1.13p1r56.

## 1.13p1r55 – Attract sounds every 7th round

**Changed**

- **Attract sounds:** the attract mode plays its sounds on every 7th time through its cycle, starting with the first after power-on: the pew volley on the title page, the one on the top-10 table, and now also the intermission's sound effects (attract intermissions were silent in r53 and r54). The other six rounds are silent. Before, only the volleys played, every 8th round. *Attract sound* in the game menu (or *System > Attract sound, all games*) still turns them off altogether.
- **Title page:** the tagline under the logo is gone; Keith & Mick and the scoring table are unchanged.
- **Elsewhere:** the tagline is also gone from the README, the game menu's trivia for Exile and the browser player's marquee (which now reads KEITH & MICK).

Checked in the browser build over 15 times through the attract cycle: rounds 1, 8 and 15 played sound on the title page, the table and the intermission; the others were silent.

**Unchanged**

- **Gameplay and in-game sound.**
- **Release name:** VAntAGE 1.13p1r55.

## 1.13p1r54 – The Hurricane becomes a whirlwind

**Changed**

- **Crossfire Hurricane sprite:** the tank with jaws and treads is replaced by a 32×32 whirlwind: a funnel of swirling light bands under a ragged cloud top, its tail whipping about, with glowing red eyes and debris flying around it. Its two animation frames turn the bands and swing the tail, so it spins. It is drawn by `hound()` in `source/exile/build_gfx.py`.
- **Its colours:** palette 4 is now storm grey, white and red (it was purple, tan and red). Nothing else uses that palette.
- **Everywhere it appears:** the game, the title page, Act 3 and the sizzle reel. Its size and hit area are unchanged.

Checked on the VAntAGE emulator (title page and Act 3) and in the browser build.

**Unchanged**

- **Gameplay, sound and the intermissions' choreography.**
- **Release name:** VAntAGE 1.13p1r54.

## 1.13p1r53 – Intermissions

**Added**

- **Intermissions:** after waves 2, 4, 6 and so on, a short cut scene plays before the next wave, in the spirit of Ms. Pac-Man's acts. Three acts take turns:
  - *Act 1: On the Run* – a stinger chases Keith & Mick right to left across the screen. Then the tables turn: it flees back the other way with the pair after it, and Mick's grenade gets it (about 9 seconds).
  - *Act 2: The Pick* – three fighters chase the pair; Keith drops a guitar pick, and the fighters forget all about them to swarm round it until it fades, then wander off (about 10 seconds).
  - *Act 3: Crossfire Hurricane* – the Hurricane rolls in after the pair, stops in the middle and looks about; they sneak back across the top behind it, it spots them and chases them off the screen (about 10 seconds).
  
  Each act has its title on screen and its own sound effects. Any button skips an act after its first second.
- **Attract mode:** the cycle is now title page, top-10 table, then an intermission (Acts 1, 2 and 3 in turn, silent), then back to the title. START, COIN or button 1 during an intermission starts a game.
- **How they're made:** `source/exile/cutgen.py` describes each actor's path and turns it into compact movement data for the Z80 (about 3.4 KB for all three acts), simulating the Z80's arithmetic so the actors land where intended. A small player in `exile.asm` moves up to six actors, including Keith & Mick together and the 4-sprite Crossfire Hurricane.

Checked in the browser build: clearing waves 2, 4, 6 and 8 played Acts 1, 2, 3 and 1, each followed by the next wave; the attract cycle ran title, table and Acts 1, 2, 3, 1 in turn; START during an attract intermission began a game at wave 1. Checked on the VAntAGE emulator: Acts 1 and 2 play in attract mode.

**Unchanged**

- **Gameplay, scoring and sound effects.**
- **Release name:** VAntAGE 1.13p1r53.

## 1.13p1r52 – Pews for every throw

**Changed**

- **Keith's throw (button 1):** a light pew: high, quick and softer, about 3,100 Hz falling to 850 Hz in 9 frames, starting at volume 11 of 15. Suits his fast, light grenade.
- **Mick's throw (button 2):** a heavier pew: lower, longer and louder, about 1,400 Hz falling to 300 Hz in 14 frames, starting at full volume. Suits his slow, heavy grenade.
- **Preview:** `exile-pew-sounds.wav` has the attract volleys, then three of Keith's throws and two of Mick's (`source/exile/pew_preview.py`).

Checked in the browser build by logging the effects chip's registers after a tap of each button.

**Unchanged**

- **Other effects and the jingles**, gameplay and the attract volleys.
- **Release name:** VAntAGE 1.13p1r52.

## 1.13p1r51 – "Pew pew" attract sounds

**Changed**

- **Attract sounds:** the rock theme on the title page and the chime on the high-score page are replaced by volleys of shots in the style of Galaxian and Galaga: falling square-wave chirps ("pew"), each sweeping from about 2,300 Hz to 500 Hz in 11 frames as it fades. The title page plays "pew pew ... pew pew pew"; the high-score page two quicker, higher pews and a softer third. They still play every 8th attract round and can still be switched off with *Attract sound*. Original sounds, not samples from either game.
- **Preview:** `exile-attract-pew.wav`, rendered by the new `source/exile/pew_preview.py`.

Checked in the browser build by logging the sound chip's registers on the title page: five sweeps, each starting at period 48 and decaying from volume 14 to 0.

**Unchanged**

- **In-game sounds and jingles:** the wave start, wave clear and extra-ship jingles still use the r42 power-chord stabs (`exile-tunes-preview.wav`, now rendered without the old attract theme).
- **Release name:** VAntAGE 1.13p1r51.

## 1.13p1r50 – Gentler waves after wave 3

**Changed**

Waves 1–3 were eased in r41, but at wave 4 several things got harsher at once. Now the difficulty keeps rising gradually, at about the pace of the first waves:

| | r49 | r50 |
|---|---|---|
| Time between dives, waves 4+ | 130 − 6 × wave frames (at least 50), plus up to 31 | 160 − 5 × wave frames (at least 100), plus up to 63 |
| Last few fighters dive every | 22 frames | 36 frames |
| Most divers at once | 2 in waves 2–4, 3 in wave 5, 4 from wave 6 | 2 in waves 2–5, 3 in 6–9, 4 from wave 10 |
| Diver climb speed | 40 + 4 × wave (at most 100) | 40 + 2 × wave (at most 80) |
| Diver homing | stronger from wave 4 | stronger from wave 8 |
| Chance of firing per frame (out of 128) | 4 from wave 4 | 2 in waves 3–6, 3 in 7–10, 4 from 11 |
| Shell speed | 34 + 4 × wave in waves 1–3, then 54 + 4 × wave (at most 110) | 34 + 4 × wave in every wave (at most 90) |
| Warden three-way spreads | from wave 3 | from wave 5 |
| Formation creeps a row every | 14 s in waves 1–3, then 6 s in wave 4 down to 3 s | 14 s in waves 1–3, 13 s in wave 4 down to 5 s from wave 12 |

Measured in the browser build with the pair parked in one place for 3 minutes per wave (no Crossfire Hurricane, unlimited ships): enemy shells a minute fell from 39 to 12 in wave 4, 76 to 34 in wave 6 and 89 to 40 in wave 8; dives a minute from 34 to 23, 64 to 30 and 65 to 36; hits on a player who doesn't move from 9.0 to 6.3, 9.0 to 7.3 and 10.3 to 8.3.

**Unchanged**

- **Waves 1 and 2, the Crossfire Hurricane's timing, scoring and sound.** The r42 tunes preview still applies.
- **Release name:** VAntAGE 1.13p1r50.

## 1.13p1r49 – Fast grenades for Keith

**Changed**

- **Keith's grenade (button 1):** now the quick, light weapon. It flies at 8 pixels a frame (was 4), Keith can throw again after 10 frames (was 18), and its single-target blast is over in 7 frames (was 14), which frees its slot sooner. Holding button 1 throws about 4 a second (was about 2.7), and a grenade reaches the bottom of the screen in about 0.4 seconds.
- **Mick's grenade (button 2):** unchanged: 4 pixels a frame, 18 frames between throws, a blast of up to 3 fighters. Holding button 2 throws about 2 a second.

Measured in the browser build by holding each button for 5 seconds: Keith 20 throws, Mick 10. Every row of the formation can still be hit by both, and quick taps and the pick still work.

**Unchanged**

- **Sound:** no change; the r42 tunes preview still applies.
- **Release name:** VAntAGE 1.13p1r49.

## 1.13p1r48 – New Exile logo

**Changed**

- **Title logo:** the blocky EXILE made of solid squares is replaced by a softer logo in the spirit of Galaga's: rounded, slanted letters with an orange outline, yellow fill and a pale highlight band. It is original artwork, drawn by `source/exile/logo.py` (round-capped strokes, slanted and reduced to pixels) and stored as 66 character tiles in codes the game wasn't using; code 0x10, which VAntAGE treats as blank on this board, is skipped. It is 23 tiles wide, centred, in the same place as before. Checked on the VAntAGE emulator and in the browser build.

**Unchanged**

- **Gameplay and sound:** no change; the r42 tunes preview still applies.
- **Release name:** VAntAGE 1.13p1r48.

## 1.13p1r47 – Grenades on a quick tap

**Fixed**

- **Quick taps threw nothing:** to tell a single press from a two-button pick, the game waited 6 frames before throwing a grenade, and a button let go before then was ignored. Any tap shorter than a tenth of a second (most taps) did nothing; in r43 to r45 the limit was 4 frames. Now a tap throws its grenade when the button is released. Tested with taps of 30, 50, 80 and 120 ms on each button: r46 threw only on the 120 ms tap, r47 throws on all of them. Holding a button still auto-fires, and pressing both still throws a pick.

**Unchanged**

- **Sound:** no change; the r42 tunes preview still applies.
- **Release name:** VAntAGE 1.13p1r47.

## 1.13p1r46 – Earlier Crossfire Hurricane

**Changed**

- **Crossfire Hurricane timing:** it now comes out 30 seconds after the formation has flown in on wave 1 (was 49), 2 seconds sooner each wave (was 3), and never later than 18 seconds from wave 7 on (was 24). With r45's grenades reaching every row, waves were often cleared before it appeared; now clearing a wave in time is a race. The 2,000 speed bonus follows the same deadline. Checked in the browser build: on wave 1 it appeared at frame 1,801 of the wave.

**Unchanged**

- **Sound:** no change; the r42 tunes preview still applies.
- **Release name:** VAntAGE 1.13p1r46.

## 1.13p1r45 – Exile grenade and pick fixes

**Fixed**

- **Grenades only hit the top row or two:** a grenade went off after 108 pixels, which from the top of the screen is about as far as the formation's front row, so the rows behind it could never be hit. Grenades now fly until they meet a fighter or leave the screen. They also fly a third faster (4 pixels a frame) and count as touching a fighter 3 pixels sooner at the sides, so the formation's sway doesn't carry a target out of the way during the longer flight.
- **Guitar pick sometimes did nothing on buttons 1 + 2:** grenade slots are shared, so with two grenades in the air (easy while holding a button, which auto-fires) the pick had no slot, and the attempt was latched until both buttons were let go. Now the pick takes over a grenade still in flight if it must, and a failed attempt keeps retrying while both are held. The window for pressing both together is 6 frames (a tenth of a second) instead of 4.

Tested in the browser build by clearing a column down to each row in turn: with r43 only the front row could be hit; with r45 Keith's and Mick's grenades hit all five. Holding button 1 then adding button 2 threw no pick in r43 and throws one now.

**Unchanged**

- **Sound:** no change; the r42 tunes preview still applies.
- **Release name:** VAntAGE 1.13p1r45.

## 1.13p1r44 – README revised

**Changed**

- **README:** trimmed from about 10,300 words to 5,200. Release-by-release history notes moved out (they're in this file), and repeated explanations were cut; every setting, control and instruction is still there.
- **Exile in the README:** a scoring section with the points for each fighter, the wave bonus (1,000 × the wave number, up to 9,000), the 2,000 speed bonus for clearing before the Crossfire Hurricane comes out, and an example showing that the escape tunnel earns no bonus. Its Crossfire Hurricane timing now gives the r41 values (49 seconds on wave 1, 3 less a wave, at least 24).
- **Credits:** VAntAGE is credited to its creator, Brian Lewis; version 1.13p1 is described as a later update by a contributor. The same wording is used in this file's overview and the game catalogue.

**Unchanged**

- **Game, emulator and sound:** no code changes apart from the release name; Exile's ROM set is the same as r43, so the r42 tunes preview still applies.
- **Release name:** VAntAGE 1.13p1r44.

## Settings by revision

These are the `vantage.cfg` settings that are new or changed in the Pi port, with the release that introduced or last changed each one. Every one can also be given for a single run as a command-line switch (`-name` / `-noname`, or `-name value`), which is not saved.

| Setting | Default now | Introduced | Last changed | What it does |
| --- | --- | --- | --- | --- |
| `vsync` | yes | original VAntAGE | r6 (made to work, default yes) | Tear-free picture at the screen's refresh; off automatically on non-60 Hz screens |
| `soundpace` | yes | r4 | r4 | Sound holds the game back to about 58.8 frames/s, as in DOS VAntAGE |
| `speed` | 100 | r3 | r4 (applies on top of soundpace) | Game speed in percent; also per game in the menu |
| `pacing` | 0 | r3 | r6 | 0 auto, 1 timer, 2 screen refresh |
| `autoskip` | yes | r2 | r3 (at most one picture skipped in a row) | Skip drawing late frames to keep speed |
| `soundcard` | 1 | original VAntAGE | r1 (1 = SDL audio, on by default) | 0 silent, 1 sound on |
| `rotdisplay` | 0 | r1 | r1 | Rotate the whole picture 0/90/180/270 |
| `aspect` | yes | r1 | r1 | 4:3 arcade shape (no = square pixels) |
| `smooth` | no | r1 | r1 | Bilinear filtering when scaling |
| `pixelperfect` | no | r1 | r1 | Integer scaling only |
| `fullscreen` | yes | r1 | r1 | Full screen (`-window` for a window) |
| `soundfilter` | 1 | r10 | r10 | Gentle 7.5 kHz low-pass like a cabinet's amplifier and speaker; 0 = off |
| `audiorate` | 48000 | r10 | r10 | Rate the sound device is opened at; the game's sound is converted to it with a high-quality filter |
| `scanlevel` | 25 | r14 | r14 | Scanline strength in percent when scanlines are on (25 light ... 100 black gaps) |
| `hiscore` | yes | r15 | r15 | Keep each game's high scores between sessions, in hi/\<game>.hi |
| `fourway` | yes | r17 | r17 | In 4-way maze games, when two directions are held only the newest counts |
| `turnassist` | 20 | r17 | r24 (0 to 50 scale instead of frames) | Turn assist in 4-way games, 0 to 50: how long a quick d-pad tap is remembered (0 = off, as the arcade; 20 = normal; 50 = most help) |
| `fourwayall` | no | r23 | r23 | 4-way in every game; the game menu sets it per game (Joystick: 4-way) |
| `attractsound` | yes | r39 | r39 | Sound in attract mode; `no` = silent until COIN or START, and again after 60 s without input; the game menu sets it for all games or per game |

All other original VAntAGE settings (`scanlines`, `throttle`, `frameskip`, `samplerate`, `vol`, `ror`, `rol`, `origrotate` and the rest) keep their original meaning. Since r3, none of them is saved when given on the command line.

## Setup notes found during testing

These are system settings, not software changes. They were found while testing r5 on the Pi Zero, and they matter as much as any release.

- **Use a 60 Hz display mode.** The Pi was set to 1920x1080 at 30 Hz in raspi-config, so only every other game frame could be shown. Setting 1280x720 at 60 Hz (raspi-config > Display) made play much smoother. Since r6, the game prints a warning when the screen isn't 60 Hz.
- **Monitor adaptive sync.** Turning off the monitor's adaptive sync was tried; the real cause turned out to be the 30 Hz raspi-config mode.
- **Measured result on the Pi Zero, Galaga, r5**: 58.70 frames/s against a target of 58.80, with the timer pacing the game and the GPU renderer (opengles2) in use.
- **Checking your own speed**: start a game from a terminal (for example `vantage galaga`), play, press Esc and read the `Game speed:` line, or press F11 during play.
