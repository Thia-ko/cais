#!/bin/bash
# Telas e instalação real em um cartão SD simulado
cd /w; export SDL_VIDEODRIVER=dummy ASAN_OPTIONS=detect_leaks=0 CAIS_ROOT=/tmp/sd; mkdir -p $CAIS_ROOT/switch build/shots
( export CAIS_SCRIPT="shot:build/shots/home.bmp,right,right,r,shot:build/shots/nintendo.bmp,r,r,r,r,shot:build/shots/s2.bmp,a,shot:build/shots/guia.bmp"; ./build/cais-pc ) >build/shots/ui.txt 2>&1 &
( export CAIS_SCRIPT="a,idle,shot:build/shots/soh.bmp,a,wait:300,shot:build/shots/baixando.bmp,idle,shot:build/shots/instalado.bmp,b,shot:build/shots/home2.bmp,a,idle,right,a,shot:build/shots/confirma.bmp"; ./build/cais-pc ) >build/shots/inst.txt 2>&1 &
wait; cat build/shots/*.txt | tail -40
find $CAIS_ROOT -type f | xargs ls -l; cat $CAIS_ROOT/config/cais/installed/soh.json
touch $CAIS_ROOT/switch/soh/oot.o2r
CAIS_SCRIPT="r,l,l,a,idle,right,a,a,idle" ./build/cais-pc 2>&1 | tail -4; echo "depois de remover:"; find $CAIS_ROOT
cd build/shots; for f in *.bmp; do convert $f ${f%.bmp}.png; done; rm *.bmp; montage home.png nintendo.png soh.png guia.png baixando.png instalado.png s2.png confirma.png -tile 2x -geometry 960x540+6+6 all.jpg
