# pi-VAntAGE – Release History

Raspberry Pi port of Brian Lewis's VAntAGE 1.13p1. Builds r1 to r62 were test builds leading to 0.1. The only official public releases are 0.1, 0.2, 0.4, 0.4.1 and 0.5. Version 0.3 was internal-only and not publicly released.

| Release | Date | Note |
| --- | --- | --- |
| 0.5 | 21 Dec 2026 | Original games: Kung Wow, TKO Tommy and Exile. Controls: gamepads work with no setup; joystick and buttons can be wired to the GPIO locations with an on-screen setup, keymap profiles, a shift key and an Input test. System menu: new *System volume* (0 to 11, 4 by default), Wi-Fi on / off with a Wi-Fi symbol on the main screen, Raspberry Pi settings (raspi-config) driven by the pad, a screensaver with a display-off (sleep) style, menu sounds, safe USB stick eject, back up / restore, and Remote access (an HTTPS page with a PIN for screen captures, ROM sets, samples, backups, logs and the GPIO setup). Logs and diagnostics are written to `logs/` automatically. No prebuilt binaries are shipped; `./install.sh` builds on the Pi and `./install.sh --pcbuild` makes a PC build only when asked |
| 0.4.1 | 16 Dec 2026 | Minor update. The menu now asks whether you want to configure an unrecognized joystick. No other system or emulator changes. |
| 0.4 | 13 Dec 2026 | TKO Tommy, an original boxing game on 1943 hardware: an endless ladder of opponents, each with his own game plan, who move, evade and get more aggressive every lap; charged super punch (hold Coin, press B1); high scores. Trackball support: one-button play in TKO Tommy, player 1 movement in every game |
| 0.3 (internal only) | 12 Dec 2026 | Unreleased |
| 0.2 | 12 Dec 2026 | Emulator settings (vantage.cfg) in the System menu; kiosk mode; 8-way joystick by default; smoother d-pad turning; installer removes unneeded packages; volume and 4-way settings fixed |
| 0.1 | 11 Dec 2026 | First numbered release, on GitHub; new Keith and Mick ships; Exile in a browser |
| r62 | 11 Dec 2026 | Exile released under GPL-3.0-or-later |
| r2–r61 | 11 Dec 2026 | Pre-release general game improvements and revisions |
| r1 | 28 Nov 2026 | Initial port, menu and installer |
