#include "core.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

void say(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

int same(const char *a, const char *b) { return !strcasecmp(a, b); }
int newer(const char *a, const char *b)
{
    int x[4] = { 0 }, y[4] = { 0 };
    if (sscanf(a, "%d.%d.%d.%d", x, x + 1, x + 2, x + 3) < 2) return 0;
    if (sscanf(b, "%d.%d.%d.%d", y, y + 1, y + 2, y + 3) < 2) return 0;
    for (int i = 0; i < 4; i++) if (x[i] != y[i]) return x[i] > y[i];
    return 0;
}
static int ends(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a > b && !strcmp(s + a - b, e); }
int good_name(const char *f)
{
    size_t n = strlen(f);
    if (n < 4 || n > 60 || strstr(f, "..") || !isalnum((unsigned char)*f)) return 0;
    for (const char *c = f; *c; c++) if (!isalnum((unsigned char)*c) && !strchr("._-", *c)) return 0;
    return ends(f, ".so") || ends(f, ".pak");
}
static int there(const char *p) { struct stat s; return !stat(p, &s) && S_ISREG(s.st_mode); }

// ---- SHA-256 ----

static uint32_t rot(uint32_t v, int n) { return v >> n | v << (32 - n); }
static void block(uint32_t *h, const unsigned char *p)
{
    static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
    uint32_t w[64], v[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (rot(w[i - 15], 7) ^ rot(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (rot(w[i - 2], 17) ^ rot(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(v, h, 32);
    for (int i = 0; i < 64; i++) {
        uint32_t a = v[7] + (rot(v[4], 6) ^ rot(v[4], 11) ^ rot(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i], b = (rot(v[0], 2) ^ rot(v[0], 13) ^ rot(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 28);
        v[4] += a; v[0] = a + b;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
}
void sha_file(const char *path, char *hex)
{
    uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    *hex = 0;
    unsigned char *b = malloc((1 << 16) + 128);
    FILE *f = b ? fopen(path, "rb") : 0;
    if (!f) { free(b); return; }
    uint64_t all = 0;
    size_t n, have = 0;
    while ((n = fread(b + have, 1, (1 << 16) - have, f)) > 0) {
        have += n; all += n;
        size_t i = 0;
        for (; i + 64 <= have; i += 64) block(h, b + i);
        memmove(b, b + i, have - i);
        have -= i;
    }
    int bad = ferror(f);
    fclose(f);
    b[have++] = 0x80;
    while (have % 64 != 56) b[have++] = 0;
    for (int i = 0; i < 8; i++) b[have++] = (unsigned char)(all * 8 >> (56 - i * 8));
    for (size_t i = 0; i < have; i += 64) block(h, b + i);
    free(b);
    if (!bad) for (int i = 0; i < 8; i++) sprintf(hex + i * 8, "%08x", h[i]);
}

// ---- the mod list ----

/// < and > would be read as tags by the menu.
static void plain(char *to, size_t n, const char *s, size_t len)
{
    size_t k = 0;
    for (size_t i = 0; i < len && s[i] && k + 1 < n; i++) { unsigned char c = (unsigned char)s[i]; if (c == '<' || c == '>') continue; to[k++] = c < 32 ? ' ' : (char)c; }
    while (k && (to[k - 1] & 0xC0) == 0x80 && len > n) k--;   // not half a letter at the end
    while (k && to[k - 1] == ' ') k--;
    to[k] = 0;
}
static const char *wrong(const Item *i)
{
    if (!good_name(i->file)) return "its file name is not allowed";
    if (!*i->name) return "it has no name";
    int a, b;
    if (sscanf(i->version, "%d.%d", &a, &b) != 2) return "its version is not a number like 1.2.3";
    if (strncmp(i->url, "https://", 8) || strlen(i->url) > 290) return "its download is not an https address";
    if (strlen(i->sha) != 64 || strspn(i->sha, "0123456789abcdef") != 64) return "its sha256 is missing";
    if (i->size < 1000 || i->size > 300000000u) return "its size is missing or too big";
    return 0;
}
int list_read(const char *t, Item *out, int most, char *trouble, size_t tn)
{
    int n = 0;
    Item now;
    int has = 0;
    if (tn) *trouble = 0;
    memset(&now, 0, sizeof now);
    for (;;) {
        size_t len = strcspn(t, "\r\n");
        const char *s = t, *e = t + len;
        while (s < e && isspace((unsigned char)*s)) s++;
        while (e > s && isspace((unsigned char)e[-1])) e--;
        int last = !t[len], head = e - s > 2 && *s == '[' && e[-1] == ']';
        if ((head || last) && has) {
            const char *w = wrong(&now);
            for (int i = 0; i < n && !w; i++) if (same(out[i].file, now.file)) w = "it is in the list twice";
            if (!w && n < most) out[n++] = now; else if (w && tn && !*trouble) snprintf(trouble, tn, "%s: %s", *now.name ? now.name : now.file, w);
            has = 0;
        }
        if (head) { memset(&now, 0, sizeof now); plain(now.file, sizeof now.file, s + 1, (size_t)(e - s) - 2); has = 1; }
        const char *eq = !head && has && s < e && *s != '#' ? memchr(s, '=', (size_t)(e - s)) : 0;
        if (eq) {
            char key[16];
            const char *v = eq + 1;
            size_t kl = (size_t)(eq - s);
            while (kl && s[kl - 1] == ' ') kl--;
            while (v < e && *v == ' ') v++;
            if (kl < sizeof key) {
                memcpy(key, s, kl); key[kl] = 0;
                size_t vl = (size_t)(e - v);
#define F(k, f) if (same(key, k)) plain(now.f, sizeof now.f, v, vl)
                F("name", name); F("author", author); F("about", about); F("news", news); F("version", version); F("url", url); F("needs", needs);
                if (same(key, "sha256")) { plain(now.sha, sizeof now.sha, v, vl); for (char *c = now.sha; *c; c++) *c = (char)tolower((unsigned char)*c); }
                if (same(key, "size")) now.size = (unsigned)strtoul(v, 0, 10);
                if (same(key, "comes")) now.comes = vl == 3 && !strncasecmp(v, "yes", 3) && (!strncmp(now.file, "libdoggo", 8) || !strncmp(now.file, "doggo", 5));      // comes the first time, and then asks about new versions itself
                if (same(key, "kept")) now.kept = vl == 3 && !strncasecmp(v, "yes", 3) && (!strncmp(now.file, "libdoggo", 8) || !strncmp(now.file, "doggo", 5));
#undef F
            }
        }
        if (last) return n;
        t += len + 1;
    }
}

// ---- small files ----

static char *read_all(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char *b = malloc(65537);
    size_t k = b ? fread(b, 1, 65536, f) : 0;
    int whole = b && k < 65536 && !ferror(f);
    fclose(f);
    if (!whole) { free(b); return 0; }
    b[k] = 0;
    if (n) *n = k;
    return b;
}
/// First beside it and then in its place, so that it is never half there.
static int write_all(const char *path, const char *a, size_t an, const char *b, size_t bn, const char *c, size_t cn)
{
    char t[400];
    snprintf(t, sizeof t, "%s.tmp", path);
    FILE *f = fopen(t, "wb");
    if (!f) return 0;
    int ok = fwrite(a, 1, an, f) == an && fwrite(b, 1, bn, f) == bn && fwrite(c, 1, cn, f) == cn;
    ok = !fflush(f) && ok;
    if (ok) fsync(fileno(f));
    ok = !fclose(f) && ok;
    if (ok && !rename(t, path)) return 1;
    remove(t);
    return 0;
}

// ---- settings: modconfigs/<name>.json, as Treyo's loader has them ----

static void config_path(const char *file, const char *end, char *out, size_t n)
{
    char s[64];
    snprintf(s, sizeof s, "%s", strncmp(file, "lib", 3) ? file : file + 3);
    if (ends(s, ".so")) s[strlen(s) - 3] = 0;
    snprintf(out, n, CONFIGS "%s%s", s, end);
}
/// The end of the JSON text that starts at this quote.
static const char *past(const char *s) { for (s++; *s && *s != '"'; s++) if (*s == '\\' && s[1]) s++; return *s ? s + 1 : s; }
static void words(const char *s, char *out, size_t n)
{
    size_t k = 0;
    for (s++; *s && *s != '"' && k + 1 < n; s++) {
        char c = *s;
        if (c == '\\' && s[1]) { c = *++s; if (c == 'n' || c == 't' || c == 'r') c = ' '; else if (c == 'u') { unsigned u = 0; sscanf(s + 1, "%4x", &u); int q = 0; while (q < 4 && s[1] && s[1] != '"') { s++; q++; } c = u < 128 && u >= 32 ? (char)u : '?'; } }
        out[k++] = c;
    }
    out[k] = 0;
}
/// The next { .. } from here, with what stands in it under these names: where each value begins and ends.
typedef struct { const char *at[4], *to[4]; } Entry;
static const char *next_entry(const char *s, Entry *e)
{
    static const char *const want[4] = { "key", "type", "value", "description" };
    while (*s && *s != '{') { if (*s == ']') return 0; s = *s == '"' ? past(s) : s + 1; }
    if (!*s) return 0;
    memset(e, 0, sizeof *e);
    for (s++; *s && *s != '}'; ) {
        if (*s != '"') { s++; continue; }
        char name[32];
        words(s, name, sizeof name);
        s = past(s);
        while (isspace((unsigned char)*s)) s++;
        if (*s != ':') continue;
        for (s++; isspace((unsigned char)*s); s++) ;
        const char *from = s;
        if (*s == '"') s = past(s);
        else { int deep = 0; for (; *s && !(deep == 0 && (*s == ',' || *s == '}')); ) { if (*s == '"') { s = past(s); continue; } if (*s == '[' || *s == '{') deep++; if (*s == ']' || *s == '}') deep--; s++; } }
        const char *to = s;
        while (to > from && isspace((unsigned char)to[-1])) to--;
        for (int i = 0; i < 4; i++) if (!strcmp(name, want[i])) { e->at[i] = from; e->to[i] = to; }
    }
    return *s ? s + 1 : s;
}
static const char *entries_of(const char *s) { const char *p = strstr(s, "\"entries\""); p = p ? strchr(p, '[') : 0; return p ? p + 1 : 0; }
static int setting_of(const Entry *e, Setting *o)
{
    memset(o, 0, sizeof *o);
    if (!e->at[0] || *e->at[0] != '"' || !e->at[2]) return 0;
    char type[16] = "";
    words(e->at[0], o->key, sizeof o->key);
    if (e->at[1] && *e->at[1] == '"') words(e->at[1], type, sizeof type);
    if (e->at[3] && *e->at[3] == '"') { char a[200]; words(e->at[3], a, sizeof a); plain(o->about, sizeof o->about, a, strlen(a)); }
    const char *v = e->at[2];
    if (*v == '"') { o->kind = V_TEXT; words(v, o->text, sizeof o->text); return 1; }
    size_t n = (size_t)(e->to[2] - v);
    if (n >= sizeof o->text) return 0;
    memcpy(o->text, v, n); o->text[n] = 0;
    if (!strcmp(o->text, "true") || !strcmp(o->text, "false") || !strcmp(type, "bool")) { o->kind = V_BOOL; o->num = *v == 't' || atof(o->text) != 0; return 1; }
    char *end;
    o->num = strtod(o->text, &end);
    if (end == o->text) return 0;
    o->kind = !strcmp(type, "int") ? V_INT : V_FLOAT;
    return 1;
}
int settings_read(const char *file, Setting *out, int most)
{
    char p[300];
    config_path(file, ".json", p, sizeof p);
    char *b = read_all(p, 0);
    int n = 0;
    Entry e;
    for (const char *s = b ? entries_of(b) : 0; s && n < most && (s = next_entry(s, &e)); ) if (setting_of(&e, &out[n])) n++;
    free(b);
    return n;
}
static int has_words(const char *s, const char *words)
{
    for (; *s; s++) { size_t i = 0; while (words[i] && tolower((unsigned char)s[i]) == words[i]) i++; if (!words[i]) return 1; }
    return 0;
}
int setting_presses(const Setting *s)
{
    static const char *says[] = { "(button", "button:", "resets itself", "resets to false", "sets itself back", "switches itself off", "turns itself off" };
    size_t n = strlen(s->key);
    if (s->kind != V_BOOL) return 0;
    if (n > 3 && !strcmp(s->key + n - 3, "Now")) return 1;
    if (!strncmp(s->about, "A button", 8)) return 1;
    for (size_t i = 0; i < sizeof says / sizeof *says; i++) if (has_words(s->about, says[i])) return 1;
    return 0;
}
int setting_get(const char *file, const char *key, Setting *out)
{
    static Setting all[40];
    int n = settings_read(file, all, 40);
    for (int i = 0; i < n; i++) if (!strcmp(all[i].key, key)) { *out = all[i]; return 1; }
    return 0;
}
int setting_put(const char *file, const char *key, const char *value)
{
    char p[300];
    size_t all;
    config_path(file, ".json", p, sizeof p);
    char *b = read_all(p, &all);
    int ok = 0;
    Entry e;
    Setting o;
    for (const char *s = b ? entries_of(b) : 0; s && (s = next_entry(s, &e)); )
        if (setting_of(&e, &o) && !strcmp(o.key, key)) { ok = write_all(p, b, (size_t)(e.at[2] - b), value, strlen(value), e.to[2], all - (size_t)(e.to[2] - b)); break; }
    free(b);
    return ok;
}
int setting_text(const char *file, const char *key, const char *t)
{
    char v[420] = "\"";
    size_t k = 1;
    for (; *t && k < sizeof v - 4; t++) { if (*t == '"' || *t == '\\') v[k++] = '\\'; if ((unsigned char)*t >= 32) v[k++] = *t; }
    v[k++] = '"'; v[k] = 0;
    return setting_put(file, key, v);
}

// ---- the mods that are here ----

const char *off_folder(void)
{
    static char s[300];
    Setting o;
    const char *n = setting_get("libaoqmodmanager.so", "DisabledModsFolder", &o) && o.kind == V_TEXT && *o.text && !strpbrk(o.text, "/\\") && !strstr(o.text, "..") ? o.text : "disabledmods";
    snprintf(s, sizeof s, MODS "%s/", n);
    return s;
}
static void meta(Mod *m)
{
    char p[300], v[240];
    config_path(m->file, ".meta.json", p, sizeof p);
    char *b = read_all(p, 0);
    static const char *const want[4] = { "\"display_name\"", "\"version\"", "\"author\"", "\"description\"" };
    char *to[4] = { m->name, m->version, m->author, m->about };
    const size_t room[4] = { sizeof m->name, sizeof m->version, sizeof m->author, sizeof m->about };
    for (int i = 0; i < 4 && b; i++) {
        char *s = strstr(b, want[i]);
        if (!s) continue;
        for (s += strlen(want[i]); isspace((unsigned char)*s) || *s == ':'; s++) ;
        if (*s == '"') { words(s, v, sizeof v); plain(to[i], room[i], v, strlen(v)); }
    }
    free(b);
    if (!*m->name && !strcmp(m->file, LEVELING)) strcpy(m->name, "DoggoLeveling");
    if (!*m->name) { snprintf(m->name, sizeof m->name, "%.40s", strncmp(m->file, "lib", 3) ? m->file : m->file + 3); if (ends(m->name, ".so")) m->name[strlen(m->name) - 3] = 0; }
    if (!strcmp(m->version, "unknown")) *m->version = 0;
}
static int by_name(const void *x, const void *y)
{
    const Mod *a = x, *b = y;
    int i = !strcmp(a->file, LEVELING), k = !strcmp(b->file, LEVELING);
    return i != k ? k - i : strcasecmp(a->name, b->name);
}
int mods_scan(Mod *out, int most)
{
    int n = 0;
    for (int on = 1; on >= 0; on--) {
        const char *folder = on ? MODS : off_folder();
        DIR *d = opendir(folder);
        struct dirent *e;
        while (d && n < most && (e = readdir(d))) {
            if (!ends(e->d_name, ".so") || strlen(e->d_name) > 60) continue;
            int twice = 0;
            for (int i = 0; i < n; i++) twice |= !strcmp(out[i].file, e->d_name);
            if (twice) continue;
            Mod *m = &out[n++];
            memset(m, 0, sizeof *m);
            snprintf(m->file, sizeof m->file, "%.60s", e->d_name);
            m->on = on;
            meta(m);
            Setting one;
            m->set = settings_read(m->file, &one, 1) > 0;
        }
        if (d) closedir(d);
    }
    qsort(out, (size_t)n, sizeof *out, by_name);
    return n;
}
static int off_path(const char *file, char *out, size_t n) { const char *f = off_folder(); mkdir(f, 0755); return snprintf(out, n, "%s%s", f, file) < (int)n; }
int mod_switch(const char *file, int on)
{
    char a[400], b[400];
    if (!good_name(file) || !strcmp(file, SELF) || !off_path(file, a, sizeof a)) return 0;
    snprintf(b, sizeof b, MODS "%s", file);
    return on ? there(a) && !rename(a, b) : there(b) && !rename(b, a);
}
static void backup_path(const char *file, char *out, size_t n) { mkdir(BASE, 0755); mkdir(OWN, 0755); mkdir(OWN "backup", 0755); snprintf(out, n, OWN "backup/%s", file); }
int mod_remove(const char *file)
{
    char a[400], b[400];
    if (!good_name(file) || !strcmp(file, SELF)) return 0;
    snprintf(a, sizeof a, MODS "%s", file);
    if (!there(a) && (!off_path(file, a, sizeof a) || !there(a))) return 0;
    backup_path(file, b, sizeof b);
    return !rename(a, b);
}
void version_of(const char *file, char *out, size_t n)
{
    char p[400];
    *out = 0;
    snprintf(p, sizeof p, MODS "%s", file);
    if (!there(p)) return;
    if (!strcmp(file, SELF)) { snprintf(out, n, "%s", VERSION); return; }
    if (ends(file, ".so")) { Mod m; memset(&m, 0, sizeof m); snprintf(m.file, sizeof m.file, "%.60s", file); meta(&m); snprintf(out, n, "%s", *m.version ? m.version : "0.0"); return; }
    char h[24] = "";
    FILE *f = fopen(p, "rb");
    if (f) { if (fread(h, 1, 24, f) != 24) *h = 0; fclose(f); }
    if (!memcmp(h, "DGMP", 4) || !memcmp(h, "DGBP", 4)) snprintf(out, n, "%.15s", h + 8); else snprintf(out, n, "0.0");
}

// ---- what is new, bad, and known: a line for each, with tabs ----

typedef struct { char file[64], version[16]; int starts; } Line;
static Line fresh_[16], bad_[32];
static int fresh_n, bad_n;
static char said_[200];
const char *store_said(void) { return said_; }
static int lines_read(const char *path, Line *out, int most)
{
    int n = 0;
    char s[200];
    FILE *f = fopen(path, "r");
    while (f && n < most && fgets(s, sizeof s, f)) { memset(&out[n], 0, sizeof *out); if (sscanf(s, "%63[^\t]\t%15[^\t]\t%d", out[n].file, out[n].version, &out[n].starts) >= 2 && good_name(out[n].file)) n++; }
    if (f) fclose(f);
    return n;
}
static int lines_write(const char *path, const Line *l, int n)
{
    char b[4000];
    size_t k = 0;
    for (int i = 0; i < n && k < sizeof b - 120; i++) k += (size_t)snprintf(b + k, sizeof b - k, "%s\t%s\t%d\n", l[i].file, l[i].version, l[i].starts);
    mkdir(BASE, 0755); mkdir(OWN, 0755);
    return write_all(path, b, k, "", 0, "", 0);
}
int store_bad(const char *file, const char *version) { for (int i = 0; i < bad_n; i++) if (!strcmp(bad_[i].file, file) && !strcmp(bad_[i].version, version)) return 1; return 0; }
void store_load(void)
{
    *said_ = 0;
    fresh_n = lines_read(OWN "new.txt", fresh_, 16);
    bad_n = lines_read(OWN "bad.txt", bad_, 32);
    int keep = 0, had = fresh_n, was_bad = bad_n;
    for (int i = 0; i < fresh_n; i++) {
        Line l = fresh_[i];
        char a[400], b[400];
        snprintf(a, sizeof a, MODS "%s", l.file);
        backup_path(l.file, b, sizeof b);
        if (!there(a)) continue;                             // it was taken out or switched off meanwhile
        if (l.starts < 2) { l.starts++; fresh_[keep++] = l; continue; }
        if (bad_n < 32) bad_[bad_n++] = l;
        if (there(b)) { rename(b, a); snprintf(said_, sizeof said_, "%.60s %.15s did not start. The version before is back", l.file, l.version); }
        else { char off[400]; if (off_path(l.file, off, sizeof off)) rename(a, off); snprintf(said_, sizeof said_, "%.60s %.15s did not start. It is switched off now", l.file, l.version); }
        say("%s", said_);
    }
    fresh_n = keep;
    if (had) lines_write(OWN "new.txt", fresh_, fresh_n);
    if (bad_n != was_bad) lines_write(OWN "bad.txt", bad_, bad_n);
}
/// Those that were here when the game started. What came since then has not started yet.
void store_fine(void)
{
    int keep = 0, had = fresh_n;
    for (int i = 0; i < fresh_n; i++) if (!fresh_[i].starts) fresh_[keep++] = fresh_[i];
    fresh_n = keep;
    if (keep != had) lines_write(OWN "new.txt", fresh_, fresh_n);
}
int store_put(const char *part, const Item *i)
{
    char a[400], b[400];
    if (!good_name(i->file) || !there(part)) return 0;
    mkdir(BASE, 0755); mkdir(MODS, 0755);
    snprintf(a, sizeof a, MODS "%s", i->file);
    backup_path(i->file, b, sizeof b);
    int had = there(a), again = 0;
    for (int k = 0; k < fresh_n; k++) again |= !strcmp(fresh_[k].file, i->file);
    if (had && !again && rename(a, b)) return 0;              // the one before that is known to be good stays in the backup
    if (rename(part, a)) { if (had && !again) rename(b, a); return 0; }
    int k = 0;
    while (k < fresh_n && strcmp(fresh_[k].file, i->file)) k++;
    if (k < 16) {
        snprintf(fresh_[k].file, sizeof fresh_[k].file, "%s", i->file);
        snprintf(fresh_[k].version, sizeof fresh_[k].version, "%s", i->version);
        fresh_[k].starts = 0;
        if (k == fresh_n) fresh_n++;
        lines_write(OWN "new.txt", fresh_, fresh_n);
    }
    return 1;
}
int store_known(const char *file)
{
    char s[100];
    int yes = 0;
    FILE *f = fopen(OWN "known.txt", "r");
    while (f && fgets(s, sizeof s, f)) { s[strcspn(s, "\r\n")] = 0; yes |= !strcmp(s, file); }
    if (f) fclose(f);
    return yes;
}
void store_know(const char *file)
{
    if (store_known(file)) return;
    mkdir(BASE, 0755); mkdir(OWN, 0755);
    FILE *f = fopen(OWN "known.txt", "a");
    if (f) { fprintf(f, "%s\n", file); fclose(f); }
}

// ---- the tabs on the side ----

#define TABS OWN "tabs.txt"
static struct { char file[64], name[25]; } tabs_[96];
static int tabs_n = -1;
static void tabs_read(void)
{
    if (tabs_n >= 0) return;
    tabs_n = 0;
    char s[200];
    FILE *f = fopen(TABS, "r");
    while (f && tabs_n < 96 && fgets(s, sizeof s, f)) {
        s[strcspn(s, "\r\n")] = 0;
        char *t = strchr(s, '\t');
        if (!t || !t[1]) continue;
        *t++ = 0;
        snprintf(tabs_[tabs_n].file, sizeof tabs_[0].file, "%.63s", s);
        snprintf(tabs_[tabs_n++].name, sizeof tabs_[0].name, "%.24s", t);
    }
    if (f) fclose(f);
}
void tabs_again(void) { tabs_n = -1; }
int tab_can(const Mod *m) { return strncmp(m->file, "libdoggo", 8) && strcmp(m->file, "libaoqmodmanager.so"); }
const char *tab_of(const Mod *m)
{
    if (!strcmp(m->file, SELF) || !strcmp(m->file, LEVELING)) return 0;
    if (!tab_can(m)) return !strncmp(m->file, "libdoggo", 8) ? DOGGOS : 0;
    tabs_read();
    for (int i = 0; i < tabs_n; i++) if (!strcmp(tabs_[i].file, m->file) && strcasecmp(tabs_[i].name, DOGGOS)) return !strcmp(tabs_[i].name, "-") ? 0 : !strcmp(tabs_[i].name, "+") ? "" : tabs_[i].name;
    return m->set ? "" : 0;
}
void tab_put(const char *file, const char *where)
{
    char name[25];
    snprintf(name, sizeof name, "%.24s", !where ? "-" : !*where ? "+" : where);      // first: where can be a name that stands in the list
    tabs_read();
    int i = 0;
    while (i < tabs_n && strcmp(tabs_[i].file, file)) i++;
    if (i >= 96) return;
    if (i == tabs_n) tabs_n++;
    snprintf(tabs_[i].file, sizeof tabs_[0].file, "%.63s", file);
    strcpy(tabs_[i].name, name);
    FILE *f = fopen(TABS ".new", "w");
    if (!f) return;
    for (i = 0; i < tabs_n; i++) fprintf(f, "%s\t%s\n", tabs_[i].file, tabs_[i].name);
    if (!fclose(f)) rename(TABS ".new", TABS);
}
void tab_clean(char *s)
{
    size_t k = 0;
    for (const char *c = s; *c; c++) if ((unsigned char)*c >= 32 && *c != '<' && *c != '>' && k < 24 && (k || *c != ' ')) s[k++] = *c;
    while (k && s[k - 1] == ' ') k--;
    s[k] = 0;
    if (!strcmp(s, "-") || !strcmp(s, "+") || !strcasecmp(s, DOGGOS)) *s = 0;
}
