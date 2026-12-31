// What Android's libc has and this one has not, or has in another shape.
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>
int a_stat(const char *, void *) __asm__("stat"); int a_stat(const char *p, void *s) { return (int)syscall(SYS_stat64, p, s); }
void *a_readdir(DIR *) __asm__("readdir"); void *a_readdir(DIR *d) { return readdir64(d); }
int a_scandir(const char *, void *, void *, void *) __asm__("scandir"); int a_scandir(const char *p, void *l, void *f, void *c) { return scandir64(p, l, f, c); }
int a_alphasort(void *, void *) __asm__("alphasort"); int a_alphasort(void *a, void *b) { return alphasort64((void *)a, (void *)b); }
int *__errno(void) { return &errno; }
int cacheflush(long a, long b, long f) { return (int)syscall(0xf0002, a, b, f); }
long a_ptrace(int, ...) __asm__("ptrace"); long a_ptrace(int r, ...) { (void)r; errno = ENOSYS; return -1; }
int __android_log_print(int p, const char *t, const char *f, ...) { va_list a; va_start(a, f); printf("[%s] ", t); vprintf(f, a); puts(""); fflush(stdout); va_end(a); return p; }
#include <dlfcn.h>
void *a_dlopen(const char *, int) __asm__("dlopen"); void *a_dlopen(const char *p, int f) { static void *(*r)(const char *, int); if (!r) r = dlsym(RTLD_NEXT, "dlopen"); return r(p, (f & 1 ? 1 : 2) | (f & 4)); }      // Android has other numbers for the same things
