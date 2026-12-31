# The real Quest files, on a pretend ARM processor with a pretend game. $1: arm or thumb, how the pretend game is built
set -e; cd "$(dirname "$0")/../.."; D=/tmp/dlqarm; rm -rf $D /sdcard/DCIM/AoQMods /data/data/com.AoQ.AttackOnQuest; mkdir -p $D /data/data/com.AoQ.AttackOnQuest /sdcard/DCIM
C="arm-linux-gnueabi-gcc -march=armv7-a -mfpu=neon -mfloat-abi=softfp -w -O1 -g -fPIC -m${1:-thumb}"
$C -shared -Wl,-soname,libc.so,--no-as-needed tests/arm/shim.c -o $D/libc.so -lm
for l in m dl log; do echo | $C -x c -shared -Wl,-soname,lib$l.so,--no-as-needed - -o $D/lib$l.so -x none $D/libc.so -lm; done
$C -shared -Wl,-soname,libil2cpp.so tests/arm/il2cpp.c -o $D/libil2cpp.so
$C -shared -Wl,-soname,libmain.so,--no-as-needed -x c /dev/null -o $D/libmain.so -x none; patchelf --add-needed libdoggoboot.so $D/libmain.so
cp out/libdoggoboot.so out/libdoggo_loader.so $D/
$C tests/arm/game.c -o $D/game -Wl,--no-as-needed $D/libc.so -Wl,-rpath-link,$D
[ -n "$BEFORE" ] && eval "$BEFORE"
timeout 200 qemu-arm -L /usr/arm-linux-gnueabi -E LD_LIBRARY_PATH=$D $D/game ${2:+"$2"}; echo "exit $?"
find /sdcard/DCIM/AoQMods /data/data/com.AoQ.AttackOnQuest -type f | xargs ls -l
