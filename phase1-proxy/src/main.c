// main.c — CoJGunslinger VR mod, Phase 1 foothold.
//
// This DLL is built AS winmm.dll and dropped next to CoJGunslinger.exe.
// The loader finds it first (app dir precedes System32), binds the game's
// winmm imports to our exports, and we tail-forward every call to the real
// winmm.dll (loaded by full System32 path, so we never resolve to ourselves).
//
// Fail-safe doctrine (PLAYBOOK.md, standing doctrine):
//   - the mod never crashes the game: every failure path degrades to
//     "return 0 / no log / stock behaviour";
//   - forwarding is ALWAYS on — config can silence logging, but a disabled
//     mod is a passthrough, not a brick;
//   - hot path is a single tail-jmp: no instrumentation overhead in v0.1.
//
// v0.1 scope (Phase 1.1–1.3): load, log the banner, prove liveness, prove
// the game runs stock-identical with us in the chain. No hooks yet.

#include <windows.h>
#include <process.h> // GetEnvironmentA is in the CRT, not windows.h
#include <stdio.h>
#include <stdint.h>
#ifdef _MSC_VER
#define snprintf _snprintf
#endif

#include "logger.h"
#include "config.h"

// ---------------------------------------------------------------------------
// Export table — single source of truth (X-macro in export_list.inc).
// ---------------------------------------------------------------------------

// NOTE the trailing comma in the stringifier: export_list.inc lines carry
// no commas, so without it all 98 literals would concatenate into ONE
// string and the table would silently have a single element.
#define WINMM_EXPORT(idx, name) #name,
static const char *g_export_names[] = {
#include "export_list.inc"
};
#undef WINMM_EXPORT

#define EXPORT_COUNT (int)(sizeof(g_export_names) / sizeof(g_export_names[0]))

static HMODULE g_real_winmm = NULL;
static void   *g_targets[EXPORT_COUNT];
static int     g_resolved_count = 0;

// ---------------------------------------------------------------------------
// Forwarding stubs — one per export, defined under internal names
// (cojvr_fwd_<idx>). The public export names (timeGetTime, waveOutWrite, ...)
// are bound to these stubs by winmm.def at link time — we cannot name the
// functions directly because <windows.h> (via mmsystem.h) already declares
// them with real prototypes, which would conflict.
//
// The tail-jmp preserves cdecl arg passing exactly, so this is correct for
// any argument count/type mix. No target (real dll failed to load) ->
// return 0, never crash.
// ---------------------------------------------------------------------------

#ifdef _MSC_VER
#define WINMM_EXPORT(idx, name) \
    void cojvr_fwd_##idx(void) { \
        __asm { \
            mov  eax, DWORD PTR [OFFSET g_targets + (idx) * 4] \
            test eax, eax \
            je   cojvr_nofwd_##idx \
            jmp  eax \
        cojvr_nofwd_##idx: \
            xor  eax, eax \
            ret \
        } \
    }
#else
#define WINMM_EXPORT(idx, name) \
    void cojvr_fwd_##idx(void) { \
        __asm__ __volatile__( \
            "movl  %[t], %%eax\n\t" \
            "testl %%eax, %%eax\n\t" \
            "je    1f\n\t" \
            "jmpl  *%%eax\n\t" \
            "1:\n\t" \
            "xorl  %%eax, %%eax\n\t" \
            "ret\n\t" \
            : \
            : [t] "m"(g_targets[idx]) \
            : "eax" \
        ); \
    }
#endif
#include "export_list.inc"
#undef WINMM_EXPORT

// ---------------------------------------------------------------------------
// Init
// ---------------------------------------------------------------------------

static void load_real_winmm(void)
{
    char sysdir[MAX_PATH];
    if (!GetSystemDirectoryA(sysdir, MAX_PATH)) {
        LOG_FATAL("GetSystemDirectory failed — all winmm calls will fail-safe to 0");
        return;
    }
    char path[MAX_PATH + 32];
    snprintf(path, sizeof(path), "%s\\winmm.dll", sysdir);

    // Full path: "C:\Windows\System32\winmm.dll" seen from a 32-bit process
    // is the 32-bit system winmm. Never LoadLibrary("winmm.dll") bare — that
    // could resolve to THIS module.
    g_real_winmm = LoadLibraryA(path);
    if (!g_real_winmm) {
        LOG_FATAL("LoadLibrary(%s) failed err=%lu — all winmm calls will fail-safe to 0",
                  path, (unsigned long)GetLastError());
        return;
    }

    int ok = 0;
    for (int i = 0; i < EXPORT_COUNT; i++) {
        g_targets[i] = (void *)(uintptr_t)GetProcAddress(g_real_winmm, g_export_names[i]);
        if (g_targets[i])
            ok++;
    }
    g_resolved_count = ok;
    LOG_INFO("real winmm at %p — resolved %d/%d exports",
             (void *)g_real_winmm, ok, EXPORT_COUNT);

    if (ok < EXPORT_COUNT)
        LOG_WARN("some exports missing on this OS build — regenerate export_list.inc "
                 "with src/tools/gen_exports.py; affected calls fail-safe to 0");
}

// ---------------------------------------------------------------------------
// DllMain — Phase 1.3 liveness check: banner + resolved count in the log is
// the success signal. Everything must fall through to TRUE.
// ---------------------------------------------------------------------------

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    (void)reserved;

    if (reason == DLL_PROCESS_ATTACH) {
        // Disable the default thread so we don't add one; we use none.
        DisableThreadLibraryCalls(hinst);

        cojvr_config_t cfg;
        cojvr_config_load(&cfg);

        if (cfg.enabled) {
            cojvr_log_init((HMODULE)hinst);
            LOG_INFO("=== CoJGunslinger VR mod — winmm proxy v0.1 (Phase 1 foothold) ===");
            LOG_INFO("pid %lu, proxy base %p, config log_level=%d",
                     (unsigned long)GetCurrentProcessId(), (void *)hinst, cfg.log_level);
        } else {
            cojvr_log_init((HMODULE)hinst); // keep a log to prove we were here
            LOG_WARN("config enabled=0: passthrough mode, no further logging");
        }

        // Forwarding is ALWAYS active, enabled or not (fail-safe doctrine).
        if (cfg.enabled)
            load_real_winmm();
        else
            load_real_winmm(); // yes, deliberately the same — see doctrine

        return TRUE;
    }

    if (reason == DLL_PROCESS_DETACH) {
        cojvr_log_shutdown();
        return TRUE;
    }

    return TRUE;
}
