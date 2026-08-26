// logger.c — see logger.h. Fail-safe by construction: every failure path
// just disables logging; nothing here may throw or abort the host process.
#include "logger.h"
#include <stdio.h>
#include <stdarg.h>

static CRITICAL_SECTION g_cs;
static int              g_cs_init = 0;
static FILE            *g_fp = NULL;
static char             g_path[4096] = {0};
static int              g_disabled = 0;

static void disable(const char *why)
{
    if (!g_disabled) {
        g_disabled = 1;
        g_fp = NULL;
    }
    (void)why;
}

void cojvr_log_init(HMODULE self_module)
{
    InitializeCriticalSection(&g_cs);
    g_cs_init = 1;

    char dir[MAX_PATH] = {0};
    GetModuleFileNameA(self_module, dir, MAX_PATH);
    char *slash = strrchr(dir, '\\');
    if (slash) *slash = 0; // dir of this dll == game dir when installed

    // GetEnvironmentVariableA is the kernel32 API (portable across
    // MSVC/MinGW); the CRT's GetEnvironmentA is not.
    if (GetEnvironmentVariableA("COJVR_LOG_PATH", g_path, sizeof(g_path)) == 0)
        snprintf(g_path, sizeof(g_path), "%s\\coj_vr_mod.log", dir);

    g_fp = fopen(g_path, "a");
    if (!g_fp) {
        // fall back to %TEMP% (game dir may be read-only, e.g. Program Files)
        char tmp[MAX_PATH] = {0};
        if (GetTempPathA(MAX_PATH, tmp)) {
            snprintf(g_path, sizeof(g_path), "%scoj_vr_mod.log", tmp);
            g_fp = fopen(g_path, "a");
        }
    }
    if (!g_fp)
        disable("cannot open any log path");
}

void cojvr_log(const char *level, const char *fmt, ...)
{
    if (g_disabled || !g_fp)
        return;

    char body[1024];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf(body, sizeof(body) - 1, fmt, ap);
    body[sizeof(body) - 1] = 0;
    va_end(ap);

    SYSTEMTIME st;
    GetLocalTime(&st);

    EnterCriticalSection(&g_cs);
    fprintf(g_fp, "[%02d:%02d:%02d.%03d] [%s] %s\n",
            st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, level, body);
    fflush(g_fp);
    LeaveCriticalSection(&g_cs);
}

void cojvr_log_shutdown(void)
{
    if (!g_fp)
        return;
    EnterCriticalSection(&g_cs);
    fclose(g_fp);
    g_fp = NULL;
    LeaveCriticalSection(&g_cs);
}
