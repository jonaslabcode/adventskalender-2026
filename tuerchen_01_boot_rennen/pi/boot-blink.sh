#!/bin/bash
# boot-rennen: act-led im selben muster wie der esp (150 an, 150 aus, 150 an, 800 aus)
LED=/sys/class/leds/ACT
[ -d "$LED" ] || LED=/sys/class/leds/led0
echo none > "$LED/trigger"
# messwert fuer jonas: kernel-uptime beim start des musters (+ firmware-zeit vor dem kernel)
echo "$(date '+%F %T') muster_start_uptime=$(cut -d' ' -f1 /proc/uptime)s" >> /boot/firmware/boot_zeit.txt
( sleep 45; systemd-analyze >> /boot/firmware/boot_zeit.txt 2>&1; sync ) &
while true; do
  echo 1 > "$LED/brightness"; sleep 0.15
  echo 0 > "$LED/brightness"; sleep 0.15
  echo 1 > "$LED/brightness"; sleep 0.15
  echo 0 > "$LED/brightness"; sleep 0.8
done
