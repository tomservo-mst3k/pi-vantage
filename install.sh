#!/bin/bash
# VAntAGE for Raspberry Pi - installer
#
#   ./install.sh                 install to /opt/vantage for the current user
#   ./install.sh --autostart     ...and start the game menu on boot (console, no desktop needed)
#   ./install.sh --build         compile from source instead of using the prebuilt binaries
#   ./install.sh --uninstall-autostart
#
# Prebuilt binaries are for 32-bit Raspberry Pi OS (armhf: Pi Zero/Zero W/1/2/3/4).
# On 64-bit Raspberry Pi OS (Pi Zero 2 W, 3, 4, 5) or a PC the installer builds from source.
set -e
DEST=/opt/vantage
SRC="$(cd "$(dirname "$0")" && pwd)"
USER_NAME="${SUDO_USER:-$USER}"
AUTOSTART=0; BUILD=0
for a in "$@"; do
  case "$a" in
    --autostart) AUTOSTART=1 ;;
    --build) BUILD=1 ;;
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

echo "== installing packages"
sudo apt-get update -qq
if [ $BUILD = 1 ]; then
  sudo apt-get install -y build-essential libsdl2-dev zlib1g-dev
else
  sudo apt-get install -y libsdl2-2.0-0 || sudo apt-get install -y libsdl2-2.0-0t64
fi
# smooth TrueType text in the game menu (optional: it falls back to VAntAGE's 8x8 font)
sudo apt-get install -y libsdl2-ttf-2.0-0 fonts-dejavu-core || sudo apt-get install -y libsdl2-ttf-2.0-0t64 fonts-dejavu-core || true
# screenshot downloads (Arcade Database) and JPEG pictures in snaps/ (optional)
sudo apt-get install -y curl || true
sudo apt-get install -y libsdl2-image-2.0-0 || sudo apt-get install -y libsdl2-image-2.0-0t64 || true

sudo mkdir -p "$DEST"
# everything in it belongs to the user who runs the menu (r11: recursive -
# folders made by an earlier run under sudo stopped screenshots being saved)
sudo chown -R "$USER_NAME": "$DEST"

# data: never overwrite the user's ROMs or settings
for d in roms sounds dips keys io precalc snapshot snaps hi; do
  mkdir -p "$DEST/$d"
  [ -e "$DEST/$d/README.txt" ] || cp "$SRC/data/$d/README.txt" "$DEST/$d/" 2>/dev/null || true
done
# r38: Exile, the original game written for this port, ships with its ROM set
# (r39: always refreshed, since each release may update it; it's not a user file)
cp "$SRC/data/roms/exile.zip" "$DEST/roms/" 2>/dev/null || true
# Exile's screenshot is ours, so always refresh it (r56); your own F12 screenshots in snapshot/ still take priority
cp "$SRC/data/snaps/exile.png" "$DEST/snaps/" 2>/dev/null || true
rm -f "$DEST/snaps/exile.ppm"
cp "$SRC/data/vantage.fnt" "$SRC/data/vantage-games.txt" "$SRC/data/vantage-snaps.txt" "$SRC/data/hiscore.dat" "$SRC/VANTAGE.DOC" "$DEST/"
[ -e "$DEST/vantage.cfg" ] || cp "$SRC/data/vantage.cfg" "$DEST/"
# upgrading from r5 or earlier: VSync now works and is on by default
if [ -e "$DEST/vantage.cfg" ] && ! grep -q "VAntAGE 1\.13p1r\([6-9]\|[1-9][0-9]\)" "$DEST/vantage.cfg"; then
  sed -i 's/^vsync=no/vsync=yes/' "$DEST/vantage.cfg"
fi
cp "$SRC/README.md" "$SRC/RELEASE-HISTORY.md" "$DEST/" 2>/dev/null || true

if [ $BUILD = 1 ]; then
  echo "== building from source (takes ~15-20 minutes on a Pi Zero)"
  rm -rf /tmp/vantage-build && cp -r "$SRC/source" /tmp/vantage-build
  EXTRA=""; [ "$ARCH" = armhf ] && grep -q "ARMv6\|armv6" /proc/cpuinfo && EXTRA="PI=1"
  make -C /tmp/vantage-build -j"$(nproc)" $EXTRA
  cp /tmp/vantage-build/src/vantage /tmp/vantage-build/frontend/vantage-menu "$DEST/"
else
  cp "$SRC/bin/vantage" "$SRC/bin/vantage-menu" "$DEST/"
  rc=0; (cd "$DEST" && ./vantage -listdata >/dev/null 2>&1) || rc=$?
  if [ $rc -gt 1 ]; then
    echo "!! the prebuilt binary does not run on this system (code $rc) - rerun: ./install.sh --build"; exit 1
  fi
fi
chmod +x "$DEST/vantage" "$DEST/vantage-menu"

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
echo "$USER_NAME ALL=(root) NOPASSWD: /sbin/poweroff, /sbin/reboot, /usr/sbin/poweroff, /usr/sbin/reboot" | sudo tee /etc/sudoers.d/vantage-menu >/dev/null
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
