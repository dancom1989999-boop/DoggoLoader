// The board as it is drawn now, for raster.py
#undef count
extern int board_dump(const char *file);
static void picture_(const char *n) { char p[100]; snprintf(p, sizeof p, "/tmp/dlqp/%s.bin", n); dirty = 1; ticks(1, .02f); board_dump(p); }
