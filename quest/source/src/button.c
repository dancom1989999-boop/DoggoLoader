#include "button.h"
#include "board.h"
#include "game.h"
#include "menu.h"
#include "vec.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

typedef struct { float x, y, w, h; } Rect;
static int off = 1, failed;
static uint32_t h_button;
static Board paw;
static double next;
static void *t_button, *t_text, *m_find, *m_count, *m_child, *m_name, *m_set_name, *m_copy, *m_with, *m_lpos, *m_set_lpos, *m_lscale, *m_get, *m_get_in, *m_set_text, *m_get_text, *m_rect, *m_go, *m_on, *m_point;
static void *kept(void *k) { void *t = il2_type(k); return t ? il2_held(il2_hold(t)) : 0; }

static void (*old_press)(void *, void *);
static void on_press(void *self, void *m)
{
    void *go = il2_alive(self) && m_go ? il2_call(m_go, self, 0) : 0;
    if (go && h_button && go == il2_held(h_button)) { menu_ask(); return; }      // not what the copied one does
    old_press(self, m);
}
void button_init(int treyo)
{
    if (treyo) { say("Treyo's loader is here: Mods, Configure Mods, Doggo Loader, OpenMenu"); return; }
    void *tr = il2_class("UnityEngine", "Transform"), *obj = il2_class("UnityEngine", "Object"), *comp = il2_class("UnityEngine", "Component"), *go = il2_class("UnityEngine", "GameObject"), *k = il2_class("UnityEngine.UI", "Button"), *tmp = il2_class("TMPro", "TMP_Text");
    t_button = kept(k); t_text = kept(tmp);
    m_find = il2_method(tr, "Find", 1, "String"); m_count = il2_method(tr, "get_childCount", 0, 0); m_child = il2_method(tr, "GetChild", 1, "Int32"); m_with = il2_method(tr, "SetParent", 2, "Transform");
    m_lpos = il2_method(tr, "get_localPosition", 0, 0); m_set_lpos = il2_method(tr, "set_localPosition", 1, 0); m_lscale = il2_method(tr, "get_lossyScale", 0, 0); m_point = il2_method(tr, "TransformPoint", 1, "Vector3");
    m_name = il2_method(obj, "get_name", 0, 0); m_set_name = il2_method(obj, "set_name", 1, "String"); m_copy = il2_method(obj, "Instantiate", 1, "Object");
    m_get = il2_method(go, "GetComponent", 1, "Type"); m_get_in = il2_method(go, "GetComponentInChildren", 2, "Type"); m_go = il2_method(comp, "get_gameObject", 0, 0); m_on = il2_method(go, "get_activeInHierarchy", 0, 0);
    m_set_text = il2_method(tmp, "set_text", 1, "String"); m_get_text = il2_method(tmp, "get_text", 0, 0); m_rect = il2_method(il2_class("UnityEngine", "RectTransform"), "get_rect", 0, 0);
    if (!t_button || !m_find || !m_count || !m_child || !m_with || !m_lpos || !m_set_lpos || !m_name || !m_copy || !m_get || !m_go || !m_on) { say("the Mods button can't be made: hold X instead"); return; }
    if (!hook(k, "Press", 0, on_press, &old_press)) return;
    off = 0;
}
static V3 lpos(void *tr) { void *r = il2_call(m_lpos, tr, 0); return r ? UNBOX(r, V3) : (V3){ 0, 0, 0 }; }
static void set_lpos(void *tr, V3 v) { void *a[] = { &v }; il2_call(m_set_lpos, tr, a); }
static void *child(void *tr, int i) { void *a[] = { &i }; return il2_call(m_child, tr, a); }
static void *named(void *tr, const char *n) { void *a[] = { il2_str(n) }, *r = il2_alive(tr) ? il2_call(m_find, tr, a) : 0; return il2_alive(r) ? r : 0; }
static void text_of(void *s, char *out, size_t n)
{
    size_t k = s ? (size_t)UNBOX(s, int32_t) : 0;
    const uint16_t *c = s ? (const uint16_t *)((char *)s + 2 * sizeof(void *) + 4) : 0;
    if (k > n - 1) k = n - 1;
    for (size_t i = 0; i < k; i++) out[i] = c[i] < 128 ? (char)tolower(c[i]) : '?';
    out[k] = 0;
}
static void *words_in(void *go) { unsigned char yes = 1; void *a[] = { t_text, &yes }, *t = t_text && m_get_in ? il2_call(m_get_in, go, a) : 0; return il2_alive(t) ? t : 0; }
static int says(void *tr, const char *a, const char *b)      // its name or what stands on it
{
    char s[128];
    void *go = il2_call(m_go, tr, 0), *t;
    text_of(il2_call(m_name, go, 0), s, 60);
    size_t k = strlen(s);
    s[k++] = ' ';
    t = words_in(go);
    text_of(t && m_get_text ? il2_call(m_get_text, t, 0) : 0, s + k, sizeof s - k);
    return strstr(s, a) || strstr(s, b);
}

static int make(void *list)
{
    void *nr = il2_call(m_count, list, 0), *all[24], *exit_ = 0, *score = 0, *low = 0, *copy = 0;
    int n = nr ? UNBOX(nr, int) : 0, k = 0;
    for (int i = 0; i < n && k < 24; i++) {
        void *t = child(list, i), *go = il2_alive(t) ? il2_call(m_go, t, 0) : 0, *a[] = { t_button }, *on = il2_alive(go) ? il2_call(m_on, go, 0) : 0;
        if (!on || !UNBOX(on, unsigned char) || !il2_alive(il2_call(m_get, go, a))) continue;
        all[k++] = t;
        if (says(t, "exit", "quit")) exit_ = t; else { if (!copy) copy = t; if (says(t, "score", "leaderboard")) score = t; if (!low || lpos(t).y < lpos(low).y) low = t; }
    }
    void *over = score ? score : low;                        // it comes under this one
    if (!over) return 0;
    float ys[24], slot = 0;                                  // how far two buttons are from each other: the middle one of the gaps
    for (int i = 0; i < k; i++) { ys[i] = lpos(all[i]).y; for (int j = i; j && ys[j] > ys[j - 1]; j--) { float t = ys[j]; ys[j] = ys[j - 1]; ys[j - 1] = t; } }
    float gaps[24];
    int g = 0;
    for (int i = 1; i < k; i++) if (ys[i - 1] - ys[i] > 1e-4f) { gaps[g] = ys[i - 1] - ys[i]; for (int j = g++; j && gaps[j] < gaps[j - 1]; j--) { float t = gaps[j]; gaps[j] = gaps[j - 1]; gaps[j - 1] = t; } }
    if (!g) return 0;
    slot = gaps[g / 2];
    V3 at = lpos(over);
    void *a[] = { il2_call(m_go, copy, 0) }, *go = il2_call(m_copy, 0, a), *tr = go_transform(go);
    if (!tr) return 0;
    h_button = il2_hold(go);
    unsigned char no = 0;
    void *p[] = { list, &no }, *nm[] = { il2_str("DoggoLoader_Mods") };
    il2_call(m_with, tr, p);
    if (m_set_name) il2_call(m_set_name, go, nm);
    for (int i = 0; i < k; i++) { V3 v = lpos(all[i]); if (v.y >= at.y - slot * .25f) { v.y += slot; set_lpos(all[i], v); } }      // that one and what is above it goes one place up
    set_lpos(tr, at);
    void *t = words_in(go), *w[] = { il2_str("Mods") };
    if (t && m_set_text) il2_call(m_set_text, t, w);
    (void)exit_;
    say("the game's menu has a button Mods");
    return 1;
}
/// The paw at the left end of the button. It is a small board of its own that goes along with it.
static void show_paw(void *go)
{
    void *tr = go_transform(go), *r = m_rect && tr ? il2_call(m_rect, tr, 0) : 0, *s = m_lscale ? il2_call(m_lscale, tr, 0) : 0;
    if (!r || !s || !m_point) return;
    Rect box = UNBOX(r, Rect);
    float big = box.h * fabsf(UNBOX(s, V3).y) * .7f;         // in metres
    if (!(big > .001f && big < .5f)) return;
    board_start();
    board_pic(P_I_PAW, 0, 0, 100, 100, 0xE3B450FF);
    void *o = board_show(&paw, "DoggoLoader_Paw", 100, 100, 32000, 1), *pt = go_transform(o);
    if (!pt) return;
    V3 at = { box.x + box.h * .65f, box.y + box.h / 2, 0 };
    void *a[] = { &at }, *w = il2_call(m_point, tr, a);
    game_scale(pt, (V3){ big * 10, big * 10, big * 10 });
    Q4 q = game_turn(tr);
    game_place(pt, vsub(w ? UNBOX(w, V3) : game_pos(tr), qrot(q, (V3){ 0, 0, .002f })), q);
    unsigned char yes = 1;
    void *p[] = { tr, &yes };
    il2_call(m_with, pt, p);
}
void *game_menu_go(void);
void button_tick(double now)
{
    if (off || failed > 3 || now < next) return;
    next = now + .3;
    if (!game_menu()) return;
    void *b = il2_held(h_button);
    if (il2_alive(b)) { if (!board_there(&paw)) show_paw(b); return; }
    il2_drop(h_button); h_button = 0;
    board_gone(&paw);
    void *canvas = named(go_transform(game_menu_go()), "MainMenuCanvas"), *list = named(canvas, "InteractMenu");
    if (!list) return;
    if (!make(list)) { if (++failed > 3) say("the Mods button could not be made: hold X instead"); return; }
    show_paw(il2_held(h_button));
}
