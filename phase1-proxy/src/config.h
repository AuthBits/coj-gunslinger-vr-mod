// config.h — file/env driven configuration for the CoJGunslinger VR mod.
// Precedence: environment variables > vr_mod.ini (next to the dll) > defaults.
#ifndef COJVR_CONFIG_H
#define COJVR_CONFIG_H

typedef struct {
    int enabled;    // 0 = inert passthrough (everything forwarded, nothing logged)
    int log_level;  // 0 = fatal only, 1 = info, 2 = debug (per-export first-call trace)
} cojvr_config_t;

// Reads vr_mod.ini + env overrides. Safe to call repeatedly; cheap.
void cojvr_config_load(cojvr_config_t *out);

#endif
