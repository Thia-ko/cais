#!/bin/bash
# Navegação com verificação de memória: capas baixadas, capa do usuário, arquivos ruins, busca e sem internet
cd /w; export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ASAN_OPTIONS=detect_leaks=0
new() { mkdir -p $1/switch $1/config/cais/capas; }
A=/tmp/a; new $A; D=$A/config/cais/capas; convert -size 900x1200 plasma:orange-purple $D/2ship.jpg; echo lixo > $D/dusk.png; head -c 9000000 /dev/zero > $D/tmc.png; mkdir -p $A/switch/smw; touch $A/switch/smw/smw.nro
CAIS_ROOT=$A CAIS_SCRIPT="capas,down,wait:200,down,a,idle,b,l,r,r,wait:200,down,r,r,r,r,r,r,r,r,down,down,x,wait:200,a,b,b,minus,minus,y,up" timeout 70 setarch -R ./build/cais-pc > /tmp/1.log 2>&1 & P1=$!
C=/tmp/c; new $C
https_proxy=http://127.0.0.1:9 CAIS_ROOT=$C CAIS_SCRIPT="capas,down,y,capas,a,idle,b" timeout 60 setarch -R ./build/cais-pc > /tmp/3.log 2>&1 & P3=$!
wait $P1; echo "navegação rc $?"; wait $P3; echo "sem internet rc $?"
grep -hE 'ERROR|runtime error' /tmp/?.log; cat /tmp/1.log | tail -32; tail -n 3 /tmp/3.log; echo "capas: $(ls $A/config/cais/cache | wc -l)"
