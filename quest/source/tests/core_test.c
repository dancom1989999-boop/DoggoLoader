#include "../src/core.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int good, bad;
#define IS(x, ...) do { if (x) good++; else { bad++; printf("WRONG (%d) ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
void say(const char *f, ...) { (void)f; }
static void put(const char *p, const char *s) { FILE *f = fopen(p, "wb"); fputs(s, f); fclose(f); }
static const char *get(const char *p) { static char b[4][9000]; static int k; k = (k + 1) % 4; FILE *f = fopen(p, "rb"); if (!f) return "-"; size_t n = fread(b[k], 1, 8999, f); b[k][n] = 0; fclose(f); return b[k]; }
#define A64 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
int main(void)
{
    system("rm -rf " BASE "; mkdir -p " MODS " " CONFIGS);
    IS(newer("1.10", "1.9") && !newer("1.9", "1.10") && !newer("1.2", "1.2.0") && newer("1.2.0.1", "1.2") && !newer("x", "1.0") && !newer("1.0", ""), "versions");
    IS(good_name("libx.so") && good_name("doggomaps.pak") && !good_name("../x.so") && !good_name("a/b.so") && !good_name("x.txt") && !good_name(".so") && !good_name("a..so"), "names");
    char h[65];
    put(BASE "e", ""); sha_file(BASE "e", h); IS(!strcmp(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"), "sha empty %s", h);
    put(BASE "e", "abc"); sha_file(BASE "e", h); IS(!strcmp(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"), "sha abc %s", h);
    for (int n = 55; n < 200000; n = n * 3 + 1) { char c[300]; snprintf(c, sizeof c, "head -c %d /dev/urandom > " BASE "e; sha256sum " BASE "e | cut -c1-64 > " BASE "s", n); system(c); sha_file(BASE "e", h); IS(!strncmp(h, get(BASE "s"), 64), "sha %d", n); }
    sha_file(BASE "none", h); IS(!*h, "sha of nothing");
    static Item it[8]; char t[200];
    int n = list_read("# x\r\n[libdoggoleveling.so]\r\nname = Doggo<b>Leveling\r\nversion=1.96.0\r\nurl = https://a.b/c?x=1\r\nsha256 = " A64 "\r\nsize = 5000\r\nkept = yes\r\ncomes = yes\r\n[evil/../x.so]\nname=a\nversion=1.0\nurl=https://a\nsha256=" A64 "\nsize=5000\n[liba.so]\nname=A\nversion=1.0\nurl=http://a\nsha256=" A64 "\nsize=5000\n[libb.so]\nname=B\nversion=1.0\nurl=https://a\nsha256=" A64 "\nsize=5000\nkept=yes\n[libb.so]\nname=B2\nversion=1.0\nurl=https://a\nsha256=" A64 "\nsize=5000", it, 8, t, sizeof t);
    IS(n == 2 && !strcmp(it[0].name, "DoggobLeveling") && it[0].kept && it[0].comes && !it[1].comes && it[0].size == 5000 && !strcmp(it[0].url, "https://a.b/c?x=1") && !it[1].kept && !strcmp(it[1].name, "B"), "list %d %s %s", n, it[0].name, t);
    IS(list_read("", it, 8, t, sizeof t) == 0 && list_read("<html>404", it, 8, t, sizeof t) == 0, "no list");
    // settings
    const char *json = "{\n  \"entries\": [\n    {\"key\":\"On\",\"type\":\"bool\",\"value\":true,\"description\":\"With \\\"quotes\\\" and } and , \"},\n    { \"key\": \"Speed\", \"type\": \"float\", \"value\": 1.50, \"description\": \"d\" },\n { \"description\":\"first\", \"value\": \"a \\\"b\\\"\", \"type\":\"string\", \"key\":\"Text\"},{\"key\":\"N\",\"type\":\"int\",\"value\":3}\n  ]\n, \"other\": 1}\n";
    put(CONFIGS "x.json", json);
    static Setting s[10];
    n = settings_read("libx.so", s, 10);
    IS(n == 4 && s[0].kind == V_BOOL && s[0].num == 1 && !strcmp(s[0].about, "With \"quotes\" and } and ,") && s[1].num == 1.5 && s[1].kind == V_FLOAT && !strcmp(s[2].text, "a \"b\"") && s[3].kind == V_INT && s[3].num == 3, "settings %d [%s]", n, s[0].about);
    IS(setting_put("libx.so", "Speed", "2.25") && setting_put("libx.so", "On", "false") && setting_text("libx.so", "Text", "c:\\\"x") && setting_put("libx.so", "N", "4") && !setting_put("libx.so", "None", "4"), "put");
    n = settings_read("libx.so", s, 10);
    IS(n == 4 && s[0].num == 0 && s[1].num == 2.25 && !strcmp(s[2].text, "c:\\\"x") && s[3].num == 4 && strstr(get(CONFIGS "x.json"), "\"other\": 1}"), "after it [%s]", s[2].text);
    IS(!system("python3 -c \"import json;json.load(open('" CONFIGS "x.json'))\""), "still JSON");
    put(CONFIGS "x.json", "{ \"entries\": [ {\"key\": \"a"); IS(settings_read("libx.so", s, 10) == 0, "broken file");
    put(CONFIGS "x.json", "garbage"); IS(settings_read("libx.so", s, 10) == 0 && !setting_put("libx.so", "a", "1"), "no JSON");
    // mods
    put(MODS LEVELING, "old"); put(MODS "libabc.so", "abc"); put(MODS SELF, "me"); put(MODS "doggomaps.pak", "DGMP\1\0\0"); put(MODS "readme.txt", "x");
    put(CONFIGS "doggoleveling.meta.json", "{\n  \"display_name\": \"DoggoLeveling\",\n  \"version\": \"1.95.0\",\n  \"author\": \"Doggo\",\n  \"description\": \"a \\\"b\\\"\"\n}\n");
    static Mod m[20];
    n = mods_scan(m, 20);
    IS(n == 3 && !strcmp(m[0].file, LEVELING) && !strcmp(m[0].version, "1.95.0") && !strcmp(m[1].name, "abc") && m[1].on, "scan %d %s", n, m[0].name);
    IS(mod_switch("libabc.so", 0) && !strcmp(get(MODS "disabledmods/libabc.so"), "abc") && !mod_switch("libabc.so", 0) && !mod_switch(SELF, 0) && !mod_switch("../x.so", 0), "off");
    n = mods_scan(m, 20); IS(n == 3 && !m[1].on, "off in the list");
    put(CONFIGS "aoqmodmanager.json", "{\"entries\":[{\"key\":\"DisabledModsFolder\",\"type\":\"string\",\"value\":\"away\"}]}"); IS(strstr(off_folder(), "/mods/away/") != 0, "his folder"); put(CONFIGS "aoqmodmanager.json", "{\"entries\":[{\"key\":\"DisabledModsFolder\",\"type\":\"string\",\"value\":\"../../x\"}]}"); IS(strstr(off_folder(), "disabledmods") != 0, "not out of it"); remove(CONFIGS "aoqmodmanager.json");
    IS(mod_switch("libabc.so", 1) && !strcmp(get(MODS "libabc.so"), "abc") && mod_remove("libabc.so") && !strcmp(get(OWN "backup/libabc.so"), "abc") && !mod_remove("libabc.so"), "on, and gone");
    char v[16];
    version_of(LEVELING, v, sizeof v); IS(!strcmp(v, "1.95.0"), "version"); version_of("libnone.so", v, sizeof v); IS(!*v, "none"); version_of(SELF, v, sizeof v); IS(!strcmp(v, VERSION), "own");
    { FILE *g = fopen(MODS "doggobosses.pak", "wb"); char w[20]; fwrite("DGBP\1\0\0\0" "1.98.0\0\0\0\0\0\0\0\0\0\0", 1, 24, g); fclose(g); version_of("doggobosses.pak", w, sizeof w); IS(!strcmp(w, "1.98.0"), "the version of Doggo Bosses: %s", w); remove(MODS "doggobosses.pak"); }
    FILE *f = fopen(MODS "doggomaps.pak", "wb"); fwrite("DGMP\1\0\0\0" "1.86.0\0\0\0\0\0\0\0\0\0\0", 1, 24, f); fclose(f); version_of("doggomaps.pak", v, sizeof v); IS(!strcmp(v, "1.86.0"), "maps %s", v);
    // a new version that starts
    Item i = { .file = LEVELING, .version = "1.97.0" };
    store_load(); put(OWN "p", "new"); IS(store_put(OWN "p", &i) && !strcmp(get(MODS LEVELING), "new") && !strcmp(get(OWN "backup/" LEVELING), "old"), "put in");
    store_fine(); IS(strstr(get(OWN "new.txt"), "1.97.0") != 0, "not seen yet: still new");
    store_load(); store_fine(); IS(!strstr(get(OWN "new.txt"), "1.97.0"), "it started"); store_load(); store_load(); store_load(); IS(!strcmp(get(MODS LEVELING), "new"), "it stays");
    // one that does not
    strcpy(i.version, "1.98.0"); put(OWN "p", "broken"); store_put(OWN "p", &i); store_load(); IS(!strcmp(get(MODS LEVELING), "broken"), "first start"); store_load(); IS(!strcmp(get(MODS LEVELING), "broken"), "second"); store_load();
    IS(!strcmp(get(MODS LEVELING), "new") && store_bad(LEVELING, "1.98.0") && !store_bad(LEVELING, "1.97.0") && *store_said(), "then the one before: %s", store_said());
    store_load(); IS(!*store_said() && store_bad(LEVELING, "1.98.0"), "remembered");
    Item nw = { .file = "libnew.so", .version = "1.0" }; put(OWN "p", "x"); store_put(OWN "p", &nw); for (int k = 0; k < 3; k++) store_load(); IS(!strcmp(get(MODS "libnew.so"), "-") && !strcmp(get(MODS "disabledmods/libnew.so"), "x"), "a first one that does not start is switched off");
    // twice in one session: the good one stays in the backup
    strcpy(i.version, "1.99.0"); put(OWN "p", "b1"); store_put(OWN "p", &i); strcpy(i.version, "1.99.1"); put(OWN "p", "b2"); store_put(OWN "p", &i); IS(!strcmp(get(OWN "backup/" LEVELING), "new") && !strcmp(get(MODS LEVELING), "b2"), "the good one is kept");
    IS(!store_put(OWN "nothing", &i) && !strcmp(get(MODS LEVELING), "b2"), "no file: nothing happens");
    IS(!store_known("a.so"), "k"); store_know("a.so"); store_know("a.so"); IS(store_known("a.so") && !store_known("b.so") && strlen(get(OWN "known.txt")) == 5, "known");
    printf("%d right, %d wrong\n", good, bad);
    return bad;
}
