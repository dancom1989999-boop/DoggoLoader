// The menu, the downloads and the list with a pretend game. gcc ... tests/menu_test.c src/get.c src/core.c src/board.c -lm -lpthread
#define nice unistd_nice
#include <unistd.h>
#undef nice
#include "../src/core.h"
#include "../src/game.h"
#include "../src/get.h"
#include "../src/menu.h"
#include "../src/models.h"
#include "../src/menu.c"
#include "../src/vec.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int good, bad;
#define IS(x, ...) do { if (x) good++; else { bad++; printf("WRONG (%d) ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static char logged[60000];
void say(const char *f, ...) { va_list a; va_start(a, f); size_t n = strlen(logged); if (n < sizeof logged - 500) { vsnprintf(logged + n, 400, f, a); strcat(logged, "\n"); } va_end(a); }
// ---- a pretend game ----
typedef struct { void *klass, *alive; char name[40]; V3 at, size; Q4 turn; int is, n; unsigned char *data; } Obj;      // alive stands where a Unity object has its pointer; is: 1 object, 2 place of it
typedef struct { void *klass, *none, *b; uint32_t n, pad; void *items[]; } Arr;
static Obj *objs[4000]; static int obj_n; static void *handles[8000]; static uint32_t handle_n = 1;
static double t_ = 100; double now_s(void) { return t_; }
static int buttons, still, menu_, headset = 1;
static V3 hand[2] = { { -.2f, 1.1f, .3f }, { .2f, 1.1f, .2f } }; static Q4 handq[2] = { { 0, 0, 0, 1 }, { 0, 0, 0, 1 } };
static Obj eye = { .alive = &eye, .at = { 0, 1.6f, 0 }, .turn = { 0, 0, 0, 1 }, .size = { 1, 1, 1 }, .is = 2 }, *lev;
int hide_right, hide_left, hide_stick;
int game_button(int b) { return (buttons & b) != 0; }
static Obj *obj(const char *n) { Obj *o = calloc(1, sizeof *o); o->alive = o; o->is = 1; o->turn.w = 1; o->size = (V3){ 1, 1, 1 }; snprintf(o->name, sizeof o->name, "%s", n); if (obj_n < 4000) objs[obj_n++] = o; return o; }
void *thing(const char *n, void *p, V3 at, void *m, void *mat) { (void)p; (void)m; (void)mat; Obj *o = obj(n); o->at = at; return o; }
void game_destroy(void *o) { if (o) ((Obj *)o)->alive = 0; }
void *go_transform(void *o) { return il2_alive(o) ? o : 0; }
void *game_eyes(void) { return &eye; }
V3 game_pos(void *o) { return o ? ((Obj *)o)->at : (V3){ 0, 0, 0 }; } V3 game_size(void *o) { return ((Obj *)o)->size; } Q4 game_turn(void *o) { return ((Obj *)o)->turn; } V3 game_forward(void *o) { return qrot(((Obj *)o)->turn, (V3){ 0, 0, 1 }); }
void game_place(void *o, V3 a, Q4 q) { if (o) { ((Obj *)o)->at = a; ((Obj *)o)->turn = q; } } void game_scale(void *o, V3 s) { if (o) ((Obj *)o)->size = s; } void game_with(void *a, void *b) { (void)a; (void)b; }
void *game_find(const char *n) { return lev && lev->alive && !strcmp(n, lev->name) ? lev : 0; }
int game_hand(int r, V3 *a, Q4 *q) { if (!headset) return 0; *a = hand[r]; *q = handq[r]; return 1; } int game_headset(void) { return headset; }
float game_room(V3 f, Q4 q, float w, float h, float a) { (void)f; (void)q; (void)w; (void)h; return a; } void game_still(int y) { still = y; } int game_menu(void) { return menu_; } void game_menu_shut(void) { menu_ = 0; } static int quits; void game_quit(void) { quits++; }
void *texture_levels(const unsigned char *d, int b, int w, int h, int f, int l) { (void)d; (void)b; (void)w; (void)h; (void)f; (void)l; return obj("tex"); } void texture_slant(void *t, int n) { (void)t; (void)n; } void *shader_material(const char *s) { (void)s; return obj("mat"); } void material_queue(void *m, int q) { (void)m; (void)q; } void material_picture_only(void *a, void *b) { (void)a; (void)b; }
// il2: names are the methods
int il2_alive(void *o) { return o && ((Obj *)o)->alive; }
void *il2_class(const char *a, const char *b) { (void)a; return strdup(b); } void *il2_method(void *k, const char *n, int a, const char *f) { (void)a; (void)f; char *s = malloc(90); snprintf(s, 90, "%s.%s", (char *)k, n); return s; }
void *il2_type(void *k) { return k; } void *il2_new(void *k) { (void)k; return obj("new"); } void *il2_str(const char *s) { Obj *o = obj("s"); o->data = (unsigned char *)strdup(s); return o; }
uint32_t il2_hold(void *o) { handles[handle_n] = o; return handle_n < 7999 ? handle_n++ : handle_n; } void *il2_held(uint32_t h) { return h ? handles[h] : 0; } void il2_drop(uint32_t h) { if (h) handles[h] = 0; }
void *il2_array(void *k, int n) { (void)k; Arr *a = calloc(1, sizeof *a + (size_t)n * 16 + 16); a->none = a; a->n = (uint32_t)n; return a; }
int il2_count(void *a) { return a ? (int)*(uint32_t *)((char *)a + 3 * sizeof(void *)) : 0; } void **il2_items(void *a) { return (void **)((char *)a + 4 * sizeof(void *)); }
// GitHub
static char list[4000]; static unsigned char big_file[3 * (1 << 20) + 777], map_file[1500000]; static int net = 1, asked_n, broken; static char url_[300], range[60];
typedef struct { void *k, *alive; unsigned char v[8]; } Box; static void *box(int v) { Box *b = calloc(1, sizeof *b); b->alive = b; b->v[0] = (unsigned char)v; return b; }
static double sent;
void *il2_call(void *m, void *self, void **a)
{
    const char *n = m; (void)self;
    if (!strcmp(n, "UnityWebRequest.Get")) { asked_n++; snprintf(url_, sizeof url_, "%s", ((Obj *)a[0])->data); *range = 0; return obj("req"); }
    if (!strcmp(n, "UnityWebRequest.SetRequestHeader")) { if (!strcmp((char *)((Obj *)a[0])->data, "Range")) snprintf(range, sizeof range, "%s", ((Obj *)a[1])->data); return 0; }
    if (!strcmp(n, "UnityWebRequest.SendWebRequest")) { sent = t_; return 0; }
    if (!strcmp(n, "UnityWebRequest.get_isDone")) return box(t_ - sent > .1);
    if (!strcmp(n, "UnityWebRequest.get_isNetworkError")) return box(!net);
    if (!strcmp(n, "UnityWebRequest.get_isHttpError")) return box(0);
    if (!strcmp(n, "UnityWebRequest.get_downloadHandler")) return obj("h");
    if (!strcmp(n, "DownloadHandlerBuffer.GetData")) {
        const unsigned char *d = (unsigned char *)list; unsigned from = 0, to = (unsigned)strlen(list) - 1;
        if (*range) { sscanf(range, "bytes=%u-%u", &from, &to); d = strstr(url_, "maps") ? map_file : big_file; }
        Arr *r = calloc(1, sizeof *r + to - from + 9); r->none = r; r->n = to - from + 1; memcpy(r->items, d + from, r->n);
        if (broken && *range) ((unsigned char *)r->items)[5] ^= 1;
        return r;
    }
    return 0;
}
// ---- pictures of it ----
extern int dump(const char *file);
static void put(const char *p, const char *s) { FILE *f = fopen(p, "wb"); fputs(s, f); fclose(f); }
static int is_file(const char *p, const void *d, size_t n) { FILE *f = fopen(p, "rb"); if (!f) return 0; char *b = malloc(n + 1); size_t k = fread(b, 1, n + 1, f); fclose(f); int ok = k == n && !memcmp(b, d, n); free(b); return ok; }
static void ticks(int n, float dt) { for (int i = 0; i < n; i++) { t_ += dt; get_tick(); menu_tick(dt); usleep(200); } }
static Obj *find_obj(const char *n) { for (int i = obj_n; i-- > 0;) if (objs[i]->alive && !strcmp(objs[i]->name, n)) return objs[i]; return 0; }
/// Points the right hand at this place of the board.
static void point(float x, float y)
{
    Obj *b = find_obj("DoggoLoader_Menu"); if (!b) return;
    float hh = 1150 + (find_obj("DoggoLoader_Menu") && fabsf(b->size.x - .32f) < .001f ? 0 : 74);
    V3 at = vadd(b->at, qrot(b->turn, vmul((V3){ (x - 850) / 1000, (hh / 2 - y) / 1000, 0 }, b->size.x))), way = vunit(vsub(at, hand[1]));
    handq[1] = qlook(way);
}
static int find_hot(Do go, long arg) { for (int i = 0; i < hot_n; i++) if (hot[i].go == go && hot[i].arg == arg) return i; return -1; }
/// Scrolls to this button and points at it.
static int to(Do go, long arg)
{
    for (int k = 0; k < 60; k++) {
        int i = find_hot(go, arg);
        if (i >= 0 && (hot[i].fixed || (hot[i].y > TOP + 20 && hot[i].y + hot[i].h < LOW - 10))) { point(hot[i].x + hot[i].w / 2, hot[i].y + hot[i].h / 2); ticks(2, .02f); return 1; }
        point(800, 1140); buttons |= i >= 0 && hot[i].y < TOP + 20 ? RUP : RDOWN; ticks(4, .02f); buttons &= ~(RUP | RDOWN);
    }
    return 0;
}
static int do_it(Do go, long arg) { if (!to(go, arg)) return 0; buttons |= RTRIGGER; ticks(1, .02f); buttons &= ~RTRIGGER; ticks(2, .02f); return 1; }
static void until(int n) { for (int k = 0; k < 4000 && get_ready() < n; k++) { ticks(1, .06f); usleep(500); } }
static void press(float x, float y) { point(x, y); ticks(2, .02f); buttons |= 0x200000; ticks(1, .02f); buttons &= ~0x200000; ticks(2, .02f); }
#define A(n) "aoq/" n
static void sha_of(const void *d, size_t n, char *h) { FILE *f = fopen(BASE "x", "wb"); fwrite(d, 1, n, f); fclose(f); sha_file(BASE "x", h); remove(BASE "x"); }
#ifdef PICTURES
#include "dump.inc"
#define PIC(n) do { ticks(30, .02f); picture_(n); } while (0)
#else
#define PIC(n) (void)0
#endif
int main(void)
{
    system("rm -rf " BASE "; mkdir -p " MODS " " CONFIGS " " OWN);
    for (size_t i = 0; i < sizeof big_file; i++) big_file[i] = (unsigned char)(i * 7 ^ i >> 9);
    for (size_t i = 0; i < sizeof map_file; i++) map_file[i] = (unsigned char)(i * 3 ^ i >> 5);
    memcpy(map_file, "DGMP\1\0\0\0" "1.86.0\0\0\0\0\0\0\0\0\0\0", 24);
    char h1[65], h2[65];
    sha_of(big_file, sizeof big_file, h1); sha_of(map_file, sizeof map_file, h2);
    snprintf(list, sizeof list, "# list\n[libdoggoleveling.so]\nname=DoggoLeveling\nauthor=doggo\nabout=Levels, coins, perks, bosses, a dungeon, games and more.\nversion=1.96.0\nurl=https://x.y/leveling\nsha256=%s\nsize=%u\ncomes=yes\nnews=A new cave.\n[doggomaps.pak]\nname=Doggo Maps\nauthor=doggo\nabout=The better maps of DoggoLeveling.\nversion=1.86.0\nurl=https://x.y/maps\nsha256=%s\nsize=%u\ncomes=yes\nneeds=libdoggoleveling.so\n[libfast.so]\nname=Fast Hooks\nabout=Your hooks fly faster.\nversion=2.0\nurl=https://x.y/fast\nsha256=%s\nsize=%u\nnews=Even faster.\n", h1, (unsigned)sizeof big_file, h2, (unsigned)sizeof map_file, h1, (unsigned)sizeof big_file);
    put(MODS SELF, "me"); put(MODS "libfast.so", "old fast"); put(CONFIGS "fast.meta.json", "{\"display_name\":\"Fast Hooks\",\"version\":\"1.0\",\"author\":\"someone\",\"description\":\"Your hooks fly faster.\"}");
    put(CONFIGS "fast.json", "{\"entries\":[{\"key\":\"FastEnabled\",\"type\":\"bool\",\"value\":true,\"description\":\"Use it.\"},{\"key\":\"HookSpeed\",\"type\":\"float\",\"value\":2.5,\"description\":\"How fast.\"},{\"key\":\"Count\",\"type\":\"int\",\"value\":3,\"description\":\"How many.\"},{\"key\":\"Label\",\"type\":\"string\",\"value\":\"hi\",\"description\":\"A name.\"},{\"key\":\"SpawnTitanNow\",\"type\":\"bool\",\"value\":false,\"description\":\"One titan.\"},{\"key\":\"Liar\",\"type\":\"bool\",\"value\":false,\"description\":\"A button that is none.\"}]}");
    put(CONFIGS "doggo_loader.json", "{\"entries\":[{\"key\":\"OpenMenu\",\"type\":\"bool\",\"value\":false},{\"key\":\"WithDoggoLeveling\",\"type\":\"bool\",\"value\":true,\"description\":\"Hold X: DoggoLeveling opens, and Doggo Loader next to it.\"},{\"key\":\"Docked\",\"type\":\"bool\",\"value\":false,\"description\":\"The menu is on your left hand.\"},{\"key\":\"Size\",\"type\":\"float\",\"value\":1.0,\"description\":\"How big the menu is in front of you.\"},{\"key\":\"SizeOnYourHand\",\"type\":\"float\",\"value\":0.32},{\"key\":\"UpdatesItself\",\"type\":\"bool\",\"value\":true},{\"key\":\"KeepDoggoLeveling\",\"type\":\"bool\",\"value\":true}]}");
    store_load();
    menu_leveling_here(0);
    // a new player: DoggoLeveling and the maps come by themselves
    until(2); ticks(20, .06f);
    IS(is_file(MODS LEVELING, big_file, sizeof big_file), "DoggoLeveling came"); IS(is_file(MODS "doggomaps.pak", map_file, sizeof map_file), "the maps came"); IS(get_ready() == 2 && store_known(LEVELING) && store_known("doggomaps.pak"), "two wait: %d", get_ready());
    IS(is_file(MODS "libfast.so", "old fast", 8), "other mods are not updated by themselves"); IS(get_state(&items[2]) == I_NEW && get_updates() == 1, "but it is shown");
    IS(find_obj("DoggoLoader_Note") || strstr(logged, "2 mods are ready"), "you are told"); IS(access(OWN "download.part", F_OK) && access(OWN "download.txt", F_OK), "nothing is left over");
    // hold X
    buttons = 4; ticks(20, .02f); IS(!menu_open(), "not at once"); ticks(20, .02f); IS(menu_open() && still, "hold X opens it, and you stand still"); ticks(60, .02f); IS(menu_open(), "once"); buttons = 0; ticks(3, .02f);
    Obj *b = find_obj("DoggoLoader_Menu"); IS(b && fabsf(b->at.z - 1.5f) < .01f && !find_obj("DoggoLoader_Note"), "in front of you"); PIC("mods");
    point(1500, 300); ticks(2, .02f); IS(find_obj("DoggoLoader_Pointer") && find_obj("DoggoLoader_Beam") && hide_right && !hide_left, "it points, and that trigger shoots nothing"); { Obj *d = find_obj("DoggoLoader_Beam"); V3 e1 = vadd(d->at, qrot(d->turn, (V3){ -d->size.x / 2, 0, 0 })), e2 = vadd(d->at, qrot(d->turn, (V3){ d->size.x / 2, 0, 0 })); IS(vdist(e1, hand[1]) < .01f && vdist(e2, find_obj("DoggoLoader_Pointer")->at) < .02f, "the beam goes from the hand to the dot"); }
    IS(do_it(do_page, GET) && page == GET, "Get mods"); PIC("get");
    IS(do_it(do_get, 2), "Update button"); ticks(3, .06f); PIC("updating"); until(3); ticks(20, .06f); IS(is_file(MODS "libfast.so", big_file, sizeof big_file) && is_file(OWN "backup/libfast.so", "old fast", 8) && get_ready() == 3, "it is updated"); PIC("updates2");
    IS(do_it(do_page, SETTINGS), "Settings"); PIC("settings"); IS(find_hot(do_set_switch, 1) >= 0 && find_hot(do_set_switch, 0) < 0, "without OpenMenu"); scroll = 5000; PIC("about"); scroll = 0; ticks(2, .02f);
    do_it(do_quit, 0); IS(!quits, "Close game asks first"); do_it(do_quit, 0); IS(quits == 1, "and closes it"); do_it(do_page, MODS_);
    { int y5 = find_hot(do_leveling, 0), yf = -1; for (int i = 0; i < mod_n; i++) if (!strcmp(mods[i].file, "libfast.so")) yf = find_hot(do_show, i); IS(y5 >= 0 && yf >= 0 && hot[y5].y < hot[yf].y && !strcmp(mods[0].file, LEVELING), "DoggoLeveling is above the others"); }
    IS(do_it(do_leveling, 0) && !strcmp(mod_file, LEVELING), "its tab"); PIC("leveling");
    for (int i = 0; i < mod_n; i++) if (!strcmp(mods[i].file, "libfast.so")) { do_it(do_show, i); break; }
    IS(page == MOD && !strcmp(mod_file, "libfast.so") && set_n == 6, "a mod with settings"); PIC("fast");
    Setting s; do_it(do_set_switch, 0); setting_get("libfast.so", "FastEnabled", &s); IS(!s.num, "a switch");
    IS(do_it(do_press, 4), "a button"); setting_get("libfast.so", "SpawnTitanNow", &s); IS(s.num == 1, "the mod is told"); setting_put("libfast.so", "SpawnTitanNow", "false"); ticks(40, .02f); IS(do_it(do_press, 4), "and again"); setting_get("libfast.so", "SpawnTitanNow", &s); IS(s.num == 1, "a second one"); setting_put("libfast.so", "SpawnTitanNow", "false"); ticks(250, .02f); IS(is_press(&sets[4]) && find_hot(do_set_switch, 4) < 0, "it stays a button"); PIC("fast2");
    IS(do_it(do_press, 5), "another"); ticks(250, .02f); IS(!is_press(&sets[5]) && do_it(do_set_switch, 5), "that stays on: a switch"); setting_get("libfast.so", "Liar", &s); IS(!s.num, "and goes off");
    do_it(do_set_step, 3); setting_get("libfast.so", "HookSpeed", &s); IS(s.num == 3, "plus: %g", s.num); do_it(do_set_step, 4); setting_get("libfast.so", "Count", &s); IS(s.num == 2, "minus: %g", s.num);
    to(do_set_step, 3); { int i = find_hot(do_set_step, 3); Hot h = hot[i]; point(700, h.y + 33); ticks(2, .02f); buttons = RTRIGGER; ticks(2, .02f); point(h.x + 30, h.y + 33); ticks(60, .02f); setting_get("libfast.so", "HookSpeed", &s); IS(s.num == 3, "sweeping over it changes nothing"); buttons = 0; ticks(2, .02f); buttons = RTRIGGER; ticks(60, .02f); buttons = 0; ticks(2, .02f); setting_get("libfast.so", "HookSpeed", &s); IS(s.num > 4, "holding it goes on: %g", s.num); }
    do_it(do_type, 1); IS(page == KEYS, "the keyboard"); do_it(do_clear, 0); do_it(do_key, 'x'); PIC("keys"); do_it(do_done, 0); IS(page == KEYS && *typing_bad, "not a number"); do_it(do_delete, 0); do_it(do_key, '7'); do_it(do_key, '.'); do_it(do_key, '5'); do_it(do_done, 0); setting_get("libfast.so", "HookSpeed", &s); IS(page == MOD && s.num == 7.5, "typed %g", s.num);
    do_it(do_type, 3); do_it(do_big, 0); do_it(do_key, 'A'); do_it(do_done, 0); setting_get("libfast.so", "Label", &s); IS(!strcmp(s.text, "hiA"), "a text: %s", s.text);
    scroll = 0; ticks(3, .02f); if (all_high > see() + 1) { IS(to(do_bar, 0), "the bar"); int i = find_hot(do_bar, 0); Hot h = hot[i]; point(h.x + 30, h.y + h.h - 4); ticks(2, .02f); buttons = RTRIGGER; ticks(5, .02f); float s1 = scroll; point(h.x + 30, h.y + 4); ticks(12, .02f); buttons = 0; ticks(2, .02f); IS(s1 > 50 && scroll < 5, "pull the bar %g %g", s1, scroll); point(800, 600); buttons = RDOWN; ticks(60, .02f); buttons = 0; ticks(2, .02f); IS(scroll > 50, "the stick"); PIC("scrolled"); }
    scroll = 0; ticks(40, .02f); long fi = mod_of("libfast.so") - mods; do_it(do_switch, fi); IS(is_file(MODS "disabledmods/libfast.so", big_file, sizeof big_file) && changed, "off"); fi = mod_of("libfast.so") - mods; do_it(do_page, MODS_); fi = mod_of("libfast.so") - mods; PIC("off"); IS(do_it(do_switch, fi) && page == MODS_, "from the list"); IS(is_file(MODS "libfast.so", big_file, sizeof big_file), "on");
    do_it(do_show, mod_of("libfast.so") - mods); do_it(do_remove, 0); IS(!access(MODS "libfast.so", F_OK), "asks first"); do_it(do_remove, 0); IS(access(MODS "libfast.so", F_OK) && page == MODS_, "gone"); put(MODS "libfast.so", "old fast");
    for (int i = 0; i < 14; i++) { char p[100], c[100]; snprintf(p, 100, MODS "libm%c.so", 'a' + i); put(p, "x"); snprintf(c, 100, CONFIGS "m%c.json", 'a' + i); put(c, "{\"entries\":[{\"key\":\"A\",\"type\":\"bool\",\"value\":true}]}"); }
    put(MODS "libdoggocontrol.so", "x"); do_it(do_page, MODS_); ticks(3, .02f); IS(side_most > 200, "many mods: the side scrolls"); PIC("many"); for (int i = 0; i < 40; i++) do_it(do_side, 78); IS(fabsf(side_scroll - side_most) < 1, "to its end"); IS(find_hot(do_leveling, 0) >= 0, "DoggoLeveling stays"); for (int i = 0; i < 40; i++) do_it(do_side, -78); IS(do_it(do_group, 0) && page == GROUP && !strcmp(group, "Doggo mods"), "Doggo mods");
    for (int i = 0; i < 14; i++) { char p[100]; snprintf(p, 100, MODS "libm%c.so", 'a' + i); remove(p); }
    // tabs that you choose
    remove(MODS "libdoggocontrol.so"); put(MODS "libplain.so", "x"); put(MODS "libred.so", "x"); put(CONFIGS "red.json", "{\"entries\":[{\"key\":\"A\",\"type\":\"bool\",\"value\":true}]}"); do_it(do_page, MODS_); ticks(30, .02f);
#define N(f) ((int)(mod_of(f) - mods))
    IS(group_n == 0 && tab_of(mod_of("libplain.so")) == 0 && !*tab_of(mod_of("libred.so")), "at first: its own tab, or none"); IS(do_it(do_page, TABS_) && page == TABS_, "the page for it");
    IS(do_it(do_new_tab, N("libfast.so")) && page == KEYS, "New tab"); do_it(do_done, 0); IS(page == KEYS && *typing_bad, "it needs a name"); do_it(do_key, 'M'); do_it(do_key, 'i'); do_it(do_key, 'x'); do_it(do_done, 0); IS(page == TABS_ && group_n == 1 && !strcmp(groups[0], "Mix"), "made: %d %s", group_n, groups[0]);
    IS(do_it(do_tab_step, N("libplain.so") * 2 + 1) && tab_of(mod_of("libplain.so")) && !strcmp(tab_of(mod_of("libplain.so")), "Mix"), "the other one into it"); do_it(do_tab_step, N("libred.so") * 2 + 1); IS(!tab_of(mod_of("libred.so")) && find_hot(do_show, N("libred.so")) < 0, "no tab"); PIC("tabs");
    IS(do_it(do_group, 0) && page == GROUP && !strcmp(group, "Mix") && find_hot(do_switch, N("libplain.so")) >= 0, "the tab opens"); PIC("group"); IS(do_it(do_show, N("libfast.so")) && page == MOD && find_hot(do_back, 0) < 0 && find_hot(do_this_group, 0) >= 0, "a mod of it"); PIC("gmod"); IS(do_it(do_this_group, 0) && page == GROUP, "and back to all");
    do_it(do_page, MODS_); do_it(do_page, TABS_); do_it(do_rename, 0); do_it(do_big, 0); do_it(do_key, 'X'); do_it(do_done, 0); IS(group_n == 1 && !strcmp(groups[0], "MixX") && !strcmp(group, "MixX"), "renamed: %s", groups[0]);
    tabs_again(); refresh(); IS(group_n == 1 && !strcmp(groups[0], "MixX") && !tab_of(mod_of("libred.so")), "kept in the file");
    do_it(do_apart, 0); IS(group_n == 1, "asks"); do_it(do_apart, 0); IS(!group_n && !*tab_of(mod_of("libfast.so")) && !tab_of(mod_of("libplain.so")), "taken apart"); put(MODS "libdoggofly.so", "x"); do_it(do_page, MODS_); do_it(do_page, TABS_); ticks(30, .02f); { int pl = N("libplain.so"), fl = N("libdoggofly.so"); IS(group_n == 1 && find_hot(do_tab_step, fl * 2) < 0 && find_hot(do_apart, 0) < 0 && find_hot(do_rename, 0) < 0, "the Doggo mods stay"); for (int k = 0; k < 5; k++) { do_it(do_tab_step, pl * 2 + (k & 1 ? 0 : 1)); const char *t = tab_of(&mods[pl]); IS(!t || !*t, "nobody else gets in"); } } tab_put("libdoggofly.so", "x"); IS(!strcmp(tab_of(mod_of("libdoggofly.so")), DOGGOS), "not from the file either"); { char c[30] = "doggo MODS"; tab_clean(c); IS(!*c, "that name is taken"); } remove(MODS "libdoggofly.so"); strcpy(group, "gone"); go_page(GROUP); ticks(3, .02f); IS(all_high > 0, "an empty tab is no error");
    remove(MODS "libplain.so"); remove(MODS "libred.so"); do_it(do_page, MODS_);
    // close with its button, and the trigger stays hidden until it is let go
    point(1660, 63); ticks(2, .02f); buttons = 0x200000; ticks(2, .02f); IS(!menu_open() && hide_right, "closed"); buttons = 0; ticks(2, .02f); IS(!hide_right && !still, "and everything is as before");
    // beside DoggoLeveling
    menu_leveling_here(1); buttons = 4; ticks(60, .02f); IS(!menu_open(), "with DoggoLeveling there X is for that"); buttons = 0;
    lev = obj("DoggoLeveling"); lev->at = (V3){ 0, 1.55f, 1.5f }; ticks(40, .02f); b = find_obj("DoggoLoader_Menu"); IS(menu_open() && b && hide_left && still, "comes along, and there the left hand does not point");
    if (b) { double ang = atan2(b->at.x, b->at.z) * 57.3; IS(ang > 50 && ang < 75 && fabsf(b->size.x - .75f) < .01f && fabsf(yaw_of(qrot(b->turn, (V3){ 0, 0, 1 })) - (float)ang) < 1, "next to it, turned to you: %.0f", ang); }
    point(800, 500); ticks(3, .02f); IS(hide_stick, "the stick is ours while you point here"); handq[1] = qturn(0, 180, 0); ticks(3, .02f); IS(!hide_stick && !hide_right, "and not when you don't"); PIC("beside");
    lev->alive = 0; ticks(40, .02f); IS(!menu_open() && !hide_left && !still, "closes with it");
    lev->alive = lev; ticks(40, .02f); point(1660, 63); ticks(2, .02f); buttons = 0x200000; ticks(2, .02f); buttons = 0; ticks(60, .02f); IS(!menu_open(), "closed by you: stays closed"); lev->alive = 0; ticks(40, .02f);
    // dock
    menu_ask(); ticks(3, .02f); IS(menu_open(), "from the button in the game's menu"); press(1700 - 134 - 75, 63); b = find_obj("DoggoLoader_Menu"); setting_get(SELF, "Docked", &s); IS(s.num == 1 && b && fabsf(b->size.x - .32f) < .001f && fabsf(b->at.x + .2f) < .02f && b->at.y > 1.2f, "Dock"); hand[0].x = .1f; ticks(60, .02f); IS(fabsf(b->at.x - .1f) < .01f, "goes along with your hand"); PIC("dock"); hand[1] = (V3){ .15f, 1.2f, 0 };
    press(1700 - 134 - 75, 63); setting_get(SELF, "Docked", &s); IS(s.num == 0 && fabsf(find_obj("DoggoLoader_Menu")->at.z - 1.5f) < .02f, "Float");
    // carry it
    hand[1] = (V3){ .2f, 1.1f, .2f }; b = find_obj("DoggoLoader_Menu"); point(850, 1190); ticks(2, .02f); buttons = 0x200000; ticks(1, .02f); V3 p0 = b->at; hand[1].x += .4f; ticks(5, .02f); IS(fabsf(b->at.x - p0.x - .4f) < .02f, "carry %g", b->at.x - p0.x); buttons = 0; ticks(3, .02f); V3 p1 = b->at; hand[1].x -= .4f; ticks(5, .02f); IS(vdist(p1, b->at) < .001f, "stays there");
    menu_ = 1; ticks(3, .02f); IS(!menu_open(), "the game's menu comes: this one goes"); menu_ = 0;
    // no internet, then a file that is not right
    remove(MODS "libfast.so"); put(MODS "libfast.so", "old fast"); net = 0; get_look(); ticks(100, .06f); IS(strstr(get_status(), "could not be read") != 0 && item_n == 3, "no internet: the list stays");
    net = 1; memcpy(strstr(list, "[libfast.so]"), "[libtest.so]", 12); ticks(3, .06f); get_look(); ticks(20, .06f); broken = 1; get_item("libtest.so"); for (int k = 0; k < 3000 && !strstr(logged, "not arrive"); k++) { ticks(1, .06f); usleep(500); } ticks(5, .06f);
    IS(strstr(logged, "did not arrive as it should") && access(MODS "libtest.so", F_OK) && access(OWN "download.part", F_OK), "a file that is not right is thrown away"); broken = 0; get_item("libtest.so"); until(4); IS(is_file(MODS "libtest.so", big_file, sizeof big_file), "and it can be tried again");
    if (bad) puts(logged);
    printf("%d right, %d wrong\n", good, bad);
    return bad;
}
