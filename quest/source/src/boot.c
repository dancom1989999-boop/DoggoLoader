// The small starter in Doggo's patched game (libdoggoboot.so). The game loads it by itself, because libmain.so asks for it.
// It starts every mod in DCIM/AoQMods/mods, as Treyo's AoQ-Modloader does, so mods made for that work too. Doggo Loader is in the game file as well: if it is not in the folder yet, it is put there, and from then on it updates itself.
#include "core.h"
#include "il2.h"
#include "inlineHook.h"
#include <android/log.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef CACHE
#define CACHE "/data/data/com.AoQ.AttackOnQuest/cache"
#endif
void say(const char *fmt, ...)
{
    static int lines;
    char s[400];
    va_list a;
    va_start(a, fmt);
    vsnprintf(s, sizeof s, fmt, a);
    va_end(a);
    __android_log_print(ANDROID_LOG_INFO, "DoggoBoot", "%s", s);
    FILE *f = lines < 200 ? fopen(OWN "start.txt", lines ? "a" : "w") : 0;
    if (!f) return;                                          // no storage yet: only in the log of the headset
    lines++;
    fprintf(f, "%s\n", s);
    fclose(f);
}
static int copy(const char *from, const char *to)
{
    char part[400], *b = malloc(1 << 16);
    snprintf(part, sizeof part, "%s.new", to);
    int in = open(from, O_RDONLY), out = in < 0 || !b ? -1 : open(part, O_CREAT | O_WRONLY | O_TRUNC, 0700), ok = out >= 0;
    ssize_t n = 0;
    while (ok && (n = read(in, b, 1 << 16)) > 0) for (ssize_t k = 0; ok && k < n; ) { ssize_t w = write(out, b + k, (size_t)(n - k)); if (w <= 0) ok = 0; else k += w; }
    if (n < 0) ok = 0;
    if (in >= 0) close(in);
    if (out >= 0 && close(out)) ok = 0;
    free(b);
    if (ok && !rename(part, to)) return 1;
    unlink(part);
    return 0;
}
/// Beside this library in the game: Doggo Loader as it came with the game.
static int packed(char *out, size_t n)
{
    Dl_info i;
    if (!dladdr((void *)packed, &i) || !i.dli_fname) return 0;
    snprintf(out, n, "%s", i.dli_fname);
    char *e = strrchr(out, '/');
    if (!e || (size_t)(e - out) + sizeof SELF + 1 > n) return 0;
    strcpy(e + 1, SELF);
    return !access(out, R_OK);
}
static int is_mod(const struct dirent *d) { size_t n = strlen(d->d_name); return n > 3 && !strcmp(d->d_name + n - 3, ".so") && *d->d_name != '.'; }
/// 1: done. 0: the storage can't be read yet, because the player has not allowed it.
static int load_mods(void)
{
    static int done;
    if (done) return 1;
    mkdir("/sdcard/DCIM", 0775); mkdir(BASE, 0755); mkdir(MODS, 0755);      // DCIM is not there yet on a headset that never took a picture
    DIR *d = opendir(MODS);
    if (!d) return 0;
    closedir(d);
    mkdir(OWN, 0755); mkdir(CONFIGS, 0755); mkdir(BASE "logs", 0755); mkdir(MODS "disabledmods", 0755);
    FILE *t = fopen(OWN "try.txt", "w");
    if (!t) return 0;
    fclose(t); remove(OWN "try.txt");
    done = 1;
    say("starting the mods");
    char mine[400];
    if (access(MODS SELF, R_OK) && packed(mine, sizeof mine)) say(copy(mine, MODS SELF) ? "Doggo Loader was put into the folder mods" : "Doggo Loader could not be put into the folder mods");
    mkdir(CACHE, 0771); mkdir(CACHE "/mods", 0755);
    if ((d = opendir(CACHE "/mods"))) {                      // the copies of last time
        struct dirent *e;
        while ((e = readdir(d))) if (*e->d_name != '.') { char p[500]; snprintf(p, sizeof p, CACHE "/mods/%.200s", e->d_name); unlink(p); }
        closedir(d);
    }
    struct dirent **all = 0;
    int n = scandir(MODS, &all, is_mod, alphasort);
    for (int i = 0; i < n; i++) {
        char from[500], to[500];
        struct stat st;
        snprintf(from, sizeof from, MODS "%.200s", all[i]->d_name);
        snprintf(to, sizeof to, CACHE "/mods/%.200s", all[i]->d_name);      // a library can't be started from the shared storage
        if (stat(from, &st) || !S_ISREG(st.st_mode)) say("%s is gone", all[i]->d_name);      // Doggo Loader starts first, and may have taken a broken one out
        else if (!copy(from, to)) say("%s could not be copied: %s", all[i]->d_name, strerror(errno));
        else if (!dlopen(to, RTLD_NOW)) say("%s did not start: %s", all[i]->d_name, dlerror());
        else say("%s started", all[i]->d_name);
        free(all[i]);
    }
    free(all);
    say("done");
    return 1;
}

static int put_before(void *code, void *mine, void *old) { return code && !registerInlineHook((uint32_t)(uintptr_t)code, (uint32_t)(uintptr_t)mine, (uint32_t **)old) && !inlineHook((uint32_t)(uintptr_t)code); }
/// The first time the player has to allow the storage while the game runs already: it is tried again and again until then.
static void (*old_hands)(void *, int, int, void *);
static void on_hands(void *self, int eyes, int hands, void *m)
{
    static int n;
    old_hands(self, eyes, hands, m);
    if (n >= 0 && n++ % 30 == 0 && load_mods()) n = -1;
}
static int (*old_init)(const char *);
static int on_init(const char *domain)
{
    int r = old_init(domain);
    if (load_mods()) return r;                               // before the first level, so that mods see all of it
    void *m = il2_init() ? il2_method(il2_class("", "OVRCameraRig"), "UpdateAnchors", 2, 0) : 0;
    say(m && put_before(*(void **)m, on_hands, &old_hands) ? "the storage is not allowed yet: waiting for it" : "the storage is not allowed yet. Allow it and start the game again");
    return r;
}
__attribute__((constructor, visibility("default"))) void doggo_boot(void)
{
    void *h = dlopen("libil2cpp.so", RTLD_NOW), *init = h ? dlsym(h, "il2cpp_init") : 0;
    if (!put_before(init, on_init, &old_init)) say("the game could not be prepared: no mods this time (%s)", h ? "il2cpp_init" : dlerror());
}
