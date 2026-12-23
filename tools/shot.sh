#!/bin/bash
# usage: shot.sh out_prefix "step1;step2;..."  steps: wait:N key:K hold:K:ms shot:name
ROM=${ROM:-3Dash.nds}
xvfb-run -a -s "-screen 0 640x800x24" bash -c '
/usr/games/desmume-cli --disable-sound --cpu-mode=0 '"$ROM"' >/tmp/dm.log 2>&1 &
sleep 4
WID=$(xdotool search --name DeSmuME | head -1)
IFS=";" read -ra ST <<< "'"$2"'"
for s in "${ST[@]}"; do
  case $s in
   wait:*) sleep ${s#wait:};;
   key:*) xdotool key --delay 80 ${s#key:};;
   hold:*) k=${s#hold:}; xdotool keydown ${k%%:*}; sleep ${k#*:}; xdotool keyup ${k%%:*};;
   click:*) IFS=: read -r _ cx cy <<< "$s"; xdotool mousemove $((192+cx)) $((400+cy)) mousedown 1; sleep 0.4; xdotool mouseup 1;;
   shot:*) import -window root /tmp/shots/'"$1"'_${s#shot:}.png;;
  esac
done
kill %1' 
