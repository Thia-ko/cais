#!/bin/bash
# Saves, cópia, restauração e as duas formas de remover um port instalado por outro app
cd /w; export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ASAN_OPTIONS=detect_leaks=0 https_proxy=http://127.0.0.1:9 E=/tmp/e
prep() { rm -rf $E; mkdir -p $E/switch/jogos/oot/Save $E/config/cais/capas; cp build/teste-nro/shipwright.nro $E/switch/jogos/oot/
  echo save1 > $E/switch/jogos/oot/Save/file1.sav; echo '{}' > $E/switch/jogos/oot/shipofharkinian.json; echo jogo > $E/switch/jogos/oot/oot.o2r; }
prep
CAIS_ROOT=$E CAIS_SCRIPT="r,r,wait:4,a,wait:4,a,wait:4,down,a,a,wait:4,b,wait:4,down,down,a,wait:4,a,wait:4,wait:4" timeout -k 5 80 setarch -R ./build/cais-pc | grep -vE '^(down|up|idle) ' | cut -c1-120; echo "1 rc $?"
echo "--- depois de manter dados:"; find $E/switch | sort; echo "--- cópias:"; find $E/config/cais/saves -type f | sort
prep
CAIS_ROOT=$E CAIS_SCRIPT="r,wait:4,a,wait:4,down,down,a,wait:4,y,wait:4,wait:4" timeout -k 5 60 setarch -R ./build/cais-pc | grep -vE '^(down|up|idle) ' | cut -c1-120; echo "2 rc $?"
echo "--- depois de apagar tudo:"; find $E/switch | sort
