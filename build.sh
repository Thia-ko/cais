#!/bin/bash
# Roda dentro do contêiner (docker/Dockerfile). Uso: build.sh art | pc | nro | win
set -e
cd "$(dirname "$0")"; mkdir -p build romfs/art
case "$1" in
art)
  mkdir -p /usr/share/fonts/cais; cp romfs/fonts/*.ttf /usr/share/fonts/cais/; fc-cache -f
  ls build/svg/*.svg | xargs -P 6 -I{} sh -c 'rsvg-convert "$1" -o "build/$(basename "$1" .svg).png"' _ {}
  rm -f romfs/art/*
  for f in build/*_bg.png; do convert "$f" -quality 88 "romfs/art/$(basename "$f" .png).jpg"; done
  for f in build/svg/*.svg; do n=$(basename "$f" .svg); case "$n" in *_bg|icon);; *) convert "build/$n.png" -strip "romfs/art/$n.png";; esac; done
  convert build/icon.png -quality 92 icon.jpg ;;
pc)
  g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra source/*.cpp -o build/cais-pc $(pkg-config --cflags --libs sdl2 SDL2_ttf SDL2_image libcurl jansson minizip) -lmbedtls -lmbedcrypto ;;
nro)
  . /opt/devkitpro/switchvars.sh
  PC=/opt/devkitpro/portlibs/switch/bin/aarch64-none-elf-pkg-config
  ARCH="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE"
  for s in core main sound; do aarch64-none-elf-g++ $ARCH -std=gnu++17 -O2 -ffunction-sections -Wall -D__SWITCH__ -I/opt/devkitpro/libnx/include -I/opt/devkitpro/portlibs/switch/include $($PC --cflags sdl2 SDL2_ttf SDL2_image libcurl jansson minizip) -c source/$s.cpp -o build/$s.o & done; wait
  aarch64-none-elf-g++ -specs=/opt/devkitpro/libnx/switch.specs $ARCH build/core.o build/main.o build/sound.o -o build/Cais.elf -L/opt/devkitpro/libnx/lib -L/opt/devkitpro/portlibs/switch/lib -Wl,--gc-sections $($PC --static --libs SDL2_ttf SDL2_image sdl2 libcurl jansson minizip) -lmbedtls -lmbedx509 -lmbedcrypto -lnx
  nacptool --create "Cais" "Cais" "0.10.0" build/Cais.nacp
  elf2nro build/Cais.elf build/Cais.nro --icon=icon.jpg --nacp=build/Cais.nacp --romfsdir=romfs
  ls -l build/Cais.nro ;;
win)
  D=build/Cais-Windows; mkdir -p $D/romfs build/win
  printf '1 24 "app.manifest"\n' > build/win/app.rc
  printf '<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0"><application><windowsSettings><activeCodePage xmlns="http://schemas.microsoft.com/SMI/2019/WindowsSettings">UTF-8</activeCodePage></windowsSettings></application></assembly>' > build/win/app.manifest
  (cd build/win && x86_64-w64-mingw32-windres app.rc app.o)
  for s in core main sound; do x86_64-w64-mingw32-g++-posix -std=gnu++17 -O2 -Wall -I/win/include -I/win/include/SDL2 -c source/$s.cpp -o build/win/$s.o & done; wait
  x86_64-w64-mingw32-g++-posix build/win/*.o -o $D/Cais.exe -L/win/lib -lmingw32 -lSDL2main -lSDL2 -lSDL2_ttf -lSDL2_image -lcurl -ljansson -lunz -lmbedcrypto -lbcrypt -mwindows -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread
  cp /win/bin/{SDL2,SDL2_ttf,SDL2_image,libcurl-x64}.dll $D/; find /win/bin -iname 'libwebp*.dll' -exec cp {} $D/ \;
  cp -r romfs/. $D/romfs/; ls -l $D ;;
esac
