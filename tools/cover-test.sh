#!/bin/bash
# Capas baixadas, capa do usuário por cima, arquivos ruins, sem internet e recarga
cd /w; export SDL_VIDEODRIVER=dummy ASAN_OPTIONS=detect_leaks=0 CAIS_ROOT=/tmp/c; D=$CAIS_ROOT/config/cais/capas; mkdir -p $D $CAIS_ROOT/switch build/shots
convert -size 900x1200 plasma:orange-purple $D/2ship.jpg; echo lixo > $D/dusk.png; head -c 9000000 /dev/zero > $D/tmc.png
S=build/shots
CAIS_SCRIPT="capas,shot:$S/c1.bmp,right,right,right,shot:$S/c2.bmp,a,shot:$S/c3.bmp,b,r,shot:$S/c4.bmp,r,shot:$S/c5.bmp,r,shot:$S/c6.bmp,r,shot:$S/c7.bmp,r,shot:$S/c8.bmp,y,capas" setarch -R ./build/cais-pc; echo "rc $?"
ls -l $CAIS_ROOT/config/cais/cache | awk '{print $5,$9}'
export CAIS_ROOT=/tmp/off; mkdir -p /tmp/off/switch; https_proxy=http://127.0.0.1:9 CAIS_SCRIPT="capas,right,y,capas" setarch -R ./build/cais-pc; echo "sem internet rc $?"; ls /tmp/off/config/cais/cache
cd $S; for i in 1 2 3 4 5 6 7 8; do convert c$i.bmp c$i.png; done; montage c?.png -tile 2x -geometry 960x540+6+6 capas.jpg; rm c?.bmp
