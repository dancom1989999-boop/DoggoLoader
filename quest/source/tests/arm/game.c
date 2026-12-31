#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main(int n, char **v)
{
    void *m = dlopen("libmain.so", RTLD_NOW); if (!m) { puts(dlerror()); return 1; }
    void *g = dlopen("libil2cpp.so", RTLD_NOW); if (!g) { puts(dlerror()); return 1; }
    ((void (*)(void))dlsym(g, "run_init"))();
    int (*by)(const char *, int) = dlsym(g, "by_name"), (*run)(int, int, int, int) = dlsym(g, "run"), *frame = dlsym(g, "frame"), *calls = dlsym(g, "calls"), up = by("Update", 0), bad = 0;
    int an = by("UpdateAnchors", 0);
    for (*frame = 0; *frame < 1200; ++*frame) { if (n > 1 && *frame == 100) system(v[1]); if (an >= 0) run(an, 1, 1, 1); if (run(up, 3, 4, 5) != 23) bad++; if (*frame > 300) usleep(12000); }
    const char *h[] = { "GetResolvedButton", "GetResolvedButtonDown", "GetResolvedAxis1D", "Press" };
    for (int i = 0; i < 4; i++) for (int k = 0, f; (f = by(h[i], k)) >= 0; k++) printf("%s: %d\n", h[i], run(f, i == 3 ? 0 : 3, 4, 5));
    printf("Update ran %d times, wrong answers: %d, pictures %d, objects %d\n", calls[up], bad, *(int *)dlsym(g, "boards"), *(int *)dlsym(g, "objects"));
}
