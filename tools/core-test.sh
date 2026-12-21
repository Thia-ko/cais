cd /w; mkdir -p /tmp/sd2/switch; export ASAN_OPTIONS=detect_leaks=0
g++ -w -std=c++17 -g -fsanitize=address,undefined tests/core-test.cpp source/core.cpp -o /tmp/t $(pkg-config --cflags --libs libcurl jansson minizip) -lmbedcrypto || exit 9
for a in unit resolve 2ship dock pd ghost fh2 nxe dusk; do (s=$(date +%s); timeout 75 setarch -R /tmp/t $a > /tmp/$a.log 2>&1; echo "fim $a $? $(($(date +%s)-s))s" >> /tmp/$a.log) & done; wait; head -c 6000 -q /tmp/*.log; find /tmp/sd2 -type f | head
