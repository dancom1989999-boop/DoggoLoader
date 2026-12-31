// The hook code needs this one; the Android NDK brings its own, other compilers for the Quest may not.
#if defined(__arm__) && defined(OWN_CLEAR_CACHE)
#include <unistd.h>
#include <sys/syscall.h>
__attribute__((visibility("hidden"))) void __clear_cache(void *from, void *to) { syscall(0x0f0002, from, to, 0); }
#endif
