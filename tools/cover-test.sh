#!/bin/bash
# Capas do usuário: PNG transparente, JPG enorme, arquivo corrompido, fundo e recarga
cd /w; export SDL_VIDEODRIVER=dummy ASAN_OPTIONS=detect_leaks=0 CAIS_ROOT=/tmp/c; D=$CAIS_ROOT/config/cais/capas; mkdir -p $D $CAIS_ROOT/switch build/shots
convert -size 1000x1000 gradient:red-blue $D/soh.png
convert -size 3000x4000 plasma:orange-purple $D/2ship.jpg
convert -size 300x600 xc:none -fill lime -draw "circle 150,300 150,150" $D/oot3d.png
echo lixo > $D/dusk.png; head -c 9000000 /dev/zero > $D/tmc.png
convert -size 1920x1080 plasma:cyan-green $D/soh_fundo.jpg
CAIS_SCRIPT="shot:build/shots/c1.bmp,a,shot:build/shots/c2.bmp,b,right,shot:build/shots/c3.bmp" setarch -R ./build/cais-pc; echo "rc $?"
rm $D/soh.png $D/soh_fundo.jpg; CAIS_SCRIPT="y,shot:build/shots/c4.bmp" setarch -R ./build/cais-pc; echo "rc $?"; head -8 $D/LEIA-ME.txt; ls $D
cd build/shots; for i in 1 2 3 4; do convert c$i.bmp c$i.png; done; montage c1.png c2.png c3.png c4.png -tile 2x -geometry 960x540+6+6 capas.jpg; rm c?.bmp
