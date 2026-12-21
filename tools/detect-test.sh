#!/bin/bash
# Port instalado por outro app, ajustes de overclock e preset gráfico
cd /w; export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ASAN_OPTIONS=detect_leaks=0 CAIS_SYSCLK=1 E=/tmp/e
mkdir -p $E/switch/jogos/oot $E/switch/outro $E/config/cais/capas
cp build/teste-nro/shipwright.nro $E/switch/jogos/oot/; cp build/teste-nro/shipwright.nro $E/switch/outro/MKDD-NX.nro
echo '{"CVars":{"gSettings":{"VsyncEnabled":1}},"Window":{"Width":1280}}' > $E/switch/jogos/oot/shipofharkinian.json
CAIS_ROOT=$E CAIS_SCRIPT="a,idle,down,down,a,a,down,a,a,b,b,a,idle,up,up,up,a" timeout 70 setarch -R ./build/cais-pc; echo "1 rc $?"
echo "--- config do port"; cat $E/switch/jogos/oot/shipofharkinian.json; echo; ls $E/switch/jogos/oot; echo "--- ajustes"; cat $E/config/cais/ajustes.json; ls $E/config/cais
CAIS_ROOT=$E CAIS_SCRIPT="r,a,idle" timeout 40 setarch -R ./build/cais-pc; echo "2 rc $?"; ls $E/config/cais
