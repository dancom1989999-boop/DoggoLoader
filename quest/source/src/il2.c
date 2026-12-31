// See il2.h
#include "il2.h"
#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void *lib;
static void *(*p_domain)(void);
static void **(*p_asms)(void *, size_t *);
static void *(*p_image)(void *);
static void *(*p_from_name)(void *, const char *, const char *);
static void *(*p_methods)(void *, void **);
static void *(*p_parent)(void *);
static const char *(*p_mname)(void *);
static uint32_t (*p_margs)(void *);
static void *(*p_marg)(void *, uint32_t);
static char *(*p_tname)(void *);
static void (*p_free)(void *);
static void *(*p_fname)(void *, const char *);
static void *(*p_invoke)(void *, void *, void **, void **);
static void *(*p_ctype)(void *);
static void *(*p_tobj)(void *);
static void *(*p_new)(void *);
static void *(*p_str)(const char *);
static uint32_t (*p_hold)(void *, int);
static void *(*p_held)(uint32_t);
static void (*p_drop)(uint32_t);
static void (*p_fget)(void *, void *, void *);
static void (*p_fset)(void *, void *, void *);
static void (*p_sget)(void *, void *);
static void (*p_cinit)(void *);
static void (*p_sset)(void *, void *);
static void *(*p_box)(void *, void *);
static void *(*p_array)(void *, size_t);
static void *(*p_class_of)(void *);
static void *(*p_nested)(void *, void **);
static const char *(*p_cname)(void *);
static void *(*p_icall)(const char *);
static void *(*p_owner)(void *);
static unsigned char (*p_instance)(void *), (*p_value)(void *), (*p_generic)(void *);
static unsigned char (*p_fits)(void *, void *);
static void *(*p_of_type)(void *);

int il2_init(void)
{
    lib = dlopen("libil2cpp.so", RTLD_LAZY | RTLD_NOLOAD);
    if (!lib) lib = dlopen("libil2cpp.so", RTLD_LAZY);
    if (!lib) { say("libil2cpp.so was not found"); return 0; }
    int ok = 1;
#define NEED(v, n) do { *(void **)&v = dlsym(lib, "il2cpp_" n); if (!v) { say("missing: il2cpp_" n); ok = 0; } } while (0)
    *(void **)&p_owner = dlsym(lib, "il2cpp_method_get_class"); *(void **)&p_fits = dlsym(lib, "il2cpp_class_is_assignable_from"); *(void **)&p_value = dlsym(lib, "il2cpp_class_is_valuetype");
    *(void **)&p_instance = dlsym(lib, "il2cpp_method_is_instance"); *(void **)&p_generic = dlsym(lib, "il2cpp_method_is_generic"); *(void **)&p_of_type = dlsym(lib, "il2cpp_class_from_type");
    NEED(p_domain, "domain_get");
    NEED(p_asms, "domain_get_assemblies");
    NEED(p_image, "assembly_get_image");
    NEED(p_from_name, "class_from_name");
    NEED(p_methods, "class_get_methods");
    NEED(p_parent, "class_get_parent");
    NEED(p_mname, "method_get_name");
    NEED(p_margs, "method_get_param_count");
    NEED(p_marg, "method_get_param");
    NEED(p_tname, "type_get_name");
    NEED(p_free, "free");
    NEED(p_fname, "class_get_field_from_name");
    NEED(p_invoke, "runtime_invoke");
    NEED(p_ctype, "class_get_type");
    NEED(p_tobj, "type_get_object");
    NEED(p_new, "object_new");
    NEED(p_str, "string_new");
    NEED(p_hold, "gchandle_new");
    NEED(p_held, "gchandle_get_target");
    NEED(p_drop, "gchandle_free");
    NEED(p_fget, "field_get_value");
    NEED(p_fset, "field_set_value");
    NEED(p_sget, "field_static_get_value");
    NEED(p_cinit, "runtime_class_init");
    NEED(p_sset, "field_static_set_value");
    NEED(p_box, "value_box");
    NEED(p_array, "array_new");
    NEED(p_class_of, "object_get_class");
    NEED(p_nested, "class_get_nested_types");
    NEED(p_cname, "class_get_name");
    *(void **)&p_icall = dlsym(lib, "il2cpp_resolve_icall");
    return ok;
}

void *il2_class(const char *ns, const char *name)
{
    size_t n = 0;
    void *d = p_domain(), **a = d ? p_asms(d, &n) : 0;
    for (size_t i = 0; a && i < n; i++) {
        void *im = p_image(a[i]), *k = im ? p_from_name(im, ns, name) : 0;
        if (k) return k;
    }
    say("missing class: %s.%s", ns, name);
    return 0;
}

// "Button" is OVRInput.Button, but not OVRInput.RawButton.
static int ends(const char *t, const char *want)
{
    size_t a = t ? strlen(t) : 0, b = strlen(want);
    if (a < b || strcmp(t + a - b, want)) return 0;
    if (a == b) return 1;
    char c = t[a - b - 1];
    return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_');
}

static void *look_up(void *klass, const char *name, int args, const char *first)
{
    for (void *k = klass; k; k = p_parent(k)) {
        void *it = 0, *m;
        while ((m = p_methods(k, &it))) {
            if (strcmp(p_mname(m), name) || (int)p_margs(m) != args || (p_generic && p_generic(m))) continue;      // a generic one can't be called
            int same = 1;
            const char *want = first;
            for (int i = 0; same && want && i < args; i++) {
                char one[48];
                int n = (int)strcspn(want, ",");
                if (n > 0 && n < (int)sizeof one) {
                    memcpy(one, want, n);
                    one[n] = 0;
                    char *t = p_tname(p_marg(m, i));
                    same = ends(t, one);
                    if (t) p_free(t);
                }
                want = want[n] ? want + n + 1 : 0;
            }
            if (same) return m;
        }
    }
    return 0;
}

void *il2_method(void *klass, const char *name, int args, const char *first)
{
    void *m = look_up(klass, name, args, first);
    if (klass && !m) say("missing method: %s (%d)", name, args);
    return m;
}

/// A function of the engine itself, for what the game's own code has no method any more.
void *il2_engine(const char *name) { return p_icall ? p_icall(name) : 0; }

static struct { void *fn; int kind; } engine_[32];
static int engine_n;
void *il2_method_or(void *klass, const char *name, int args, const char *engine, int kind)
{
    void *m = look_up(klass, name, args, 0), *fn = m || !klass || !p_icall || engine_n >= 32 ? 0 : p_icall(engine);
    if (m || !klass) return m;
    if (!fn) { say("missing method: %s (%d), and the engine has none", name, args); return 0; }
    engine_[engine_n].fn = fn;
    engine_[engine_n].kind = kind;
    return &engine_[engine_n++];
}
static void *engine_call(int i, void *self, void **a)
{
    static void *k_v3;
    if (engine_[i].kind == IC_FILL ? !self : !il2_alive(self)) return 0;                          // the engine would report an error, and that must not come through here
    void *fn = engine_[i].fn;
    if (engine_[i].kind == IC_SETBOOL) { ((void (*)(void *, unsigned char))fn)(self, *(unsigned char *)a[0]); return 0; }
    if (engine_[i].kind == IC_GETO) return ((void *(*)(void *))fn)(self);
    if (engine_[i].kind == IC_GETBOOL) { unsigned char b = ((unsigned char (*)(void *))fn)(self) != 0; return il2_box(il2_class("System", "Boolean"), &b); }
    if (engine_[i].kind == IC_SETO) { ((void (*)(void *, void *))fn)(self, a[0]); return 0; }
    if (engine_[i].kind == IC_SETV3) { ((void (*)(void *, V3 *))fn)(self, (V3 *)a[0]); return 0; }
    if (engine_[i].kind == IC_FILL) { int n = ((int (*)(void *, void *))fn)(self, a[0]); return il2_box(il2_class("System", "Int32"), &n); }
    V3 v = { 0, 0, 0 };
    ((void (*)(void *, V3 *))fn)(self, &v);
    if (!k_v3) k_v3 = il2_class("UnityEngine", "Vector3");
    return il2_box(k_v3, &v);
}

void *il2_field(void *klass, const char *name)
{
    void *f = klass ? p_fname(klass, name) : 0;
    if (klass && !f) say("missing field: %s", name);
    return f;
}

/// The engine takes whatever it is given: the wrong kind of thing, or nothing at all, and the whole game is gone. So every call is looked at first: does this method belong to this thing,
/// and are the things handed to it of the kind it wants? What a method wants is worked out once.
typedef struct { void *m, *owner, *want[6]; int n, instance; } Known;
static Known known_[1024];
static int right(void *m, void *self, void **args)
{
    static int told;
    const char *what = "nothing";
    if (!p_owner || !p_fits || !p_value || !p_instance) return 1;
    unsigned h = (unsigned)((uintptr_t)m >> 3) * 2654435761u >> 22;
    Known *k = 0;
    for (int i = 0; i < 1024; i++) { k = &known_[(h + i) & 1023]; if (k->m == m || !k->m) break; k = 0; }
    if (!k) return 1;
    if (!k->m) {
        k->owner = p_owner(m);
        k->instance = p_instance(m);
        if (!k->owner || p_value(k->owner)) k->owner = 0;    // Vector3 and the like: there it is only a place in the memory
        k->n = p_of_type ? (int)p_margs(m) : 0;
        if (k->n > 6) k->n = 6;
        for (int i = 0; i < k->n; i++) {
            void *t = p_marg(m, (uint32_t)i), *c;
            char *name = t ? p_tname(t) : 0;
            k->want[i] = name && name[0] && name[strlen(name) - 1] != '&' && name[strlen(name) - 1] != '*' && (c = p_of_type(t)) && !p_value(c) ? c : 0;
            if (name) p_free(name);
        }
        k->m = m;
    }
    int bad = 0;
    if (k->owner && k->instance) { if (!self) bad = 1; else if (!p_fits(k->owner, p_class_of(self))) { bad = 1; what = p_cname(p_class_of(self)); } }
    for (int i = 0; i < k->n && !bad && args; i++) if (k->want[i] && args[i] && !p_fits(k->want[i], p_class_of(args[i]))) { bad = 2 + i; what = p_cname(p_class_of(args[i])); }
    if (bad && told < 30) { told++; say("wrong kind of thing: %s.%s, %s %d is %s", k->owner ? p_cname(k->owner) : "?", p_mname(m), bad == 1 ? "itself" : "number", bad - 1, what); }
    return !bad;
}

void *il2_call(void *m, void *self, void **args)
{
    if (!m) return 0;
    if ((char *)m >= (char *)engine_ && (char *)m < (char *)(engine_ + 32)) return engine_call((int)(((char *)m - (char *)engine_) / (int)sizeof *engine_), self, args);
    if (!right(m, self, args)) return 0;
    void *err = 0, *r = p_invoke(m, self, args, &err);
    if (!err) return r;
    static int told;
    if (told < 20) { told++; say("the game reported an error in %s", p_mname(m)); }
    return 0;
}

void *il2_type(void *k) { return k ? p_tobj(p_ctype(k)) : 0; }
void *il2_new(void *k) { return k ? p_new(k) : 0; }
void *il2_str(const char *s) { return p_str(s); }
uint32_t il2_hold(void *o) { return o ? p_hold(o, 0) : 0; }
void *il2_held(uint32_t h) { return h ? p_held(h) : 0; }
void il2_drop(uint32_t h) { if (h) p_drop(h); }
int il2_int(void *o, void *f) { int v = 0; if (o && f) p_fget(o, f, &v); return v; }
int il2_bool(void *o, void *f) { unsigned char v = 0; if (o && f) p_fget(o, f, &v); return v != 0; }
void *il2_ref(void *o, void *f) { void *v = 0; if (o && f) p_fget(o, f, &v); return v; }
void il2_set_bool(void *o, void *f, int v) { unsigned char b = v != 0; if (o && f) p_fset(o, f, &b); }
int il2_sint(void *f) { int v = 0; if (f) p_sget(f, &v); return v; }
float il2_sfloat(void *f) { float v = 0; if (f) p_sget(f, &v); return v; }
int il2_sbool(void *f) { unsigned char v = 0; if (f) p_sget(f, &v); return v != 0; }
void *il2_sref(void *f) { void *v = 0; if (f) p_sget(f, &v); return v; }
int il2_alive(void *o) { return o && UNBOX(o, void *) != 0; }
void il2_wake(void *k) { if (k) p_cinit(k); }
void il2_sset(void *f, void *v) { if (f) p_sset(f, v); }
void il2_ssetf(void *f, float v) { il2_sset(f, &v); }
void il2_sget(void *f, void *v) { if (f) p_sget(f, v); }
void il2_get(void *o, void *f, void *v) { if (o && f) p_fget(o, f, v); }
void il2_set(void *o, void *f, void *v) { if (o && f) p_fset(o, f, v); }
void *il2_box(void *klass, void *v) { return klass ? p_box(klass, v) : 0; }
void *il2_array(void *klass, int n) { return klass ? p_array(klass, n) : 0; }
void *il2_class_of(void *o) { return o ? p_class_of(o) : 0; }
int il2_count(void *a) { return a ? (int)*(uint32_t *)((char *)a + 3 * sizeof(void *)) : 0; }
void **il2_items(void *a) { return (void **)((char *)a + 4 * sizeof(void *)); }

int il2_text_is(void *str, const char *want)
{
    if (!str) return 0;
    int n = UNBOX(str, int32_t);
    const uint16_t *c = (const uint16_t *)((char *)str + 2 * sizeof(void *) + 4);
    if (n != (int)strlen(want)) return 0;
    for (int i = 0; i < n; i++) if (c[i] != (unsigned char)want[i]) return 0;
    return 1;
}

/// A class inside a class whose name starts like this: the game's coroutines are "<Name>d__12".
void *il2_inner(void *klass, const char *start)
{
    void *it = 0, *k;
    while (klass && (k = p_nested(klass, &it))) if (!strncmp(p_cname(k), start, strlen(start))) return k;
    if (klass) say("missing inner class: %s", start);
    return 0;
}
int il2_is(void *o, const char *class_name) { return o && !strcmp(p_cname(p_class_of(o)), class_name); }
