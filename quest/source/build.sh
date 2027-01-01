#!/bin/bash
# Without the Android NDK: clang, the headers of Android's own C library (platform_bionic), and empty stand-ins for the libraries that are on the headset.
set -e
cd "$(dirname "$0")"; B=${BIONIC:-/home/claude/bionic}; O=${1:-out}; mkdir -p $O/stub
T="--target=armv7a-linux-androideabi21 -mfloat-abi=softfp -mfpu=neon -nostdlib"
F="$T -std=gnu17 -O2 -fPIC -fvisibility=hidden -funwind-tables -DOWN_CLEAR_CACHE -nostdinc -isystem $(clang -print-resource-dir)/include -isystem $B/libc/include -isystem $B/libc/kernel/uapi -isystem $B/libc/kernel/uapi/asm-arm -isystem $B/libc/kernel/android/uapi -isystem $O/log -DSRC=\"src\" -Wall -Wextra -Wno-unused-parameter -Wno-format-truncation -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Wno-nullability-completeness"
mkdir -p $O/log/android; echo 'int __android_log_print(int, const char *, const char *, ...); enum { ANDROID_LOG_INFO = 4, ANDROID_LOG_ERROR = 6 };' > $O/log/android/log.h
make() { local out=$1; shift; local o=(); for c in "$@"; do clang $F -c src/$c.c -o $O/$c.o; o+=($O/$c.o); done
  : > $O/stub/n.s; for l in c m dl log; do clang $T -shared -Wl,-soname,lib$l.so -fuse-ld=lld -o $O/stub/lib$l.so $O/stub/n.s; done
  clang $T -shared -fuse-ld=lld -Wl,-soname,$out,-Bsymbolic,-z,now,--build-id,--hash-style=both,-z,max-page-size=4096,--unresolved-symbols=ignore-all -o $O/$out "${o[@]}" -L$O/stub -Wl,--no-as-needed -lc -lm -ldl -llog; llvm-strip $O/$out 2>/dev/null || true; }
make libdoggo_loader.so loader menu button get core game board il2 inlineHook relocate arm_cache
make libdoggoboot.so boot il2 inlineHook relocate arm_cache
ls -l $O/*.so
# A helper of the compiler that the headset does not have: then the mod would not start there
if nm -D --undefined-only $O/*.so 2>/dev/null | grep -E "__aeabi_(u?idiv|u?ldiv|idivmod|uidivmod|[dfl]2|[dfl](add|sub|mul|div|cmp)|ui2|i2)|__(u?div|u?mod)[sd]i3"; then echo "THE HEADSET DOES NOT HAVE THIS"; exit 1; fi
