// A pretend libil2cpp.so.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int calls[1000]; static volatile int keep = 1;
static __attribute__((noinline)) int ret(int a, int b, int c, int d) { return a * keep + b * c + d; }
typedef struct { void *fn; const char *name; int args; const char *types; } M;
#include "methods.h"
#define N ((int)(sizeof all / sizeof *all))
typedef struct K { char name[64]; int is_value; struct K *next; M m[400]; } K;      // every class has its own list, so that a method knows its class
static K *classes; int frame, objects, boards;
void *thing_[8000]; static uint32_t things = 1;
static K *klass(const char *n) { for (K *k = classes; k; k = k->next) if (!strcmp(k->name, n)) return k; K *k = calloc(1, sizeof *k); strncpy(k->name, n, 63); memcpy(k->m, all, sizeof all); k->next = classes; k->is_value = !!strstr(" Vector3 Quaternion Color32 Vector2 Boolean Int32 Single IntPtr Byte UInt16 ", n); return classes = k; }
typedef struct { K *k; void *none, *alive; int rest[29]; } O;
static O *obj(const char *n) { O *o = calloc(1, sizeof *o); o->k = klass(n); o->alive = o; objects++; return o; }
static K *class_of_method(M *m) { for (K *k = classes; k; k = k->next) if (m >= k->m && m < k->m + N) return k; return 0; }
__attribute__((noinline)) int il2cpp_init(const char *d) { printf("the game starts: %s\n", d); fflush(stdout); keep = 1; return ret(1, 2, 3, 4) - 9; }
void *il2cpp_domain_get(void) { return &keep; }
static void *one[1] = { &one }; void **il2cpp_domain_get_assemblies(void *d, size_t *n) { *n = 1; return one; }
void *il2cpp_assembly_get_image(void *a) { return a; }
void *il2cpp_class_from_name(void *i, const char *ns, const char *n) { return klass(n); }
void *il2cpp_class_get_methods(K *k, void **it) { int i = (int)(intptr_t)*it; if (i >= N) return 0; *it = (void *)(intptr_t)(i + 1); return &k->m[i]; }
void *il2cpp_class_get_parent(void *k) { return 0; }
const char *il2cpp_method_get_name(M *m) { return m->name; }
uint32_t il2cpp_method_get_param_count(M *m) { return (uint32_t)m->args; }
void *il2cpp_method_get_param(M *m, uint32_t i) { const char *t = m->types ? m->types : ""; while (i-- && *t) { t += strcspn(t, ","); if (*t) t++; } char *r = calloc(1, 60); strncpy(r, t, strcspn(t, ",")); return r; }
char *il2cpp_type_get_name(const char *t) { return strdup(t); }
void il2cpp_free(void *p) { free(p); }
void *il2cpp_class_get_field_from_name(K *k, const char *n) { return strdup(n); }
void *il2cpp_class_get_type(K *k) { return k; }
void *il2cpp_type_get_object(K *k) { return obj("Type"); }
void *il2cpp_object_new(K *k) { return obj(k->name); }
void *il2cpp_string_new(const char *s) { O *o = calloc(1, sizeof *o + strlen(s) * 2 + 8); o->k = klass("String"); int *l = (int *)&o->alive; *l = (int)strlen(s); uint16_t *c = (uint16_t *)(l + 1); while (*s) *c++ = (unsigned char)*s++; return o; }
uint32_t il2cpp_gchandle_new(void *o, int p) { if (things >= 7999) { puts("too many are held"); exit(3); } thing_[things] = o; return things++; }
void *il2cpp_gchandle_get_target(uint32_t h) { return thing_[h]; }
void il2cpp_gchandle_free(uint32_t h) { thing_[h] = 0; }
void il2cpp_field_get_value(O *o, const char *f, void *v) { if (strstr(f, "Anchor")) *(void **)v = obj("Transform"); else *(char *)v = 0; }
void il2cpp_field_set_value(void *o, void *f, void *v) {}
void il2cpp_field_static_get_value(const char *f, void *v) { if (strstr(f, "nstance")) *(void **)v = obj("PlayerManager"); else *(char *)v = 0; }
void il2cpp_field_static_set_value(void *f, void *v) {}
void il2cpp_runtime_class_init(void *k) {}
void *il2cpp_value_box(K *k, void *v) { O *o = obj(k->name); memcpy(&o->alive, v, 4); return o; }
void *il2cpp_array_new(K *k, size_t n) { O *a = calloc(1, 16 + n * 48); a->k = klass("Array"); a->rest[0] = (int)n; return a; }
void *il2cpp_object_get_class(O *o) { return o->k; }
void *il2cpp_class_get_nested_types(K *k, void **it) { if (*it) return 0; *it = it; return klass("Inner"); }
const char *il2cpp_class_get_name(K *k) { return k->name; }
void *il2cpp_resolve_icall(const char *n) { return 0; }
void *il2cpp_method_get_class(M *m) { return 0; }
unsigned char il2cpp_class_is_assignable_from(void *a, void *b) { return 1; }
unsigned char il2cpp_class_is_valuetype(K *k) { return (unsigned char)k->is_value; }
unsigned char il2cpp_method_is_instance(M *m) { return 0; }
unsigned char il2cpp_method_is_generic(M *m) { return 0; }
void *il2cpp_class_from_type(void *t) { return 0; }
void *il2cpp_runtime_invoke(M *m, void *self, void **a, void **e)
{
    const char *n = m->name; O *b;
    if (!strncmp(n, "Get", 4)) { b = obj("Boolean"); b->alive = (void *)(intptr_t)(*(int *)a[0] == 4 && frame > 300 && frame < 380); return b; }      // X is held
    if (!strcmp(n, "get_rotation")) { b = obj("Quaternion"); float w = 1; memset(&b->alive, 0, 12); memcpy((char *)&b->alive + 12, &w, 4); return b; }
    if (!strcmp(n, "get_isDone") || !strcmp(n, "get_activeSelf") || !strcmp(n, "get_isNetworkError")) { b = obj("Boolean"); b->alive = (void *)1; return b; }
    if (strstr(n, "osition") || strstr(n, "orward") || strstr(n, "cale") || strstr(n, "sHttp") || strstr(n, "Raycast") || strstr(n, "get_is")) { b = obj("Vector3"); b->alive = 0; return b; }
    if (!strcmp(n, "FindObjectsOfType")) return il2cpp_array_new(m->args ? klass("x") : 0, 0);
    if (!strcmp(n, "set_vertices") || !strcmp(n, "SetVertices")) boards++;
    if (!strcmp(n, "Find") && strcmp(m->types ? m->types : "", "")) { if (*(int *)&((O *)a[0])->alive == 13) return 0; }      // "DoggoLeveling" is not here
    return !strncmp(n, "set_", 4) || !strncmp(n, "Set", 3) || !strcmp(n, "Destroy") ? 0 : obj(strstr(n, "ransform") || strstr(n, "arent") ? "Transform" : "GameObject");
}
int by_name(const char *n, int i) { for (int k = 0; k < N; k++) if (!strcmp(all[k].name, n) && !i--) return k; return -1; }
int run(int k, int a, int b, int c) { return ((int (*)(int, int, int, int))all[k].fn)(a, b, c, 0); }
void run_init(void) { extern int il2cpp_init(const char *); int r = il2cpp_init("IL2CPP Root Domain"); printf("the game goes on: %d\n", r); }
void *code(int k) { return all[k].fn; }
