// The menu: a board in front of you, beside the one of DoggoLeveling, or on your left hand. The same as Menu.cs of Doggo Loader for PC.
#include "menu.h"
#include "board.h"
#include "core.h"
#include "game.h"
#include "get.h"
#include "vec.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define X_BUTTON 0x4
#define RTRIGGER 0x200000
#define RUP 0x1000000
#define RDOWN 0x2000000
#define EDGE 0x36506BFF
#define CLOTH 0x17202BFF
#define DEEP 0x10171FFF
#define CARD 0x243242FF
#define TILE 0x31445AFF
#define LIT 0xF2E8D0FF
#define WHITE 0xF4F1E8FF
#define QUIET 0xA7B4C2FF
#define INK 0x1A222BFF
#define INK2 0x59636DFF
#define BRASS 0xE3B450FF
#define GREEN_ 0x8AD073FF
#define RED_ 0xEC7C62FF
#define GREENB 0x4C8F3BFF
#define REDB 0x9A3F33FF
#define W 1700.f
#define H 1150.f
#define SIDE 330.f
#define TOP 118.f
#define X (SIDE + 34.f)
#define WIDE (W - X - 96.f)
#define LOW (H - 34.f)
#define BAR 74.f

enum { MODS_, GET, UPDATES, SETTINGS, ABOUT, DOGGO, MOD, KEYS, PAGES };
typedef void (*Do)(long);
typedef struct { float x, y, w, h; Do go; long arg; int rolls, fixed; } Hot;
static Hot hot[260];
static int hot_n, open_, page, page_back, over_at = -1, docked, along, taken, on_grip, rolls, dirty;
static float ox = -1, oy = -1, scroll, scrolls[PAGES], all_high, side_scroll, side_most, size_ = 1, rolls_x, rolls_y, taken_far;
static V3 taken_off;
static double next_draw, roll_at, said_until;
static Board board, dot, beam, note_board;
static char said[200], mod_file[64], sure[80];
static Mod mods[64];
static int mod_n, leveling_here, leveling, asked;
static Setting sets[40];
static int set_n;
static const char *leveling_board = "DoggoLeveling";         // the name of its board in the game

int menu_open(void) { return open_; }
void menu_ask(void) { asked = 1; }
void menu_leveling_here(int yes) { leveling_here = yes; }
static double own(const char *key, double otherwise) { Setting o; return setting_get(SELF, key, &o) ? o.num : otherwise; }
static struct { int with, dock; float size, dock_size; } my = { 1, 0, 1, .32f };
static void read_own(void) { my.with = own("WithDoggoLeveling", 1) != 0; my.dock = own("Docked", 0) != 0; my.size = clampf((float)own("Size", 1), .5f, 1.5f); my.dock_size = clampf((float)own("SizeOnYourHand", .32), .16f, .6f); }

void menu_say(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    vsnprintf(said, sizeof said, fmt, a);
    va_end(a);
    said_until = now_s() + 7;
    next_draw = 0;
    board_gone(&note_board);
    say("%s", said);
}

// ---- pieces ----

static int hit(float x, float y, float w, float h, Do go, long arg, int roll, int fixed)
{
    if (hot_n < (int)(sizeof hot / sizeof *hot)) hot[hot_n++] = (Hot){ x, y, w, h, go, arg, roll, fixed };
    return ox >= x && ox < x + w && oy >= y && oy < y + h && (fixed || (oy >= TOP + 8 && oy <= LOW));
}
static const char *cut(const char *s, float size, int font, float w)
{
    static char b[4][240];
    static int k;
    if (board_wide(s, size, font) <= w) return s;
    char *o = b[k = (k + 1) % 4];
    size_t n = strlen(s);
    if (n > 230) n = 230;
    do { while (n > 1 && ((unsigned char)s[n - 1] & 0xC0) == 0x80) n--; n--; memcpy(o, s, n); strcpy(o + n, ".."); } while (n > 1 && board_wide(o, size, font) > w);
    return o;
}
static float button_(float right, float mid, const char *t, Do go, long arg, uint32_t back, float least, int roll)
{
    float w = fmaxf(least, board_wide(t, 30, F_BOLD) + 44), x = right - w;
    int lit = hit(x, mid - 33, w, 66, go, arg, roll, 0);
    board_box(x, mid - 33, w, 66, 14, lit ? LIT : back);
    board_mid(x + w / 2, mid + 11, 30, F_BOLD, lit ? INK : WHITE, t);
    return x - 12;
}
static float button(float right, float mid, const char *t, Do go, long arg) { return button_(right, mid, t, go, arg, TILE, 0, 0); }
static float toggle(float right, float mid, int on, Do go, long arg)
{
    const float w = 124, h = 54;
    float x = right - w, y = mid - h / 2;
    if (hit(x - 8, y - 8, w + 16, h + 16, go, arg, 0, 0)) board_box(x - 5, y - 5, w + 10, h + 10, h / 2 + 5, LIT);
    board_box(x, y, w, h, h / 2, on ? GREENB : 0x46535FFF);
    board_box(on ? x + w - h + 5 : x + 5, y + 5, h - 10, h - 10, h / 2 - 5, 0xFFFFFFFF);
    board_mid(on ? x + 38 : x + w - 40, mid + 9, 26, F_BOLD, 0xFFFFFFFF, on ? "On" : "Off");
    return x - 16;
}
static float head(float y, const char *s) { board_text(X + 4, y + 40, 40, F_HEAD, BRASS, cut(s, 40, F_HEAD, WIDE)); return y + 60; }
static float words(float y, const char *s, uint32_t c) { return y + board_words(X + 4, y, WIDE - 8, 29, 39, F_TEXT, c, s, 1) + 14; }

/// A card: its box is drawn by row, then the caller draws what stands at its right end, then row_end draws the name.
typedef struct { float y, h, mid, right; int lit, shown, pic; const char *name, *sub; uint32_t sub_c; float room; } Row;
static Row row(float y, int pic, const char *name, const char *sub, int ends_, Do press, long arg)
{
    Row r = { .y = y, .pic = pic, .name = name, .sub = sub, .sub_c = QUIET, .room = WIDE * (ends_ ? .56f : .88f) };
    r.h = 74 + (*sub ? board_words(0, 0, r.room, 26, 34, F_TEXT, QUIET, sub, 0) + 10 : 14);
    r.mid = y + r.h / 2;
    r.right = X + WIDE - 24;
    r.shown = y + r.h > TOP && y < LOW;
    if (!r.shown) return r;
    r.lit = press && hit(X, y, WIDE, r.h, press, arg, 0, 0);
    board_box(X, y, WIDE, r.h, 18, r.lit ? LIT : CARD);
    if (pic >= 0) board_pic(pic, X + 26, r.mid - 23, 46, 46, r.lit ? INK : BRASS);
    return r;
}
static float row_end(const Row *r, float start)
{
    if (r->shown) {
        float left = X + (r->pic >= 0 ? 92 : 24);
        board_text(left, r->y + (*r->sub ? 48 : 55), 35, F_BOLD, r->lit ? INK : WHITE, cut(r->name, 35, F_BOLD, start - left - 10));
        if (*r->sub) board_words(left, r->y + 62, r->room, 26, 34, F_TEXT, r->lit ? INK2 : r->sub_c, r->sub, 1);
    }
    return r->y + r->h + 12;
}

// ---- what a press does ----

static void refresh(void) { mod_n = mods_scan(mods, 64); set_n = *mod_file ? settings_read(mod_file, sets, 40) : 0; }
static const Mod *mod_of(const char *f) { for (int i = 0; i < mod_n; i++) if (!strcmp(mods[i].file, f)) return &mods[i]; return 0; }
static void go_page(int p) { scrolls[page] = scroll; page = p; scroll = p == MOD || p == KEYS ? 0 : scrolls[p]; *sure = 0; refresh(); }
static void do_page(long p) { go_page((int)p); }
static void show(const char *f) { snprintf(mod_file, sizeof mod_file, "%s", f); go_page(MOD); }
static void do_show(long i) { if (i >= 0 && i < mod_n) show(mods[i].file); }
static void do_leveling(long n) { (void)n; show(LEVELING); }
static void close_menu(void);
static void do_close(long n) { (void)n; close_menu(); }
static int is_doggo(const Mod *m) { return !strncmp(m->file, "libdoggo", 8) && strcmp(m->file, SELF); }
static void do_back(long n) { (void)n; const Mod *m = mod_of(mod_file); go_page(m && is_doggo(m) && strcmp(mod_file, LEVELING) ? DOGGO : MODS_); }
static void do_look(long n) { (void)n; get_look(); }
static void do_get(long i) { if (i >= 0 && i < item_n) get_item(items[i].file); }
static void do_get_all(long n) { (void)n; for (int i = 0; i < item_n; i++) if (get_state(&items[i]) == I_NEW) get_item(items[i].file); }
static void do_switch(long n)
{
    (void)n;
    const Mod *m = mod_of(mod_file);
    if (!m) return;
    int on = !m->on;
    if (mod_switch(mod_file, on)) menu_say("%s at the next start", on ? "It is on" : "It is off"); else menu_say("That did not work: the file could not be moved");
    refresh();
}
static void do_remove(long n)
{
    (void)n;
    if (strcmp(sure, "remove")) { strcpy(sure, "remove"); return; }
    *sure = 0;
    if (mod_remove(mod_file)) { store_know(mod_file); menu_say("It is gone at the next start. A copy is in DoggoLoader/backup"); do_back(0); } else menu_say("That did not work: the file could not be moved");
}
static void do_leveling_menu(long n) { (void)n; if (setting_put(LEVELING, "OpenMenu", "true")) close_menu(); else menu_say("Hold X to open it"); }
static void wrote(int ok) { if (!ok) menu_say("It could not be saved"); refresh(); read_own(); }
static void do_set_switch(long i) { if (i < set_n) wrote(setting_put(mod_file, sets[i].key, sets[i].num ? "false" : "true")); }

// settings that do something are buttons. One that stays on is a switch after all
static char pressed[140], switches[16][140];
static double pressed_at;
static int switch_n;
static const char *whole(const Setting *s) { static char b[140]; snprintf(b, sizeof b, "%s/%s", mod_file, s->key); return b; }
static void do_nothing(long n) { (void)n; }
static int is_press(const Setting *s)
{
    if (!setting_presses(s)) return 0;
    for (int i = 0; i < switch_n; i++) if (!strcmp(switches[i], whole(s))) return 0;
    return !s->num || !strcmp(pressed, whole(s));            // on without a press: a switch that somebody left on
}
static void do_press(long i)
{
    if (i >= set_n) return;
    snprintf(pressed, sizeof pressed, "%s", whole(&sets[i])); pressed_at = now_s();
    int ok = setting_put(mod_file, sets[i].key, "true");
    wrote(ok);
}
static void press_tick(double now)                           // some mods look into their file only now and then
{
    static double look;
    if (!*pressed) return;
    if (open_ && now >= look && *mod_file) { look = now + .4; set_n = settings_read(mod_file, sets, 40); }
    if (now - pressed_at < 4) return;
    char f[140]; snprintf(f, sizeof f, "%s", pressed); *pressed = 0;
    char *k = strchr(f, '/'); Setting s;
    if (!k) return;
    *k++ = 0;
    if (setting_get(f, k, &s) && s.num && switch_n < 16) { snprintf(switches[switch_n++], 140, "%s/%s", f, k); say("%s stays on, so it is shown as a switch", k); }
}
static float step_of(const Setting *s) { if (s->kind == V_INT) return 1; double a = fabs(s->num); return a < 1.5 ? .05f : a < 10 ? .5f : a < 100 ? 5 : 50; }
static void do_set_step(long n)                              // which one, and more or less
{
    int i = (int)(n / 2), more = n & 1;
    if (i >= set_n) return;
    char v[40];
    const Setting *s = &sets[i];
    double to = s->num + (more ? 1 : -1) * step_of(s);
    if (s->kind == V_INT) snprintf(v, sizeof v, "%.0f", to); else snprintf(v, sizeof v, "%.6g", round(to * 1000) / 1000 + 0.0);
    wrote(setting_put(mod_file, s->key, v));
}

// the keyboard
static char typing[200], typing_key[64], typing_bad[60];
static int big, signs, typing_kind;
static const char *const letters[4] = { "1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm._/" }, *const others[4] = { "1234567890", "!@#$%^&*()", "+=[]{}\\|~`", ":;'\",?<>_/" };
static void do_type(long i)
{
    if (i >= set_n) return;
    snprintf(typing, sizeof typing, "%s", sets[i].text); snprintf(typing_key, sizeof typing_key, "%s", sets[i].key);
    typing_kind = sets[i].kind; *typing_bad = 0; big = signs = 0;
    page_back = page;
    go_page(KEYS);
}
static void do_key(long c) { size_t n = strlen(typing); if (n < sizeof typing - 1) { typing[n] = (char)c; typing[n + 1] = 0; } }
static void do_delete(long n) { (void)n; size_t k = strlen(typing); if (k) typing[k - 1] = 0; }
static void do_clear(long n) { (void)n; *typing = 0; }
static void do_big(long n) { (void)n; big = !big; }
static void do_signs(long n) { (void)n; signs = !signs; }
static void do_leave(long n) { (void)n; go_page(page_back); }
static void do_done(long n)
{
    (void)n;
    if (typing_kind == V_TEXT) wrote(setting_text(mod_file, typing_key, typing));
    else {
        char *end, v[40];
        double d = strtod(typing, &end);
        while (*end == ' ') end++;
        if (end == typing || *end || !isfinite(d) || fabs(d) > 1e9) { strcpy(typing_bad, "That is not a number"); return; }
        if (typing_kind == V_INT) snprintf(v, sizeof v, "%.0f", d); else snprintf(v, sizeof v, "%.9g", d);
        wrote(setting_put(mod_file, typing_key, v));
    }
    go_page(page_back);
}

// ---- pages ----

static float mod_row(float y, int i)
{
    const Mod *m = &mods[i];
    char s[80];
    snprintf(s, sizeof s, "%s%s%s", m->version, m->on ? "" : *m->version ? "  Switched off" : "Switched off", !strcmp(m->file, SELF) ? "  This is Doggo Loader itself" : "");
    Row r = row(y, !m->on ? P_I_HIDE : is_doggo(m) || !strcmp(m->file, SELF) ? P_I_PAW : P_I_BOX, m->name, s, 1, do_show, i);
    if (r.shown) board_pic(P_I_RIGHT, r.right - 40, r.mid - 20, 40, 40, QUIET);
    return row_end(&r, r.right - 60);
}
static float mods_page(float y)
{
    y = head(y, "Your mods");
    for (int i = 0; i < mod_n; i++) y = mod_row(y, i);
    return y;
}
static float doggo_page(float y)
{
    y = head(y, "Doggo mods");
    for (int i = 0; i < mod_n; i++) if (is_doggo(&mods[i])) y = mod_row(y, i);
    return y;
}
static float offer(float y, int i, int news)
{
    const Item *t = &items[i];
    int s = get_state(t), p = get_percent(t->file);
    char name[80], about[620];
    snprintf(name, sizeof name, "%s  %s", t->name, t->version);
    if (news) snprintf(about, sizeof about, "You have %s. %s", get_version(t), t->news); else snprintf(about, sizeof about, "%s%s%s%s", t->about, *t->author ? " By " : "", t->author, *t->author ? "." : "");
    Row r = row(y, P_I_BOX, name, about, 1, 0, 0);
    float at = r.right;
    if (r.shown) {
        if (p >= 0) { snprintf(name, sizeof name, "%d%%", p); board_right(at, r.mid + 11, 32, F_BOLD, BRASS, name); snprintf(name, sizeof name, "%s  %s", t->name, t->version); at -= 110; }
        else if (s == I_GET || s == I_NEW) { char b[40]; snprintf(b, sizeof b, "%s, %u MB", s == I_GET ? "Get" : "Update", (t->size + 999999) / 1000000); at = button_(at, r.mid, b, do_get, i, GREENB, 0, 0); }
        else { const char *w = s == I_READY ? "At the next start" : s == I_OFF ? "Switched off" : "You have it"; board_right(at, r.mid + 10, 28, F_BOLD, s == I_HERE ? GREEN_ : s == I_READY ? BRASS : QUIET, w); at -= board_wide(w, 28, F_BOLD) + 14; }
    }
    return row_end(&r, at);
}
static float get_page(float y)
{
    y = head(y, "Get mods");
    y = words(y, get_status(), QUIET);
    if (!item_n && !get_busy()) { Row r = row(y, P_I_AGAIN, "Look for mods", "", 1, 0, 0); float at = r.shown ? button_(r.right, r.mid, "Look now", do_look, 0, GREENB, 0, 0) : 0; y = row_end(&r, at); }
    for (int i = 0; i < item_n; i++) y = offer(y, i, 0);
    return y;
}
static float updates_page(float y)
{
    int n = get_updates();
    char s[60];
    snprintf(s, sizeof s, n > 1 ? "%d new versions" : n ? "%d new version" : "Nothing new", n);
    y = head(y, "Updates");
    Row r = row(y, P_I_AGAIN, s, get_status(), 1, 0, 0);
    float at = r.right;
    if (r.shown) { at = button(at, r.mid, "Look now", do_look, 0); if (n > 1) at = button_(at, r.mid, "Update all", do_get_all, 0, GREENB, 0, 0); }
    y = row_end(&r, at);
    for (int i = 0; i < item_n; i++) if (get_state(&items[i]) == I_NEW) y = offer(y, i, 1);
    if (get_ready()) {
        y = head(y + 16, "At the next start");
        for (int i = 0; i < item_n; i++) if (get_state(&items[i]) == I_READY) { char v[60]; snprintf(v, sizeof v, "Version %s comes when you start the game again", items[i].version); r = row(y, P_I_CLOCK, items[i].name, v, 0, 0, 0); y = row_end(&r, r.right); }
    }
    return y;
}
/// RunSpeed is shown as Run speed.
static const char *nice(const char *s)
{
    static char b[100];
    size_t k = 0;
    for (size_t i = 0; s[i] && k < sizeof b - 3; i++) {
        int up = s[i] >= 'A' && s[i] <= 'Z', word = i && up && s[i - 1] >= 'a' && s[i - 1] <= 'z', low = s[i + 1] >= 'a' && s[i + 1] <= 'z';
        if (word) b[k++] = ' ';
        b[k++] = s[i] == '_' ? ' ' : s[i] == '<' ? ' ' : word && low ? (char)(s[i] + 32) : s[i];
    }
    b[k] = 0;
    return b;
}
static float settings_of(float y)
{
    if (!set_n) return words(y + 10, "This mod has no settings.", QUIET);
    y = head(y + 14, "Settings");
    for (int i = 0; i < set_n; i++) {
        const Setting *s = &sets[i];
        if (!strcmp(mod_file, SELF) && !strcmp(s->key, "OpenMenu")) continue;
        char name[100];
        snprintf(name, sizeof name, "%s", nice(s->key));
        size_t len = strlen(name);
        if (is_press(s) && len > 4 && (!strcmp(name + len - 4, " now") || !strcmp(name + len - 4, " Now"))) name[len - 4] = 0;
        Row r = row(y, -1, name, s->about, 1, 0, 0);
        float at = r.right;
        if (r.shown) {
            char t[80];
            for (size_t k = 0; ; k++) { t[k] = k < 60 ? s->text[k] == '<' ? ' ' : s->text[k] : 0; if (!t[k]) break; }
            if (is_press(s)) at = s->num ? button_(at, r.mid, "..", do_nothing, 0, TILE, 130, 0) : button_(at, r.mid, "Run", do_press, i, GREENB, 130, 0);
            else if (s->kind == V_BOOL) at = toggle(at, r.mid, s->num != 0, do_set_switch, i);
            else if (s->kind == V_TEXT) at = button(at, r.mid, *t ? cut(t, 30, F_BOLD, 330) : "(empty)", do_type, i);
            else {
                at = button_(at, r.mid, "+", do_set_step, i * 2 + 1, TILE, 70, 1) + 6;
                at = button_(at, r.mid, cut(t, 30, F_BOLD, 220), do_type, i, DEEP, 130, 0) + 6;
                at = button_(at, r.mid, "-", do_set_step, i * 2, TILE, 70, 1);
            }
        }
        y = row_end(&r, at);
    }
    return y;
}
static float mod_page(float y)
{
    button_(X + 170, y + 34, "Back", do_back, 0, TILE, 170, 0);
    y += 88;
    const Mod *m = mod_of(mod_file);
    if (!m) return words(y, "It is not here any more.", QUIET);
    char s[80];
    snprintf(s, sizeof s, "%s  %s", m->name, m->version);
    y = head(y, s);
    if (*m->about) y = words(y, m->about, QUIET);
    Row r;
    float at;
    if (!strcmp(m->file, LEVELING) && m->on && leveling_here && !leveling) { r = row(y, P_I_PAW, "Its menu", "Games, bosses, shop, pets and more.", 1, 0, 0); at = r.shown ? button_(r.right, r.mid, "Open its menu", do_leveling_menu, 0, GREENB, 0, 0) : 0; y = row_end(&r, at); }
    if (strcmp(m->file, SELF)) {
        r = row(y, -1, "Use this mod", "Changes when the game starts again.", 1, 0, 0); at = r.shown ? toggle(r.right, r.mid, m->on, do_switch, 0) : 0; y = row_end(&r, at);
        int q = !strcmp(sure, "remove");
        r = row(y, -1, "Remove it", "Its settings stay, and a copy stays in DoggoLoader/backup.", 1, 0, 0); at = r.shown ? button_(r.right, r.mid, q ? "Yes, remove it" : "Remove", do_remove, 0, q ? REDB : TILE, 0, 0) : 0; y = row_end(&r, at);
    }
    return settings_of(y);
}
static float about_page(float y)
{
    y = head(y, "Doggo Loader " VERSION);
    y = words(y, "Made by doggo. Get mods, keep them up to date and change their settings without taking the headset off.", WHITE);
    y = head(y + 10, "Credit");
    y = words(y, "Treyo (TreyoDev) made AoQ-Modloader, the first mod loader for Attack on Quest on Quest. Doggo Loader is its own mod with its own code, but the idea comes from his, and so does how a mod tells its name and settings.", WHITE);
    y = words(y, "github.com/TreyoDev/AoQ-Modloader", BRASS);
    y = words(y, "The hook code is Android-Inline-Hook by ele7enxxh. Pictures: Font Awesome Free, CC BY 4.0. Letters: Fira Sans and Grenze, SIL Open Font License.", QUIET);
    return y;
}
static void key_(float x, float y, float w, const char *t, Do go, long arg, uint32_t back, int roll)
{
    int lit = hit(x, y, w, 82, go, arg, roll, 0);
    board_box(x, y, w, 82, 14, lit ? LIT : back);
    board_mid(x + w / 2, y + 54, 36, F_BOLD, lit ? INK : WHITE, t);
}
static float keys_page(float y)
{
    char name[100];
    snprintf(name, sizeof name, "%s", nice(typing_key));
    y = head(y, name);
    board_box(X, y, WIDE, 96, 16, DEEP);
    const char *s = typing;
    while (strlen(s) > 1 && board_wide(s, 36, F_TEXT) > WIDE - 70) s++;
    float e = X + 26;
    for (; *s; s++) { char one[2] = { *s, 0 }; e = *s == '<' ? board_text(e, y + 61, 36, F_TEXT, WHITE, "\xE2\x80\xB9") : board_text(e, y + 61, 36, F_TEXT, WHITE, one); }
    board_box(e + 4, y + 24, 4, 50, 0, BRASS);
    y += 112;
    board_text(X + 6, y + 28, 28, F_TEXT, RED_, typing_bad);
    y += 50;
    float w = (WIDE - 90) / 10;
    for (int l = 0; l < 4; l++, y += 92)
        for (int i = 0; i < 10; i++) { char c = (signs ? others : letters)[l][i], t[5]; if (big && c >= 'a' && c <= 'z') c -= 32; if (c == '<') strcpy(t, "\xE2\x80\xB9"); else { t[0] = c; t[1] = 0; } key_(X + i * (w + 10), y, w, t, do_key, c, TILE, 0); }
    float q = (WIDE - 40) / 8;
    key_(X, y, q, big ? "abc" : "ABC", do_big, 0, big ? GREENB : TILE, 0);
    key_(X + q + 10, y, q, signs ? "abc" : "#+=", do_signs, 0, TILE, 0);
    key_(X + 2 * (q + 10), y, 2 * q, "space", do_key, ' ', TILE, 0);
    key_(X + 4 * q + 30, y, 2 * q, "Delete", do_delete, 0, TILE, 1);
    key_(X + 6 * q + 40, y, 2 * q, "Clear", do_clear, 0, TILE, 0);
    y += 104;
    key_(X, y, WIDE / 2 - 5, "Done", do_done, 0, GREENB, 0);
    key_(X + WIDE / 2 + 5, y, WIDE / 2 - 5, "Leave it", do_leave, 0, TILE, 0);
    return y + 92;
}

// ---- drawing ----

static float see(void) { return LOW - TOP - 20; }
static void roll(float by) { scroll = clampf(scroll + by, 0, fmaxf(0, all_high - see())); dirty = 1; }
static void do_roll(long by) { roll((float)by); }
static void do_side(long by) { side_scroll = clampf(side_scroll + (float)by, 0, side_most); }
static float bar_high(void) { return fmaxf(50, (LOW - TOP - 240) * see() / fmaxf(1, all_high)); }
static void do_bar(long n) { (void)n; float way = LOW - TOP - 240, b = bar_high(); scroll = clamp01((oy - TOP - 110 - b / 2) / fmaxf(1, way - b)) * fmaxf(0, all_high - see()); }
static void place(void);
static void do_dock(long yes) { setting_put(SELF, "Docked", yes ? "true" : "false"); my.dock = yes != 0; place(); refresh(); }

static void arrow(float x, float y, int pic, long by)
{
    int lit = hit(x - 6, y - 6, 70, 72, do_roll, by, 1, 1);
    board_box(x, y, 58, 60, 14, lit ? LIT : TILE);
    board_pic(pic, x + 11, y + 12, 36, 36, lit ? INK : WHITE);
}
static void tab(float *at, int here, int pic, const char *name, int count, Do go, long arg, float from, float low)
{
    float y = *at, h = 72, t = fmaxf(y, from), b = fminf(y + h, low);
    *at += 78;
    if (b - t < 8) return;
    int lit = hit(24, t, SIDE - 48, b - t, go, arg, 0, 1);
    if (lit || here) board_box(24, y, SIDE - 48, h, 16, lit ? LIT : CARD);
    float x = pic >= 0 ? 104 : 44, room = SIDE - 34 - x - (count > 0 ? 48 : 0), big_ = pic >= 0 ? 32 : 29;
    if (pic >= 0) board_pic(pic, 46, y + 16, 40, 40, lit ? INK : BRASS);
    while (big_ > 25 && board_wide(name, big_, F_BOLD) > room) big_ -= 1;
    board_text(x, y + 47, big_, F_BOLD, lit ? INK : WHITE, cut(name, big_, F_BOLD, room));
    if (count > 0) { char s[8]; snprintf(s, sizeof s, count > 9 ? "9+" : "%d", count); board_box(SIDE - 78, y + 16, 40, 40, 20, REDB); board_mid(SIDE - 58, y + 46, 27, F_BOLD, WHITE, s); }
}
static int own_tab(const Mod *m) { return m->on && m->set && !is_doggo(m) && strcmp(m->file, SELF) && strcmp(m->file, "libaoqmodmanager.so"); }
static void side_tabs(void)
{
    float y = TOP + 14;
    int here = page == KEYS ? page_back : page, doggos = 0, tabs = 0;
    const Mod *m = here == MOD ? mod_of(mod_file) : 0;
    int lev = m && !strcmp(m->file, LEVELING), self = here == MOD && !strcmp(mod_file, SELF), other = m && !lev && !self && (is_doggo(m) || own_tab(m));
    for (int i = 0; i < mod_n; i++) { doggos += is_doggo(&mods[i]) && strcmp(mods[i].file, LEVELING); tabs += own_tab(&mods[i]); }
    tab(&y, here == MODS_ || (here == MOD && !lev && !self && !other), P_I_BOX, "Your mods", 0, do_page, MODS_, 0, H);
    tab(&y, here == GET, P_I_GET, "Get mods", 0, do_page, GET, 0, H);
    tab(&y, here == UPDATES, P_I_AGAIN, "Updates", get_updates(), do_page, UPDATES, 0, H);
    tab(&y, here == SETTINGS || self, P_I_SETTINGS, "Settings", 0, do_page, SETTINGS, 0, H);
    tab(&y, here == ABOUT, P_I_INFO, "About", 0, do_page, ABOUT, 0, H);
    board_box(36, y + 8, SIDE - 72, 3, 0, EDGE);
    y += 24;
    if (mod_of(LEVELING)) tab(&y, lev, P_I_STAR, "DoggoLeveling", 0, do_leveling, 0, 0, H);      // always the first
    float from = y, low = H - 74, need = (float)(tabs + (doggos > 0)) * 78;
    side_most = need > low - from ? need - (low - from - 66) : 0;
    side_scroll = fminf(side_scroll, side_most);
    if (side_most > 0) low -= 66;
    board_clip(from, low);
    y -= side_scroll;
    if (doggos) tab(&y, here == DOGGO || (m && !lev && is_doggo(m)), P_I_PAW, "Doggo mods", 0, do_page, DOGGO, from, low);
    for (int i = 0; i < mod_n; i++) if (own_tab(&mods[i])) tab(&y, m == &mods[i], -1, mods[i].name, 0, do_show, i, from, low);
    board_clip(-1e9f, 1e9f);
    for (int k = 0; k < 2 && side_most > 0; k++) {
        float w = SIDE / 2 - 36, x = k ? SIDE / 2 + 6 : 30;
        int lit = hit(x, low + 6, w, 54, do_side, k ? 78 : -78, 1, 1);
        board_box(x, low + 6, w, 54, 12, lit ? LIT : TILE);
        board_pic(k ? P_I_DOWN : P_I_UP, x + w / 2 - 16, low + 17, 32, 32, lit ? INK : WHITE);
    }
}
static void draw(void)
{
    static float (*const pages[PAGES])(float) = { mods_page, get_page, updates_page, 0, about_page, doggo_page, mod_page, keys_page };
    hot_n = 0;
    board_start();
    board_shade(20, 26, W - 40, H - 36, 110, 0x00000090);
    board_box(0, 0, W, H, 36, EDGE);
    board_box(6, 6, W - 12, H - 12, 31, CLOTH);
    board_clip(TOP + 6, LOW);
    float from = TOP + 22 - scroll, y;
    if (page == SETTINGS) {
        if (strcmp(mod_file, SELF)) { strcpy(mod_file, SELF); refresh(); }
        y = settings_of(from - 14);
        y = words(y + 6, "The settings of the other mods are on their pages, under Your mods.", QUIET);
    } else y = pages[page](from);
    all_high = y - from + 20;
    float most = fmaxf(0, all_high - see());
    if (scroll > most) { scroll = most; dirty = 1; }
    board_clip(-1e9f, 1e9f);

    board_box(6, 6, W - 12, TOP - 6, 31, DEEP);
    board_box(6, 60, W - 12, TOP - 60, 0, DEEP);
    board_box(6, TOP, SIDE - 6, H - TOP - 6, 31, DEEP);
    board_box(6, TOP, SIDE - 6, 60, 0, DEEP);
    board_pic(P_I_PAW, 36, 32, 62, 62, BRASS);
    board_text(118, 80, 58, F_HEAD, WHITE, "Doggo Loader");
    const char *t = now_s() < said_until ? said : get_ready() ? "Start the game again to use what is new" : "";
    board_right(W - 306, 74, 28, F_TEXT, now_s() < said_until ? BRASS : QUIET, cut(t, 28, F_TEXT, W - 850));
    int lit = hit(W - 116, 22, 82, 82, do_close, 0, 0, 1);
    if (lit) board_box(W - 116, 22, 82, 82, 20, LIT);
    board_pic(P_I_CLOSE, W - 98, 40, 46, 46, lit ? INK : WHITE);
    float dw = 150, dx = W - 134 - dw;
    lit = hit(dx, 28, dw, 70, do_dock, !docked, 0, 1);
    board_box(dx, 28, dw, 70, 16, lit ? LIT : TILE);
    board_mid(dx + dw / 2, 74, 32, F_BOLD, lit ? INK : WHITE, docked ? "Float" : "Dock");
    side_tabs();
    board_text(38, H - 34, 24, F_TEXT, QUIET, "Version " VERSION);
    if (!docked) {
        board_box(W / 2 - 300, H + 22, 600, 34, 17, taken || on_grip ? LIT : EDGE);
        board_mid(W / 2, H + 47, 24, F_BOLD, taken || on_grip ? INK : QUIET, "Hold here to move it");
    }
    if (all_high > LOW - TOP + 1) {
        float bx = W - 82, way = LOW - TOP - 240, b = bar_high();
        arrow(bx, TOP + 26, P_I_UP, -150);
        arrow(bx, LOW - 86, P_I_DOWN, 150);
        hit(bx - 6, TOP + 104, 70, way + 12, do_bar, 0, 1, 1);
        board_box(bx + 24, TOP + 110, 10, way, 5, DEEP);
        board_box(bx + 24, TOP + 110 + (way - b) * clamp01(scroll / fmaxf(1, all_high - see())), 10, b, 5, EDGE);
    }
    board_show(&board, "DoggoLoader_Menu", W, H + (docked ? 0 : BAR), 600, 0);
}

// ---- where it stands ----

static void *board_tr(void) { return go_transform(il2_held(board.go)); }
/// To the right of the board of DoggoLeveling, turned towards you and a little smaller, so that both are easy to see.
static void next_to(void *other)
{
    const float far = 1.5f, half = .99f, part = .75f;        // how far that board is from you, and half as wide as it is
    V3 at = game_pos(other);
    Q4 q = game_turn(other);
    float s = game_size(other).x;
    if (!(s > .05f)) s = 1;
    size_ = s * part * my.size;
    float turn = (atanf(half / far) + atanf(W / 2000 * part * my.size / far)) * 180 / PI + 3;
    Q4 way = qmul(q, qturn(0, turn, 0));
    V3 you = vsub(at, qrot(q, (V3){ 0, 0, far * s }));
    void *tr = board_tr();
    game_scale(tr, (V3){ size_, size_, size_ });
    game_place(tr, vadd(you, qrot(way, (V3){ 0, 0, far * s })), way);
    game_with(tr, other);
}
static int in_front(Board *b, float away, float down, float size, float *out)
{
    void *eye = game_eyes(), *tr = go_transform(il2_held(b->go));
    if (!eye || !tr) return 0;
    V3 at = game_pos(eye), to = game_forward(eye);
    float l = sqrtf(to.x * to.x + to.z * to.z);
    if (l < .01f) { to.x = 0; to.z = 1; l = 1; }
    Q4 turn = qturn(0, atan2f(to.x / l, to.z / l) * 180 / PI, 0);
    float near = game_room(at, turn, b->w, b->h, away), s = near / away;
    game_scale(tr, (V3){ s * size, s * size, s * size });
    game_place(tr, vadd(at, qrot(turn, (V3){ 0, -down * s, near })), turn);
    game_with(tr, eye);
    if (out) *out = s * size;
    return 1;
}
static void on_hand(float how)
{
    V3 h;
    Q4 q;
    void *eye = game_eyes(), *tr = board_tr();
    if (!eye || !tr || !game_hand(0, &h, &q)) return;
    size_ = my.dock_size;
    if (how >= 1) game_with(tr, eye);                        // a part of what you move with: it does not lag behind when you fly or walk, only the shaking of the hand is smoothed
    V3 at = vup(h, H / 2000 * size_ + .09f), was = game_pos(tr), e = game_pos(eye);
    V3 now = vlerp(was, at, how);
    game_scale(tr, (V3){ size_, size_, size_ });
    game_place(tr, now, qlook(vsub(now, e)));
}
static void place(void)
{
    taken = 0;
    void *other = leveling ? go_transform(game_find(leveling_board)) : 0;
    along = other != 0;
    docked = my.dock && game_headset();
    dirty = 1;
    if (docked) { on_hand(1); return; }
    if (along) { next_to(other); return; }
    in_front(&board, 1.5f, .05f, my.size, &size_);
}

// ---- the pointer: only the right hand ----

static int pointing, pulled, was_pulled;
static V3 hand_at, hand_way;
static float hand_far;
static void point_away(void) { board_gone(&dot); board_gone(&beam); pointing = 0; }
static int aim(float *x, float *y, int *click)
{
    Q4 turn;
    int pull = game_button(RTRIGGER);
    *click = pull && !was_pulled;
    pulled = was_pulled = pull;
    void *tr = board_tr();
    if (!tr || !game_hand(1, &hand_at, &turn)) { point_away(); return 0; }
    Q4 q = game_turn(tr), back = { -q.x, -q.y, -q.z, q.w };
    hand_way = qrot(turn, (V3){ 0, 0, 1 });
    V3 o = qrot(back, vsub(hand_at, game_pos(tr))), d = qrot(back, hand_way);
    float t = d.z > .05f ? -o.z / d.z : -1;
    *x = (o.x + d.x * t) / size_ * 1000 + board.w / 2;
    *y = board.h / 2 - (o.y + d.y * t) / size_ * 1000;
    if (t < 0 || t > 6 || *x < -20 || *y < -20 || *x > board.w + 20 || *y > board.h + 20) { point_away(); return 0; }
    pointing = 1;
    hand_far = t;
    if (!board_there(&dot)) { board_start(); board_box(0, 0, 26, 26, 13, INK); board_box(4, 4, 18, 18, 9, BRASS); board_show(&dot, "DoggoLoader_Pointer", 26, 26, 620, 0); game_with(go_transform(il2_held(dot.go)), game_eyes()); }
    if (!board_there(&beam)) { board_start(); board_box(0, 0, 1000, 3, 0, BRASS); board_show(&beam, "DoggoLoader_Beam", 1000, 3, 615, 0); game_with(go_transform(il2_held(beam.go)), game_eyes()); }      // they move with you too
    void *p = go_transform(il2_held(dot.go)), *b = go_transform(il2_held(beam.go));
    game_scale(p, (V3){ size_, size_, size_ });
    game_place(p, vadd(hand_at, vmul(hand_way, t - .004f)), q);
    // the beam is a thin strip: it lies along the way your hand points, with its flat side to your eyes
    void *eye = game_eyes();
    V3 mid = vadd(hand_at, vmul(hand_way, t / 2)), n = eye ? vsub(mid, game_pos(eye)) : (V3){ 0, 0, 1 };
    n = vunit(vsub(n, vmul(hand_way, vdot(n, hand_way))));
    V3 up = vcross(n, hand_way);                             // x along the way, z away from you, y what is left
    float m[3][3] = { { hand_way.x, up.x, n.x }, { hand_way.y, up.y, n.y }, { hand_way.z, up.z, n.z } }, w = m[0][0] + m[1][1] + m[2][2];
    Q4 r;
    if (w > 0) { float s = sqrtf(w + 1) * 2; r = (Q4){ (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, s / 4 }; }
    else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) { float s = sqrtf(1 + m[0][0] - m[1][1] - m[2][2]) * 2; r = (Q4){ s / 4, (m[0][1] + m[1][0]) / s, (m[0][2] + m[2][0]) / s, (m[2][1] - m[1][2]) / s }; }
    else if (m[1][1] > m[2][2]) { float s = sqrtf(1 + m[1][1] - m[0][0] - m[2][2]) * 2; r = (Q4){ (m[0][1] + m[1][0]) / s, s / 4, (m[1][2] + m[2][1]) / s, (m[0][2] - m[2][0]) / s }; }
    else { float s = sqrtf(1 + m[2][2] - m[0][0] - m[1][1]) * 2; r = (Q4){ (m[0][2] + m[2][0]) / s, (m[1][2] + m[2][1]) / s, s / 4, (m[1][0] - m[0][1]) / s }; }
    game_scale(b, (V3){ t, 1, 1 });
    game_place(b, mid, r);
    return 1;
}

// ---- open, shut, every frame ----

static void close_menu(void)
{
    point_away();
    board_gone(&board);
    if (page == KEYS) page = page_back;
    open_ = along = taken = 0;
    ox = oy = -1;
}
static int open_menu(void)
{
    if (open_) return 1;
    if (!board_ready() || !game_eyes()) return 0;
    game_menu_shut();
    board_gone(&note_board);
    said_until = 0;
    *sure = 0;
    was_pulled = 1;                                          // a trigger that is held already does not press anything
    read_own();
    refresh();
    docked = my.dock && game_headset();
    draw();
    if (!board_there(&board)) { say("the menu could not be drawn"); close_menu(); return 0; }
    open_ = 1;
    place();
    next_draw = 0;
    static int first;
    if (!first++) say("the menu is open");
    return 1;
}
static void notes(void)
{
    if (open_ || now_s() > said_until || !*said) { if (note_board.go) board_gone(&note_board); return; }
    if (board_there(&note_board) || !board_ready() || !game_eyes()) return;
    float w = 900, h = 0;
    char s[260];
    snprintf(s, sizeof s, "%s. Hold X for the menu.", said);
    for (int i = 0; i < 2; i++) {
        board_start();
        if (i) { board_box(0, 0, w, h, 26, EDGE); board_box(5, 5, w - 10, h - 10, 22, CLOTH); }
        board_pic(P_I_PAW, 34, 30, 60, 60, BRASS);
        board_text(120, 62, 40, F_HEAD, WHITE, "Doggo Loader");
        h = 90 + board_words(120, 82, w - 160, 32, 42, F_TEXT, WHITE, s, 1) + 24;
    }
    if (board_show(&note_board, "DoggoLoader_Note", w, h, 600, 0)) in_front(&note_board, 1.6f, .35f, 1, 0);
}
void menu_tick(float dt)
{
    static double held, next_find;
    double now = now_s();
    int x = game_button(X_BUTTON);
    press_tick(now);
    if (!leveling_here && my.with) {                         // with DoggoLeveling there X opens that, and this comes along
        if (!x) held = 0; else if (held == 0) held = now; else if (held > 0 && now - held > .7) { held = -1; if (open_) close_menu(); else if (!open_menu()) say("the menu can't be shown here"); }
    }
    if (asked) { asked = 0; if (!open_ && !open_menu()) say("the menu can't be shown here"); }
    if (leveling_here && now >= next_find) {
        next_find = now + (x || leveling ? .1 : .5);
        int there = game_find(leveling_board) != 0;
        if (there != leveling) {
            leveling = there;
            if (!there) { if (along) close_menu(); }
            else if (my.with) { if (!open_) open_menu(); else place(); }
        }
    }
    game_still(open_ || leveling);
    hide_left = leveling;                                    // in the menu of DoggoLeveling too only the right hand points
    if (!open_) { hide_right = pulled && game_button(RTRIGGER) && hide_right; hide_stick = 0; notes(); return; }
    if (!board_there(&board) || (leveling && !along) || game_menu()) { close_menu(); return; }      // another level, or another menu was opened
    if (docked != (my.dock && game_headset())) place();
    if (docked) on_hand(1 - expf(-dt * 14));
    int stick = game_button(RDOWN) - game_button(RUP);
    if (stick && (pointing || !leveling)) { float by = (float)stick * 1500 * fminf(dt, .05f); if (ox >= 0 && ox < SIDE && side_most > 0) do_side((long)by); else roll(by); dirty = 1; }
    hide_stick = pointing && leveling;
    if (taken) {
        Q4 turn;
        void *eye = game_eyes(), *tr = board_tr();
        if (game_button(RTRIGGER) && eye && game_hand(1, &hand_at, &turn)) {
            hand_way = qrot(turn, (V3){ 0, 0, 1 });
            V3 at = vadd(vadd(hand_at, vmul(hand_way, taken_far)), qrot(game_turn(tr), taken_off)), to = vsub(at, game_pos(eye));
            to.y = 0;
            game_place(tr, at, vlen(to) > .01f ? qlook(to) : game_turn(tr));
            void *p = go_transform(il2_held(dot.go));
            if (p) game_place(p, vadd(hand_at, vmul(hand_way, taken_far - .004f)), game_turn(tr));
            if (now >= next_draw) { next_draw = now + .5; draw(); }
            return;
        }
        taken = 0; was_pulled = 0; dirty = 1;
    }
    float px, py;
    int click;
    if (aim(&px, &py, &click)) {
        ox = px; oy = py;
        int g = !docked && oy > H + 4 && ox > W / 2 - 330 && ox < W / 2 + 330;
        if (g != on_grip) { on_grip = g; dirty = 1; }
        if (g && click) {
            void *tr = board_tr();
            Q4 q = game_turn(tr), back = { -q.x, -q.y, -q.z, q.w };
            taken = 1; taken_far = hand_far;
            taken_off = qrot(back, vsub(game_pos(tr), vadd(hand_at, vmul(hand_way, taken_far))));
            return;
        }
        int i = hot_n;
        while (--i >= 0) { const Hot *h = &hot[i]; if (!h->fixed && (oy < TOP + 8 || oy > LOW)) continue; if (ox >= h->x && ox < h->x + h->w && oy >= h->y && oy < h->y + h->h) break; }
        if (i != over_at) { over_at = i; dirty = 1; }
        if (click) { rolls = i >= 0 && hot[i].rolls; if (rolls) { rolls_x = hot[i].x; rolls_y = hot[i].y; } } else if (!pulled) rolls = 0;
        if (i >= 0 && (click || (rolls && hot[i].rolls && fabsf(hot[i].x - rolls_x) < 90 && fabsf(hot[i].y - rolls_y) < 2 && now > roll_at))) {
            roll_at = now + (hot[i].h > 100 ? .05 : click ? .4 : .07);
            char s[80];
            strcpy(s, sure);
            Hot h = hot[i];
            h.go(h.arg);
            if (!strcmp(s, sure)) *sure = 0;
            dirty = 1;
            if (!open_) { hide_right = 1; return; }
        }
    } else if (over_at >= 0 || on_grip || ox >= 0 || rolls) { rolls = on_grip = 0; over_at = -1; ox = oy = -1; dirty = 1; }
    hide_right = pointing || (hide_right && pulled);         // the trigger that presses here does not shoot
    if (!dirty && now < next_draw) return;
    dirty = 0;
    next_draw = now + (get_busy() ? .25 : .5);
    draw();
}
