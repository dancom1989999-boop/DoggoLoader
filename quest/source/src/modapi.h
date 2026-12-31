#pragma once
/*
 * AoQ Mod Manager API — include this in your mod to integrate with the mod manager.
 *
 * Usage in your mod's __attribute__((constructor)):
 *
 *   #include "../../shared/modapi/modapi.h"
 *
 *   __attribute__((constructor)) void lib_main() {
 *       // Register display metadata (always call this)
 *       aoqmm_register("libmymod.so", "My Mod Name", "1.0.0", "AuthorName",
 *                      "Short description of what the mod does.");
 *
 *       // Declare config with defaults (written on first run; on later runs new
 *       // entries are merged into the existing file, user values are kept)
 *       aoqmm_ensure_config("libmymod.so",
 *           "{\n"
 *           "  \"entries\": [\n"
 *           "    {\"key\":\"EnableFeature\",\"type\":\"bool\",\"value\":true,"
 *               "\"description\":\"Enables the main feature.\"},\n"
 *           "    {\"key\":\"Strength\",\"type\":\"float\",\"value\":1.0,"
 *               "\"description\":\"Strength multiplier (0.0 - 2.0).\"}\n"
 *           "  ]\n"
 *           "}\n"
 *       );
 *
 *       // ... rest of mod setup
 *   }
 */

#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define AOQMM_FILES_DIR "/sdcard/DCIM/AoQMods/"
#define AOQMM_CFG_DIR   AOQMM_FILES_DIR "modconfigs/"

/* Internal: convert "libfoo.so" -> "foo" */
static inline void _aoqmm_so_to_name(const char *so, char *out, int max)
{
    const char *s = so;
    if (strncmp(s, "lib", 3) == 0) s += 3;
    strncpy(out, s, max - 1);
    out[max - 1] = '\0';
    int len = (int)strlen(out);
    if (len > 3 && strcmp(out + len - 3, ".so") == 0)
        out[len - 3] = '\0';
}

/* Internal: write s as JSON string content, escaping quotes/backslashes/
 * control characters — a quote in a mod description must not break the
 * meta file's JSON. */
static inline void _aoqmm_fput_json(FILE *f, const char *s)
{
    for (; s && *s; s++) {
        switch (*s) {
            case '"':  fputs("\\\"", f); break;
            case '\\': fputs("\\\\", f); break;
            case '\n': fputs("\\n",  f); break;
            case '\r': fputs("\\r",  f); break;
            case '\t': fputs("\\t",  f); break;
            default:   fputc(*s, f);     break;
        }
    }
}

/*
 * aoqmm_register — register display metadata for your mod.
 * Writes modconfigs/<name>.meta.json. Called every load (overwrites meta to
 * stay current). The mod manager uses this to show a human-readable name,
 * version, and author instead of the raw .so filename.
 */
static inline void aoqmm_register(const char *so_file, const char *display_name,
                                   const char *version,  const char *author,
                                   const char *description)
{
    mkdir(AOQMM_CFG_DIR, 0755);
    char name[64];
    _aoqmm_so_to_name(so_file, name, sizeof(name));
    char path[512], tmp[520];
    snprintf(path, sizeof(path), "%s%s.meta.json", AOQMM_CFG_DIR, name);
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    /* temp + rename: a crash mid-write must not leave a corrupt meta file */
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fputs("{\n  \"display_name\": \"", f);
    _aoqmm_fput_json(f, display_name ? display_name : so_file);
    fputs("\",\n  \"version\": \"", f);
    _aoqmm_fput_json(f, version ? version : "unknown");
    fputs("\",\n  \"author\": \"", f);
    _aoqmm_fput_json(f, author ? author : "unknown");
    fputs("\",\n  \"description\": \"", f);
    _aoqmm_fput_json(f, description ? description : "");
    fputs("\"\n}\n", f);
    if (fclose(f) != 0) { unlink(tmp); return; }
    if (rename(tmp, path) != 0) unlink(tmp);
}

/* modconfig.c's merge, if this mod links it (weak: mods that don't link
 * modconfig.c still build, and this resolves to NULL for them). */
extern int merge_config_defaults(const char *so_name, const char *defaults_json)
    __attribute__((weak));

typedef int (*_aoqmm_merge_fn)(const char *so_name, const char *defaults_json);

static inline _aoqmm_merge_fn _aoqmm_find_merge(void)
{
    if (merge_config_defaults) return merge_config_defaults;
    /* Not linked into this mod: borrow the loader's copy (loader v1.4+). */
    void *h = dlopen("libmodloader.so", RTLD_NOW | RTLD_NOLOAD);
    _aoqmm_merge_fn fn = h ? (_aoqmm_merge_fn)dlsym(h, "merge_config_defaults") : NULL;
    if (h) dlclose(h);   /* NOLOAD handle only drops the refcount it added */
    return fn;
}

/*
 * aoqmm_ensure_config — create or update your mod's config file.
 * First run: writes json_content as the config. Later runs: entries you've
 * added to json_content since are merged into the existing file, and
 * descriptions/types are refreshed, while every value the user changed is
 * kept (unless that entry's value type changed). json_content must be a
 * valid config JSON in the format used by the mod manager (see modconfig.h
 * for the schema). With no merge implementation available (mod doesn't link
 * modconfig.c and runs on a loader older than v1.4) it falls back to the
 * old behaviour: write only if the file doesn't exist.
 */
static inline void aoqmm_ensure_config(const char *so_file, const char *json_content)
{
    mkdir(AOQMM_CFG_DIR, 0755);
    _aoqmm_merge_fn merge = _aoqmm_find_merge();
    if (merge && merge(so_file, json_content) >= 0) return;

    char name[64];
    _aoqmm_so_to_name(so_file, name, sizeof(name));
    char path[512], tmp[520];
    snprintf(path, sizeof(path), "%s%s.json", AOQMM_CFG_DIR, name);
    struct stat st;
    if (stat(path, &st) == 0) return;  /* already exists — preserve user edits */
    /* temp + rename: an interrupted first run must not leave a truncated
     * config that then "exists" and blocks the defaults forever */
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    int ok = fputs(json_content, f) >= 0;
    ok = (fclose(f) == 0) && ok;
    if (!ok) { unlink(tmp); return; }
    if (rename(tmp, path) != 0) unlink(tmp);
}
