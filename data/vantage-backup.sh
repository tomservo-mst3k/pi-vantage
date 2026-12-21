#!/bin/sh
# vantage-backup.sh: back up and restore your pi-VAntAGE settings (0.4.2).
#
#   vantage-backup.sh backup FILE.tar.gz [--roms]   your settings, high scores, keymaps and pad setups (and ROMs with --roms)
#   vantage-backup.sh restore FILE.tar.gz           put them back (the current ones are saved first in backups/)
#   vantage-backup.sh list                          what a backup includes
#
# Used by the menu (System > Back up settings / Restore settings) and by install.sh, which makes a backup before every update.
# Run from the installed folder (/opt/vantage) or give VANTAGE_DIR.
SELF="$(cd "$(dirname "$0")" && pwd)/$(basename "$0")"
DIR="${VANTAGE_DIR:-$(dirname "$SELF")}"
cd "$DIR" || exit 1

# the files and folders that are yours (everything the installer never overwrites)
ITEMS="fe.cfg vantage.cfg joystick.cfg joypads gamecontrollerdb.txt gpio.cfg gpio-profiles gpio-games.cfg menu-hidden.cfg keys dips io hi"
OPTIONAL="roms"

present() { for i in "$@"; do [ -e "$i" ] && echo "$i"; done; }

case "$1" in
  list)
    present $ITEMS; echo "(and with --roms:) $OPTIONAL"
    ;;
  backup)
    OUT="$2"; [ -n "$OUT" ] || { echo "usage: $0 backup FILE.tar.gz [--roms]"; exit 2; }
    LIST="$(present $ITEMS)"
    [ "$3" = "--roms" ] && LIST="$LIST $(present $OPTIONAL)"
    [ -n "$(echo $LIST)" ] || { echo "nothing to back up yet"; exit 3; }
    mkdir -p "$(dirname "$OUT")" || exit 1
    # shellcheck disable=SC2086
    tar -czf "$OUT.part" $LIST 2>/dev/null && mv "$OUT.part" "$OUT" || { rm -f "$OUT.part"; echo "couldn't write $OUT"; exit 1; }
    echo "backed up to $OUT"
    ;;
  restore)
    IN="$2"; [ -f "$IN" ] || { echo "no such backup: $IN"; exit 2; }
    # only our own files, and nothing that leaves this folder
    tar -tzf "$IN" >/tmp/vantage-restore.$$ 2>/dev/null || { rm -f /tmp/vantage-restore.$$; echo "that isn't a backup file"; exit 1; }
    BAD=0
    while IFS= read -r p; do
      case "$p" in /*|*..*) BAD=1 ;; esac
      top="${p%%/*}"
      case " $ITEMS $OPTIONAL " in *" $top "*) ;; *) BAD=1 ;; esac
    done </tmp/vantage-restore.$$
    rm -f /tmp/vantage-restore.$$
    [ "$BAD" = 0 ] || { echo "that file isn't a pi-VAntAGE backup (or has files that aren't ours)"; exit 1; }
    sh "$SELF" backup "backups/vantage-backup-before-restore-$(date +%Y%m%d-%H%M%S).tar.gz" >/dev/null 2>&1
    tar -xzf "$IN" && echo "restored from $IN" || { echo "restore failed"; exit 1; }
    ;;
  *)
    echo "usage: $0 backup FILE.tar.gz [--roms] | restore FILE.tar.gz | list"; exit 2
    ;;
esac
