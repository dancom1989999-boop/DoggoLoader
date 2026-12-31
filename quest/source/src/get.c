#include "get.h"
#include "game.h"
#include "menu.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef HOME
#define HOME "https://raw.githubusercontent.com/dancom1989999-boop/DoggoLoader/main/quest/mods.txt"
#define FRESH "https://api.github.com/repos/dancom1989999-boop/DoggoLoader/contents/quest/mods.txt"      // the page above can be five minutes old, this one is not
#endif
#define PIECE (1 << 20)
#define PART OWN "download.part"
#define NAME OWN "download.txt"
Item items[24];
int item_n;
enum { IDLE, LISTING, LOADING, WRITING, CHECKING };
static int state, second, tries, queue_n, looked;
static double from, next_look;
static char queue[24][64], status[160] = "Not looked yet.", ready[24][64], failed[24][64];
static int ready_n, failed_n;
static Item now;
static uint32_t request, bytes;
static unsigned have, count;
static const unsigned char *data;
static volatile int written;
static void *m_get, *m_send, *m_done, *m_bad, *m_bad2, *m_hand, *m_data, *m_free, *m_header;

static int in(char (*l)[64], int n, const char *f) { for (int i = 0; i < n; i++) if (!strcmp(l[i], f)) return 1; return 0; }
static void add(char (*l)[64], int *n, const char *f) { if (*n < 24 && !in(l, *n, f)) snprintf(l[(*n)++], 64, "%s", f); }
int get_busy(void) { return state != IDLE; }
int get_ready(void) { return ready_n; }
const char *get_status(void) { return status; }
int get_percent(const char *f) { return state >= LOADING && !strcmp(now.file, f) && now.size ? (int)((double)have * 99 / now.size) : in(queue, queue_n, f) ? 0 : -1; }
const char *get_version(const Item *i) { static char v[16]; version_of(i->file, v, sizeof v); return v; }

/// Asked for often while the menu is drawn, so it is worked out once in a while.
static struct { int state; double until; } seen[24];
int get_state(const Item *i)
{
    int k = (int)(i - items);
    if (in(ready, ready_n, i->file)) return I_READY;
    if (k >= 0 && k < 24 && now_s() < seen[k].until) return seen[k].state;
    char v[16], p[400];
    struct stat st;
    version_of(i->file, v, sizeof v);
    snprintf(p, sizeof p, "%s%s", off_folder(), i->file);
    int s = !*v ? !stat(p, &st) ? I_OFF : I_GET : newer(i->version, v) ? I_NEW : I_HERE;
    if (k >= 0 && k < 24) { seen[k].state = s; seen[k].until = now_s() + 2; }
    return s;
}
int get_updates(void) { int n = 0; for (int i = 0; i < item_n; i++) n += get_state(&items[i]) == I_NEW; return n; }
static const Item *item_of(const char *f) { for (int i = 0; i < item_n; i++) if (!strcmp(items[i].file, f)) return &items[i]; return 0; }

void get_item(const char *f)
{
    const Item *i = item_of(f);
    if (!i || get_state(i) == I_READY) return;
    if (*i->needs && item_of(i->needs)) { const Item *n = item_of(i->needs); int s = get_state(n); if (s == I_GET || s == I_NEW) add(queue, &queue_n, n->file); }
    add(queue, &queue_n, f);
}
void get_look(void) { if (state == IDLE) next_look = 0; }

// ---- the internet, through the game ----

static int set_up(void)
{
    static int done;
    if (done) return done > 0;
    done = -1;
    void *k = il2_class("UnityEngine.Networking", "UnityWebRequest"), *b = il2_class("UnityEngine.Networking", "DownloadHandlerBuffer");
    if (!k || !b) return 0;
    m_get = il2_method(k, "Get", 1, "String"); m_send = il2_method(k, "SendWebRequest", 0, 0); m_done = il2_method(k, "get_isDone", 0, 0); m_bad = il2_method(k, "get_isNetworkError", 0, 0); m_bad2 = il2_method(k, "get_isHttpError", 0, 0);
    m_hand = il2_method(k, "get_downloadHandler", 0, 0); m_free = il2_method(k, "Dispose", 0, 0); m_header = il2_method(k, "SetRequestHeader", 2, "String,String"); m_data = il2_method(b, "GetData", 0, 0);
    if (m_get && m_send && m_done && m_bad && m_bad2 && m_hand && m_data && m_header) done = 1;
    return done > 0;
}
static int ask(const char *url, const char *header, const char *value)
{
    void *a[] = { il2_str(url) }, *r = il2_call(m_get, 0, a);
    if (!r) return 0;
    request = il2_hold(r);
    if (header) { void *h[] = { il2_str(header), il2_str(value) }; il2_call(m_header, r, h); }
    il2_call(m_send, il2_held(request), 0);
    from = now_s();
    return 1;
}
static int yes(void *m) { void *r = il2_held(request), *b = r ? il2_call(m, r, 0) : 0; return b && UNBOX(b, unsigned char); }
static void end(void) { void *r = il2_held(request); if (r && m_free) il2_call(m_free, r, 0); il2_drop(request); request = 0; }
/// Is there an answer? 0 not yet, -1 none came, 1 it is held in bytes.
static int answer(void)
{
    if (!yes(m_done)) { if (now_s() - from < 60) return 0; end(); return -1; }
    int bad = yes(m_bad) || yes(m_bad2);
    void *r = il2_held(request), *h = !bad && r ? il2_call(m_hand, r, 0) : 0, *d = h ? il2_call(m_data, h, 0) : 0;
    if (d && il2_count(d) > 0) { il2_drop(bytes); bytes = il2_hold(d); end(); return 1; }
    end();
    return -1;
}

// ---- the disk, beside the game ----

static void *write_piece(void *none)
{
    (void)none;
    int well = 1;
    if (!have) { mkdir(BASE, 0755); mkdir(OWN, 0755); FILE *n = fopen(NAME, "wb"); well = n && fwrite(now.sha, 1, 64, n) == 64; if (n) well = !fclose(n) && well; }
    FILE *f = well ? fopen(PART, have ? "ab" : "wb") : 0;
    if (f) { well = fwrite(data, 1, count, f) == count; well = !fclose(f) && well; } else well = 0;
    written = well ? 1 : -1;
    return 0;
}
static void *check_it(void *none)
{
    char s[65];
    (void)none;
    sha_file(PART, s);
    int well = !strcmp(s, now.sha);
    if (well) well = store_put(PART, &now) ? 1 : 0; else remove(PART);
    remove(NAME);
    written = well ? 1 : -1;
    return 0;
}
static void beside(void *(*what)(void *)) { pthread_t p; written = 0; if (pthread_create(&p, 0, what, 0)) what(0); else pthread_detach(p); }
static unsigned found_part(void)
{
    char was[65] = "";
    struct stat st;
    FILE *n = fopen(NAME, "rb");
    if (!n) return 0;
    size_t k = fread(was, 1, 64, n);
    fclose(n);
    return k == 64 && !strcmp(was, now.sha) && !stat(PART, &st) && st.st_size > 0 && (uint64_t)st.st_size <= now.size ? (unsigned)st.st_size : 0;
}

// ---- one after the other ----

static int piece(void)
{
    char s[60];
    unsigned to = have + PIECE < now.size ? have + PIECE : now.size;
    snprintf(s, sizeof s, "bytes=%u-%u", have, to - 1);
    count = to - have;
    return ask(now.url, "Range", s);
}
static void over(const char *why)
{
    il2_drop(bytes); bytes = 0;
    state = IDLE;
    for (int i = 0; i < 24; i++) seen[i].until = 0;
    if (why) { say("%s %s: %s", now.name, now.version, why); add(failed, &failed_n, now.file); menu_say("%s could not be loaded: %s", now.name, why); return; }
    add(ready, &ready_n, now.file);
    store_know(now.file);
    say("%s %s is ready", now.name, now.version);
    if (!queue_n) { if (ready_n == 1) menu_say("%s %s is ready. Start the game again to use it", now.name, now.version); else menu_say("%d mods are ready. Start the game again to use them", ready_n); }
}
static void next_one(void)
{
    const Item *i = item_of(queue[0]);
    memmove(queue[0], queue[1], sizeof queue[0] * (size_t)--queue_n);
    if (!i || in(ready, ready_n, i->file)) return;
    if (*i->needs && in(failed, failed_n, i->needs)) { now = *i; over("what it needs could not be loaded"); return; }
    now = *i;
    have = found_part();
    tries = 0;
    say("loading %s %s, %u of %u bytes are here already", now.name, now.version, have, now.size);
    if (have == now.size) { state = CHECKING; beside(check_it); return; }
    state = LOADING;
    if (!piece()) over("the game has no internet");
}
/// What comes by itself: this loader and its new versions, and the Doggo mods the first time. DoggoLeveling asks about its new versions in its own window (kept = yes in the list would load those here too).
static void by_itself(void)
{
    Setting o;
    int own = !setting_get(SELF, "UpdatesItself", &o) || o.num, keep_ = !setting_get(SELF, "KeepDoggoLeveling", &o) || o.num, n = 0;
    for (int i = 0; i < item_n; i++) {
        const Item *t = &items[i];
        int s = get_state(t), self = !strcmp(t->file, SELF);
        if (s == I_HERE || s == I_NEW || s == I_OFF) store_know(t->file);
        if (store_bad(t->file, t->version) || in(failed, failed_n, t->file)) continue;
        if (self ? own && s == I_NEW : keep_ && ((t->kept && s == I_NEW) || ((t->kept || t->comes) && s == I_GET && !store_known(t->file)))) { get_item(t->file); n += !self; }
    }
    if (n && !looked) menu_say("DoggoLeveling is being loaded. You can go on playing");
    looked = 1;
}
void get_tick(void)
{
    if (state == IDLE) {
        if (queue_n) { next_one(); return; }
        if (now_s() < next_look) return;
        if (!set_up()) { snprintf(status, sizeof status, "This game can't load anything from the internet."); next_look = 1e18; return; }
        next_look = now_s() + 900;                           // every quarter of an hour
        second = 0;
        if (ask(FRESH, "Accept", "application/vnd.github.raw")) { state = LISTING; snprintf(status, sizeof status, "Looking.."); }
        return;
    }
    if (state == LISTING) {
        int a = answer();
        if (!a) return;
        static char text[60000];
        char trouble[160] = "";
        int n = 0;
        if (a > 0) {
            void *d = il2_held(bytes);
            size_t k = (size_t)il2_count(d);
            if (k > sizeof text - 1) k = sizeof text - 1;
            memcpy(text, il2_items(d), k); text[k] = 0;
            il2_drop(bytes); bytes = 0;
            static Item fresh[24];
            n = list_read(text, fresh, 24, trouble, sizeof trouble);
            if (n) { memcpy(items, fresh, sizeof items); item_n = n; for (int i = 0; i < 24; i++) seen[i].until = 0; }
        }
        if (*trouble) say("the list: %s", trouble);
        if (!n && !second++ && ask(HOME, 0, 0)) return;
        state = IDLE;
        failed_n = 0;
        if (n) snprintf(status, sizeof status, "%d in the list.", n); else { snprintf(status, sizeof status, "The list on GitHub could not be read. Is the headset online?"); next_look = now_s() + 120; }
        say("%s", status);
        if (n) by_itself();
        return;
    }
    if (state == LOADING) {
        int a = answer();
        if (!a) return;
        void *d = a > 0 ? il2_held(bytes) : 0;
        if (!d || (unsigned)il2_count(d) != count) {         // this piece once more, a few times
            il2_drop(bytes); bytes = 0;
            if (++tries < 6 && piece()) return;
            over("GitHub does not answer");
            return;
        }
        data = (const unsigned char *)il2_items(d);
        state = WRITING;
        beside(write_piece);
        return;
    }
    if (!written) return;
    if (state == WRITING) {
        il2_drop(bytes); bytes = 0;
        if (written < 0) { over("it could not be written. Is the headset full?"); return; }
        have += count;
        tries = 0;
        if (have >= now.size) { state = CHECKING; beside(check_it); return; }
        state = LOADING;
        if (!piece()) over("the game has no internet");
        return;
    }
    over(written > 0 ? 0 : "it did not arrive as it should");
}
