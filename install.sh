#!/bin/bash
# VAntAGE for Raspberry Pi - installer
#
#   ./install.sh                 install to /opt/vantage for the current user
#   ./install.sh --autostart     ...and start the game menu on boot (console, no desktop needed)
#   ./install.sh --build         compile from source (this is what the installer does; there are no prebuilt binaries in 0.4.4.4)
#   ./install.sh --pcbuild       build the programs for a PC (x86) into bin-pc/ and stop: nothing is installed
#   ./install.sh --remove-build-tools   with the prebuilt binaries: let apt remove the compiler
#                                and SDL headers an earlier --build installed (kept if anything
#                                else needs them)
#   ./install.sh --no-autoremove leave packages that are no longer needed alone
#   ./install.sh --uninstall-autostart
#
# Packages: the installer remembers which packages it installed itself (in
# /opt/vantage/.installed-packages). When one is no longer needed - the build
# tools after switching back to the prebuilt binaries - it is handed back to
# apt, and "apt-get autoremove" removes it and anything else no longer needed.
# Packages you installed yourself are never removed.
#
# Prebuilt binaries are for 32-bit Raspberry Pi OS (armhf: Pi Zero/Zero W/1/2/3/4).
# On 64-bit Raspberry Pi OS (Pi Zero 2 W, 3, 4, 5) or a PC the installer builds from source.
set -e
DEST=/opt/vantage
SRC="$(cd "$(dirname "$0")" && pwd)"
USER_NAME="${SUDO_USER:-$USER}"
AUTOSTART=0; PCBUILD=0; BUILD=1; RMBUILD=0; AUTOREMOVE=1 # rebuild for revised mouse action mapping
BUILD_PKGS="build-essential libsdl2-dev zlib1g-dev libssl-dev"
for a in "$@"; do
  case "$a" in
    --autostart) AUTOSTART=1 ;;
    --build) BUILD=1 ;;
    --pcbuild) PCBUILD=1 ;;
    --remove-build-tools) RMBUILD=1 ;;
    --no-autoremove) AUTOREMOVE=0 ;;
    --uninstall-autostart)
      # (vantage-fe.service: the same service's name before r33)
      sudo systemctl disable --now vantage-menu.service vantage-fe.service 2>/dev/null || true
      sudo rm -f /etc/systemd/system/vantage-menu.service /etc/systemd/system/vantage-fe.service
      sudo systemctl enable getty@tty1.service 2>/dev/null || true
      echo "Autostart removed."; exit 0 ;;
    *) echo "unknown option $a"; exit 1 ;;
  esac
done

ARCH=$(dpkg --print-architecture 2>/dev/null || uname -m)
echo "== VAntAGE installer (architecture: $ARCH, user: $USER_NAME)"
[ "$ARCH" = armhf ] || BUILD=1

# 0.4.4.4: a PC build, only when asked for. It goes into bin-pc/ and nothing is installed, so it can't be mistaken for the Pi's programs.
if [ $PCBUILD = 1 ]; then
  echo "== building for this PC (nothing is installed)"
  sudo apt-get install -y $BUILD_PKGS
  rm -rf /tmp/vantage-pcbuild && cp -r "$SRC/source" /tmp/vantage-pcbuild
  make -C /tmp/vantage-pcbuild -j"$(nproc)" >/tmp/vantage-pcbuild.log 2>&1 || { echo "!! build failed, see /tmp/vantage-pcbuild.log" >&2; exit 1; }
  mkdir -p "$SRC/bin-pc"
  cp /tmp/vantage-pcbuild/src/vantage /tmp/vantage-pcbuild/frontend/vantage-menu /tmp/vantage-pcbuild/gpio/vantage-gpio "$SRC/bin-pc/"
  rm -rf /tmp/vantage-pcbuild
  echo "== done: $SRC/bin-pc/ (vantage, vantage-menu, vantage-gpio; run them from a folder that has your roms/ and data files)"
  exit 0
fi

sudo mkdir -p "$DEST"
sudo mkdir -p "$DEST/logs" && sudo chown "$USER_NAME": "$DEST/logs"   # 0.4.6.6: all logs live here

# 0.4.2: before anything is replaced, keep a copy of your settings, keymaps, pad setups and high scores (the newest 5 are kept)
if [ -e "$DEST/vantage.cfg" ] || [ -e "$DEST/fe.cfg" ] || [ -d "$DEST/hi" ]; then
  sudo mkdir -p "$DEST/backups" && sudo chown "$USER_NAME": "$DEST/backups"
  BK="$DEST/backups/vantage-backup-pre-update-$(date +%Y%m%d-%H%M%S).tar.gz"
  if VANTAGE_DIR="$DEST" sh "$SRC/data/vantage-backup.sh" backup "$BK" >/dev/null 2>&1; then
    echo "== settings backed up to $BK"
    ls -1t "$DEST"/backups/vantage-backup-pre-update-*.tar.gz 2>/dev/null | tail -n +6 | while read -r old; do rm -f "$old"; done
  fi
fi
STATE="$DEST/.installed-packages"     # packages this installer put on the system
installed() { dpkg-query -W -f='${Status}' "$1" 2>/dev/null | grep -q "install ok installed"; }
# want NAME [OTHER NAME...]: install the first that works (newer Raspberry Pi OS
# names some libraries ...t64); nothing to do if one is already there.
# Only a package this installer installs is remembered as its own.
want() {
  local p
  for p in "$@"; do installed "$p" && return 0; done
  for p in "$@"; do
    if sudo apt-get install -y "$p"; then
      grep -qsx "$p" "$STATE" || echo "$p" | sudo tee -a "$STATE" >/dev/null
      return 0
    fi
  done
  return 1
}

echo "== installing packages"
sudo apt-get update -qq
if [ $BUILD = 1 ]; then
  for p in $BUILD_PKGS; do want "$p"; done
else
  want libsdl2-2.0-0 libsdl2-2.0-0t64
fi
# smooth TrueType text in the game menu (optional: it falls back to VAntAGE's 8x8 font)
want libsdl2-ttf-2.0-0 libsdl2-ttf-2.0-0t64 || true
want fonts-dejavu-core || true
# screenshot downloads (Arcade Database) and JPEG pictures in snaps/ (optional)
want curl || true
want libsdl2-image-2.0-0 libsdl2-image-2.0-0t64 || true

# packages no longer needed: with the prebuilt binaries the build tools aren't,
# so the ones this installer added (or all of them, with --remove-build-tools)
# go back to apt as "automatic" - autoremove then removes them unless
# something else on the system still uses them
if [ $BUILD = 0 ]; then
  for p in $BUILD_PKGS; do
    if installed "$p" && { [ $RMBUILD = 1 ] || grep -qsx "$p" "$STATE"; }; then
      sudo apt-mark auto "$p" >/dev/null && echo "   $p is no longer needed by VAntAGE"
      [ -e "$STATE" ] && sudo sed -i "/^$p\$/d" "$STATE"
    fi
  done
fi
if [ $AUTOREMOVE = 1 ]; then
  echo "== removing packages that are no longer needed"
  sudo apt-get autoremove -y
fi

# everything in it belongs to the user who runs the menu (r11: recursive -
# folders made by an earlier run under sudo stopped screenshots being saved)
sudo chown -R "$USER_NAME": "$DEST"

# data: never overwrite the user's ROMs or settings
for d in roms sounds dips keys io precalc snapshot snaps hi capture; do
  mkdir -p "$DEST/$d"
  [ -e "$DEST/$d/README.txt" ] || cp "$SRC/data/$d/README.txt" "$DEST/$d/" 2>/dev/null || true
done
# r38: Exile, the original game written for this port, ships with its ROM set
# (r39: always refreshed, since each release may update it; it's not a user file)
cp "$SRC/data/roms/exile.zip" "$DEST/roms/" 2>/dev/null || true
# 0.4: so does TKO Tommy
cp "$SRC/data/roms/tkotommy.zip" "$DEST/roms/" 2>/dev/null || true
# 0.4.4: and Kung Wow
cp "$SRC/data/roms/kungwow.zip" "$DEST/roms/" 2>/dev/null || true
rm -f "$DEST/roms/ringside.zip" "$DEST/snaps/ringside.png"   # its name in the 0.4 test builds
# Exile's screenshot is ours, so always refresh it (r56); your own F12 screenshots in snapshot/ still take priority
cp "$SRC/data/snaps/exile.png" "$SRC/data/snaps/tkotommy.png" "$SRC/data/snaps/kungwow.png" "$DEST/snaps/" 2>/dev/null || true
rm -f "$DEST/snaps/exile.ppm"
cp "$SRC/data/vantage.fnt" "$SRC/data/vantage-games.txt" "$SRC/data/vantage-snaps.txt" "$SRC/data/hiscore.dat" "$SRC/VANTAGE.DOC" "$DEST/"
[ -e "$DEST/vantage.cfg" ] || cp "$SRC/data/vantage.cfg" "$DEST/"
# 0.4.2: extra pad mappings for SELECT / START / GUIDE (yours to edit: never overwritten)
[ -e "$DEST/gamecontrollerdb.txt" ] || cp "$SRC/data/gamecontrollerdb.txt" "$DEST/" 2>/dev/null || true
# 0.4.2: joystick and buttons wired to the GPIO locations (yours to edit: never overwritten)
[ -e "$DEST/gpio.cfg" ] || cp "$SRC/data/gpio.cfg" "$DEST/" 2>/dev/null || true
cp "$SRC/data/gpio-config.html" "$SRC/data/remote.html" "$DEST/" 2>/dev/null || true
cp "$SRC/data/vantage-backup.sh" "$DEST/" 2>/dev/null && chmod +x "$DEST/vantage-backup.sh"
# upgrading from r5 or earlier: VSync now works and is on by default
if [ -e "$DEST/vantage.cfg" ] && ! grep -q "VAntAGE 1\.13p1r\([6-9]\|[1-9][0-9]\)" "$DEST/vantage.cfg"; then
  sed -i 's/^vsync=no/vsync=yes/' "$DEST/vantage.cfg"
fi
cp "$SRC/README.md" "$SRC/RELEASE-HISTORY.md" "$DEST/" 2>/dev/null || true

if [ $BUILD = 1 ]; then
  echo "== building from source (takes ~15-20 minutes on a Pi Zero)"
  rm -rf /tmp/vantage-build && cp -r "$SRC/source" /tmp/vantage-build
  EXTRA=""; [ "$ARCH" = armhf ] && grep -q "ARMv6\|armv6" /proc/cpuinfo && EXTRA="PI=1"
  sudo mkdir -p "$DEST/logs" && sudo chown "$USER_NAME": "$DEST/logs"
  BUILD_LOG="$DEST/logs/build.log"
  JOBS="$(nproc)"
  echo "make -C /tmp/vantage-build -j$JOBS $EXTRA"
  if make -C /tmp/vantage-build -j"$JOBS" $EXTRA >"$BUILD_LOG" 2>&1; then
    cp /tmp/vantage-build/src/vantage /tmp/vantage-build/frontend/vantage-menu "$DEST/"
    cp /tmp/vantage-build/gpio/vantage-gpio "$DEST/"
    echo "== build complete"
  else
    rc=$?
    echo "!! build failed (exit $rc). See $BUILD_LOG" >&2
    exit "$rc"
  fi
  rm -rf /tmp/vantage-build
else
  cp "$SRC/bin/vantage" "$SRC/bin/vantage-menu" "$DEST/"
  rc=0; (cd "$DEST" && ./vantage -listdata >/dev/null 2>&1) || rc=$?
  if [ $rc -gt 1 ]; then
    echo "!! the prebuilt binary does not run on this system (code $rc) - rerun: ./install.sh --build"; exit 1
  fi
fi
chmod +x "$DEST/vantage" "$DEST/vantage-menu"

# 0.4.2: the GPIO joystick service. It does nothing until gpio.cfg says enabled=yes.
if [ -x "$DEST/vantage-gpio" ] && [ -d /run/systemd/system ]; then
  sudo tee /etc/systemd/system/vantage-gpio.service >/dev/null <<EOT
[Unit]
Description=VAntAGE joystick and buttons on the GPIO locations
After=systemd-modules-load.service

[Service]
ExecStartPre=-/sbin/modprobe uinput
ExecStart=$DEST/vantage-gpio -c $DEST/gpio.cfg
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
EOT
  sudo systemctl daemon-reload
  sudo systemctl enable vantage-gpio.service >/dev/null 2>&1 || true
  # a change to gpio.cfg on a reinstall takes effect now
  sudo systemctl try-restart vantage-gpio.service 2>/dev/null || true
fi

# r33: the menu program was called vantage-fe before; tidy up an older install,
# only now that the new menu is in place. If the old one started on boot, the
# new one does too (the running menu, if any, carries on until the next boot).
if [ -e /etc/systemd/system/vantage-fe.service ]; then
  if systemctl is-enabled vantage-fe.service >/dev/null 2>&1; then AUTOSTART=1; fi
  sudo systemctl disable vantage-fe.service 2>/dev/null || true
  sudo rm -f /etc/systemd/system/vantage-fe.service
  echo "== the menu is now called vantage-menu: old vantage-fe boot service replaced"
fi
rm -f "$DEST/vantage-fe"
sudo rm -f /etc/sudoers.d/vantage-fe

# permissions for the console display, input devices and sound
sudo usermod -aG video,input,audio,render "$USER_NAME" 2>/dev/null || sudo usermod -aG video,input,audio "$USER_NAME"

# convenience launchers
sudo tee /usr/local/bin/vantage >/dev/null <<EOT
#!/bin/sh
cd $DEST && exec ./vantage "\$@"
EOT
sudo tee /usr/local/bin/vantage-menu >/dev/null <<EOT
#!/bin/sh
exec $DEST/vantage-menu $DEST
EOT
sudo chmod +x /usr/local/bin/vantage /usr/local/bin/vantage-menu

# desktop menu entry (Games > VAntAGE) and a desktop icon, for Raspberry Pi OS Desktop
USER_HOME=$(getent passwd "$USER_NAME" | cut -d: -f6)
if [ -n "$USER_HOME" ]; then
  mkdir -p "$USER_HOME/.local/share/applications"
  cat > "$USER_HOME/.local/share/applications/vantage.desktop" <<EOT
[Desktop Entry]
Type=Application
Name=VAntAGE Arcade
Comment=Vertical arcade game emulator - game menu
Exec=/usr/local/bin/vantage-menu
Terminal=false
Categories=Game;ArcadeGame;
EOT
  [ -d "$USER_HOME/Desktop" ] && cp "$USER_HOME/.local/share/applications/vantage.desktop" "$USER_HOME/Desktop/" && chmod +x "$USER_HOME/Desktop/vantage.desktop"
  chown -R "$USER_NAME": "$USER_HOME/.local/share/applications" 2>/dev/null || true
fi

# allow the menu's Reboot / Shut down items
echo "$USER_NAME ALL=(root) NOPASSWD: /sbin/poweroff, /sbin/reboot, /usr/sbin/poweroff, /usr/sbin/reboot, /bin/systemctl restart vantage-gpio.service, /bin/systemctl stop vantage-gpio.service, /usr/bin/systemctl restart vantage-gpio.service, /usr/bin/systemctl stop vantage-gpio.service, /usr/bin/raspi-config, /usr/sbin/rfkill, /sbin/rfkill, /usr/bin/rfkill, /usr/bin/umount, /bin/umount, /usr/sbin/umount, /sbin/umount" | sudo tee /etc/sudoers.d/vantage-menu >/dev/null
sudo chmod 440 /etc/sudoers.d/vantage-menu

if [ $AUTOSTART = 1 ]; then
  echo "== enabling the game menu on boot (tty1)"
  sudo tee /etc/systemd/system/vantage-menu.service >/dev/null <<EOT
[Unit]
Description=VAntAGE arcade game menu
After=systemd-user-sessions.service sound.target
Conflicts=getty@tty1.service

[Service]
User=$USER_NAME
WorkingDirectory=$DEST
ExecStart=$DEST/vantage-menu $DEST
Restart=on-failure
RestartSec=2
# Exit to Linux (a clean exit): give tty1 back to the login prompt
ExecStopPost=+/bin/sh -c '[ "\$SERVICE_RESULT" = success ] && systemctl --no-block start getty@tty1.service || true'
TTYPath=/dev/tty1
StandardInput=tty
StandardOutput=journal
StandardError=journal
Environment=SDL_VIDEODRIVER=kmsdrm

[Install]
WantedBy=multi-user.target
EOT
  sudo systemctl daemon-reload
  sudo systemctl disable getty@tty1.service 2>/dev/null || true
  sudo systemctl enable vantage-menu.service
  if systemctl get-default | grep -q graphical; then
    echo "   note: the desktop is the boot target. For the console menu run:"
    echo "         sudo systemctl set-default multi-user.target"
  fi
fi

if ! grep -qs "^dtoverlay=vc4-kms-v3d\|^dtoverlay=vc4-fkms-v3d" /boot/firmware/config.txt /boot/config.txt; then
  echo "   note: enable the KMS graphics driver for full-screen output:"
  echo "         add 'dtoverlay=vc4-kms-v3d' to /boot/firmware/config.txt (or /boot/config.txt)"
fi

echo
echo "== done. Copy your ROM zips to $DEST/roms, then run 'vantage-menu'"
echo "   (log out and back in first so the new group memberships apply)."
[ $AUTOSTART = 1 ] && echo "   The menu will start on boot. Reboot when ready."
exit 0
