// config.c — see config.h. Deliberately tiny: a key=value reader that
// ignores sections and comments, plus env-var overrides. No allocations,
// no failure paths that can crash.
#include "config.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

static int env_int(const char *name, int fallback)
{
    char buf[32] = {0};
    // kernel32 API, not the CRT's GetEnvironmentA (portable MSVC/MinGW)
    if (GetEnvironmentVariableA(name, buf, sizeof(buf)) != 0) {
        char *end = 0;
        long v = strtol(buf, &end, 10);
        if (end && end != buf)
            return (int)v;
    }
    return fallback;
}

void cojvr_config_load(cojvr_config_t *out)
{
    out->enabled = 1;
    out->log_level = 1;

    // ini next to the module: we resolve it via a temp buffer with the same
    // trick as the logger — GetModuleFileNameA on the caller's own module is
    // not visible here, so we use the process exe dir (the game dir when
    // launched normally) and the current dir as fallbacks.
    char candidates[2][MAX_PATH];
    int n = 0;
    if (GetModuleFileNameA(GetModuleHandleA(NULL), candidates[n], MAX_PATH)) {
        char *s = strrchr(candidates[n], '\\');
        if (s) { *s = 0; n++; }
    }
    if (GetCurrentDirectoryA(MAX_PATH, candidates[n]))
        n++;

    for (int i = 0; i < n; i++) {
        char path[2 * MAX_PATH + 16];
        snprintf(path, sizeof(path), "%s\\vr_mod.ini", candidates[i]);
        FILE *fp = fopen(path, "r");
        if (!fp)
            continue;
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            char *eq = strchr(line, '=');
            if (!eq)
                continue;
            *eq = 0;
            char key[64];
            strncpy(key, line, sizeof(key) - 1);
            key[sizeof(key) - 1] = 0;
            // trim
            size_t klen = strlen(key);
            while (klen && (key[klen-1] == ' ' || key[klen-1] == '\r' || key[klen-1] == '\n'))
                key[--klen] = 0;
            char *val = eq + 1;
            char *hash = strchr(val, '#');
            if (hash) *hash = 0;
            if (_stricmp(key, "enabled") == 0)
                out->enabled = atoi(val);
            else if (_stricmp(key, "log_level") == 0)
                out->log_level = atoi(val);
        }
        fclose(fp);
        break; // first readable ini wins
    }

    // env overrides win over the file
    out->enabled   = env_int("COJVR_ENABLED",   out->enabled);
    out->log_level = env_int("COJVR_LOG_LEVEL", out->log_level);
}
