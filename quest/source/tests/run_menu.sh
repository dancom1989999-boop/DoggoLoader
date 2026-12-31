set -e; cd "$(dirname "$0")/.."; mkdir -p /tmp/dlqp; rm -f /tmp/dlqp/* /tmp/mt
gcc -std=gnu17 -O1 -g -fsanitize=address,undefined -DPICTURES -w -Itests -DSRC='"src"' -DBASE='"/tmp/dlqm/"' tests/menu_test.c src/get.c src/core.c tests/board_dump.c -lm -lpthread -o /tmp/mt
ASAN_OPTIONS=detect_leaks=0 timeout 250 /tmp/mt
