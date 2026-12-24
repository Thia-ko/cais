#!/bin/bash
# Navegação com verificação de memória, em três partes que rodam juntas, mais uma sem internet
cd /w; export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ASAN_OPTIONS=detect_leaks=0
new() { mkdir -p $1/switch/smw $1/config/cais/capas; touch $1/switch/smw/smw.nro; }
run() { new /tmp/$1; CAIS_ROOT=/tmp/$1 CAIS_SCRIPT="$2" timeout 150 setarch -R ./build/cais-pc > /tmp/$1.log 2>&1; echo "$1 rc $? último: $(tail -n 1 /tmp/$1.log | cut -c1-60)"; }
new /tmp/a; D=/tmp/a/config/cais/capas; convert -size 900x1200 plasma:orange-purple $D/2ship.jpg; echo lixo > $D/dusk.png; head -c 9000000 /dev/zero > $D/tmc.png
run a "capas,down,down,a,idle,down,down,a,b,b,b" &
run b "capas,x,down,a,b,down,down,a,a,b,l,r,r,r,r,r,a,a,b,b" &
run c "capas,busca,a,b,b,y,minus,minus,r,r,r,r,r,r,r,r,r,down,down,a,idle,b" &
https_proxy=http://127.0.0.1:9 run d "capas,down,y,capas,a,idle,b" &
wait; grep -lE 'ERROR|runtime error' /tmp/?.log; echo "capas: $(ls /tmp/a/config/cais/cache | wc -l)"
