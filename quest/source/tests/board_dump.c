// board.c, with a way to write what was drawn last.
#include "../src/board.c"
#include <stdio.h>
static float last_w, last_h;
int board_dump(const char *file)
{
    FILE *f = fopen(file, "wb"); if (!f) return 0;
    float wh[2] = { 1700, 1224 }; int n = count * 4;
    fwrite(wh, 4, 2, f); fwrite(&n, 4, 1, f);
    for (int i = 0; i < n; i++) { float p[4] = { places[i].x, places[i].y, spots[i].x, spots[i].y }; fwrite(p, 4, 4, f); fwrite(&tints[i], 4, 1, f); }
    fclose(f); return n;
}
