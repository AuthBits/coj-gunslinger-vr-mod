// logger.h — minimal, fail-safe logger for the CoJGunslinger VR mod.
// Never crashes the host process: any I/O failure is swallowed (after one
// warning). Thread-safe via a critical section.
#ifndef COJVR_LOGGER_H
#define COJVR_LOGGER_H

#include <windows.h>

// Must be called once, early (DllMain). Resolves the log path:
//   1. env COJVR_LOG_PATH
//   2. <dir of this dll>\coj_vr_mod.log
//   3. %TEMP%\coj_vr_mod.log
// If none can be opened, logging is silently disabled (fail-safe).
void cojvr_log_init(HMODULE self_module);

// level: "info" | "warn" | "fatal" | "debug"
void cojvr_log(const char *level, const char *fmt, ...);

void cojvr_log_shutdown(void);

#define LOG_INFO(...)  cojvr_log("info",  __VA_ARGS__)
#define LOG_WARN(...)  cojvr_log("warn",  __VA_ARGS__)
#define LOG_FATAL(...) cojvr_log("fatal", __VA_ARGS__)
#define LOG_DBG(...)   cojvr_log("debug", __VA_ARGS__)

#endif
