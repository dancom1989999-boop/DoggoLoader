// See mod.h
#include "mod.h"
#include "inlineHook.h"
#include <android/log.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef BASE
#define BASE "/sdcard/DCIM/AoQMods/"
#endif
static char id[64] = "mod", path[200];
static Setting *all;
static int count;
static void (*frame_)(void);

double seconds(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec * 1e-9; }

void say(const char *fmt, ...)
{
    static int lines;
    char s[500], p[200];
    va_list a;
    va_start(a, fmt);
    vsnprintf(s, sizeof s, fmt, a);
    va_end(a);
    __android_log_print(ANDROID_LOG_INFO, id, "%s", s);
    if (lines >= 1000) return;                               // a log that never ends fills the headset
    snprintf(p, sizeof p, BASE "logs/%s.txt", id);
    FILE *f = fopen(p, lines++ ? "a" : "w");
    if (!f) return;
    fprintf(f, "%s\n", s);
    fclose(f);
}

// ---- the two files that the loader reads ----

static void quoted(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        if (*s == '\n') fputs("\\n", f); else if ((unsigned char)*s >= 32) fputc(*s, f);
    }
    fputc('"', f);
}
/// First into another file, so that it is never there half.
static int finish(FILE *f, const char *part, const char *to)
{
    int ok = !ferror(f);
    if (fclose(f)) ok = 0;
    if (ok && !rename(part, to)) return 1;
    unlink(part);
    return 0;
}
static void card(const char *name, const char *version, const char *author, const char *about)
{
    char to[200], part[210];
    snprintf(to, sizeof to, BASE "modconfigs/%s.meta.json", id);
    snprintf(part, sizeof part, "%s.new", to);
    FILE *f = fopen(part, "w");
    if (!f) return;
    fputs("{\n  \"display_name\": ", f); quoted(f, name);
    fputs(",\n  \"version\": ", f); quoted(f, version);
    fputs(",\n  \"author\": ", f); quoted(f, author);
    fputs(",\n  \"description\": ", f); quoted(f, about);
    fputs("\n}\n", f);
    finish(f, part, to);
}
static void write_all(void)
{
    static const char *const kinds[] = { "bool", "int", "float", "string", "bool" };
    char part[210];
    snprintf(part, sizeof part, "%s.new", path);
    FILE *f = fopen(part, "w");
    if (!f) return;
    fputs("{\n  \"entries\": [\n", f);
    for (int i = 0; i < count; i++) {
        const Setting *s = &all[i];
        fputs("    {\"key\": ", f); quoted(f, s->key);
        fprintf(f, ", \"type\": \"%s\", \"value\": ", kinds[s->kind]);
        if (s->kind == A_TEXT) quoted(f, s->now); else fputs(s->now, f);
        fputs(", \"description\": ", f); quoted(f, s->about);
        fprintf(f, "}%s\n", i < count - 1 ? "," : "");
    }
    fputs("  ]\n}\n", f);
    finish(f, part, path);
}

/// The text that starts at this quote, without its quotes. Returns what comes after it.
static const char *word(const char *s, char *out, size_t n)
{
    size_t k = 0;
    for (s++; *s && *s != '"'; s++) {
        char c = *s;
        if (c == '\\' && s[1]) { c = *++s; if (c == 'n') c = '\n'; }
        if (k + 1 < n) out[k++] = c;
    }
    out[k] = 0;
    return *s ? s + 1 : s;
}
static const char *after(const char *s, const char *what) { while (isspace((unsigned char)*s)) s++; while (*what && *s == *what) { s++; while (isspace((unsigned char)*s)) s++; what++; } return s; }
static void read_all(void)
{
    FILE *f = fopen(path, "r");
    if (!f) return;
    static char b[32768];
    size_t n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    b[n] = 0;
    char key[80] = "", name[40], now[200];
    int have = 0;
    for (const char *s = b; *s; ) {                          // each { } between the [ ] is one setting: its key and its value, whichever comes first
        if (*s == '{') { *key = 0; have = 0; s++; continue; }
        if (*s == '}') {
            for (int i = 0; i < count && have && *key; i++) if (!strcmp(all[i].key, key)) snprintf(all[i].now, sizeof all[i].now, "%s", now);
            s++; *key = 0; have = 0; continue;
        }
        if (*s != '"') { s++; continue; }
        s = after(word(s, name, sizeof name), ":");
        if (*s == '"') { char v[200]; s = word(s, v, sizeof v); if (!strcmp(name, "key")) snprintf(key, sizeof key, "%s", v); else if (!strcmp(name, "value")) { strcpy(now, v); have = 1; } }
        else if (!strcmp(name, "value")) { size_t k = 0; while (*s && !strchr(",}] \r\n\t", *s) && k < sizeof now - 1) now[k++] = *s++; now[k] = 0; have = k > 0; }
    }
}
static void first_values(void)
{
    for (int i = 0; i < count; i++) {
        Setting *s = &all[i];
        if (s->kind == A_TEXT) snprintf(s->now, sizeof s->now, "%s", s->text);
        else if (s->kind == A_SWITCH || s->kind == A_BUTTON) strcpy(s->now, s->number ? "true" : "false");
        else if (s->kind == A_WHOLE) snprintf(s->now, sizeof s->now, "%.0f", s->number);
        else { snprintf(s->now, sizeof s->now, "%.6g", s->number); if (!strpbrk(s->now, ".e")) strcat(s->now, ".0"); }
    }
}
/// A text where a number has to be, or the other way round, would break the file.
static void mend(void)
{
    for (int i = 0; i < count; i++) {
        Setting *s = &all[i];
        char *end;
        int on_off = !strcmp(s->now, "true") || !strcmp(s->now, "false");
        if (s->kind == A_TEXT) continue;
        if (s->kind == A_SWITCH || s->kind == A_BUTTON) { if (!on_off) strcpy(s->now, s->number ? "true" : "false"); }
        else if (!isfinite(strtod(s->now, &end)) || end == s->now || *end) snprintf(s->now, sizeof s->now, "%.6g", s->number);
    }
}
static Setting *of(const char *key)
{
    for (int i = 0; i < count; i++) if (!strcmp(all[i].key, key)) return &all[i];
    say("there is no setting %s", key);
    return 0;
}
double number(const char *key) { const Setting *s = of(key); return !s ? 0 : !strcmp(s->now, "true") ? 1 : !strcmp(s->now, "false") ? 0 : strtod(s->now, 0); }
const char *text(const char *key) { const Setting *s = of(key); return s ? s->now : ""; }
int pressed(const char *key)
{
    Setting *s = of(key);
    if (!s || strcmp(s->now, "true")) return 0;
    read_all(); mend();                                      // not over something that was changed a moment ago
    strcpy(s->now, "false");                                 // the loader sees that it is done
    write_all();
    return 1;
}

// ---- the game ----

void *engine(const char *name) { void *f = il2_engine(name); if (!f) say("Unity does not have %s here", name); return f; }

/// What is shorter than three steps can't be hooked: what comes after it would be broken.
static int long_enough(const void *code)
{
#if defined(__arm__)
    const uint32_t *w = code;
    if ((uintptr_t)code & 1) return 1;
    if (w[0] == 0xE51FF004) return 1;                        // another mod was here first. Its jump can be gone around
    for (int i = 0; i < 3; i++) {
        uint32_t c = w[i];
        if ((c >> 24) == 0xEA || (c & 0x0FFFFFF0) == 0x012FFF10 || (c & 0x0E108000) == 0x08108000 || (c & 0x0F7FF000) == 0x051FF000 || (c & 0x0FFFF000) == 0x01A0F000) return i > 2;
    }
#else
    (void)code;
#endif
    return 1;
}
int hook(void *klass, const char *name, int args, void *mine, void *old)
{
    void *m = klass ? il2_method(klass, name, args, 0) : 0, *code = m ? *(void **)m : 0;
    if (!code) { say("NOT hooked: %s is not there", name); return 0; }
    if (!long_enough(code)) { say("NOT hooked: %s is too short", name); return 0; }
    int e = registerInlineHook((uint32_t)(uintptr_t)code, (uint32_t)(uintptr_t)mine, (uint32_t **)old);
    if (!e) e = inlineHook((uint32_t)(uintptr_t)code);
    if (e) say("NOT hooked: %s (error %d)", name, e);
    return !e;
}

int level_is_new(void)
{
    static void *scene;
    static int looked, now;
    static double next;
    if (seconds() < next) return 0;
    next = seconds() + .5;
    if (!looked) { looked = 1; scene = il2_method(il2_class("UnityEngine.SceneManagement", "SceneManager"), "GetActiveScene", 0, 0); }
    void *o = scene ? il2_call(scene, 0, 0) : 0;
    int is = o ? UNBOX(o, int32_t) : 0;                      // every level has another number each time it starts
    if (!is || is == now) return 0;
    now = is;
    return 1;
}

static void (*old_update)(void *, void *);
static void on_update(void *self, void *m)
{
    static double next;
    old_update(self, m);
    if (seconds() >= next) { next = seconds() + .25; read_all(); mend(); }      // what the player changed in the menu
    frame_();
}

void mod_main(const char *file, const char *name, const char *version, const char *author, const char *about, Setting *s, int n, void (*start)(void), void (*frame)(void))
{
    const char *from = !strncmp(file, "lib", 3) ? file + 3 : file;
    size_t k = strlen(from);
    if (k > 3 && !strcmp(from + k - 3, ".so")) k -= 3;
    snprintf(id, sizeof id, "%.*s", (int)k, from);
    snprintf(path, sizeof path, BASE "modconfigs/%s.json", id);
    mkdir(BASE "modconfigs", 0755); mkdir(BASE "logs", 0755);
    all = s; count = n; frame_ = frame;
    say("%s %s", name, version);
    card(name, version, author, about);
    first_values(); read_all(); mend();
    for (int i = 0; i < n; i++) if (s[i].kind == A_BUTTON) strcpy(s[i].now, "false");      // nothing is pressed by itself at the start
    write_all();                                             // with the settings that are new in this version
    if (!il2_init()) { say("the game can't be reached"); return; }
    start();
    hook(il2_class("", "OVRManager"), "Update", 0, on_update, &old_update);
}
