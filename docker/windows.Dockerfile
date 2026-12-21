# Gera o Cais para Windows a partir do mesmo código. Uso: ./run.sh win
FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends g++-mingw-w64-x86-64-posix cmake make curl ca-certificates zip unzip && rm -rf /var/lib/apt/lists/*
WORKDIR /dep
RUN set -e; G=https://github.com; \
 for u in libsdl-org/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.tar.gz libsdl-org/SDL_ttf/releases/download/release-2.24.0/SDL2_ttf-devel-2.24.0-mingw.tar.gz libsdl-org/SDL_image/releases/download/release-2.8.12/SDL2_image-devel-2.8.12-mingw.tar.gz; do curl -fsSL $G/$u | tar xz; done; \
 curl -fsSLO https://curl.se/windows/dl-8.24.0_4/curl-8.24.0_4-win64-mingw.zip; unzip -q curl-*.zip; rm curl-*.zip; \
 curl -fsSL $G/akheron/jansson/releases/download/v2.14/jansson-2.14.tar.gz | tar xz; \
 curl -fsSL $G/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz | tar xz; \
 curl -fsSL $G/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.2/mbedtls-3.6.2.tar.bz2 -o m.tbz; apt-get update; apt-get install -y --no-install-recommends bzip2 python3; tar xjf m.tbz; rm m.tbz; \
 mkdir -p /win; for d in SDL2-* SDL2_*; do cp -r $d/x86_64-w64-mingw32/* /win/; done; cp -r curl-*/include curl-*/lib curl-*/bin /win/; \
 T="-DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc-posix -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres -DCMAKE_INSTALL_PREFIX=/win -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5"; \
 cmake -S jansson-2.14 -B bj $T -DJANSSON_BUILD_DOCS=OFF -DJANSSON_WITHOUT_TESTS=ON -DJANSSON_EXAMPLES=OFF; cmake --build bj -j4 --target install; \
 cmake -S mbedtls-3.6.2 -B bm $T -DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF; cmake --build bm -j4 --target install; \
 cd zlib-1.3.1; x86_64-w64-mingw32-gcc-posix -O2 -DNDEBUG -I. -Icontrib/minizip -c adler32.c crc32.c inffast.c inflate.c inftrees.c zutil.c contrib/minizip/unzip.c contrib/minizip/ioapi.c; \
 x86_64-w64-mingw32-ar rcs /win/lib/libunz.a *.o; mkdir -p /win/include/minizip; cp contrib/minizip/unzip.h contrib/minizip/ioapi.h /win/include/minizip/; cp zlib.h zconf.h /win/include/; rm -rf /dep/*
WORKDIR /w
