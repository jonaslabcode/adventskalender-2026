#!/bin/bash
# schreibt raspberry pi os lite auf die karte in disk7. aufruf: ./brennen.sh <erwartete groesse in bytes> <image.img.xz> bricht ab, wenn groesse oder geraet nicht passen.
set -e
DISK=disk7
IMG="${2:?pfad zum raspberry-pi-os-lite-image (.img.xz)}"
groesse=$(diskutil info $DISK | awk -F'[()]' '/Disk Size/{print $2}' | awk '{print $1}')
geraet=$(diskutil info $DISK | awk -F': *' '/Device \/ Media Name/{print $2}')
if [ "$groesse" != "${1:?erwartete groesse in bytes}" ] || [ "$geraet" != "TS5 Card Reader" ]; then
  echo "abbruch: $DISK ist nicht die erwartete karte ($geraet, $groesse bytes)"; exit 1
fi
diskutil unmountDisk /dev/$DISK
xz -dc "$IMG" | dd of=/dev/r$DISK bs=4m status=progress
sync
diskutil mountDisk /dev/$DISK || true
echo "fertig: image geschrieben"
