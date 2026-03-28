#pragma once

/*
 * obs-riptheai-plugin
 *
 * A lightweight OBS plugin that exposes system health, source profiling,
 * and OBS events over WebSocket vendor requests/events.
 *
 * Designed as an accelerator for the RipTheAI bot — not a dependency.
 * The bot works without it; the plugin makes everything richer.
 */

#include <obs-module.h>
#include <obs-frontend-api.h>

/* ── Version ─────────────────────────────────────────────── */
#define RIPTHEAI_PLUGIN_VERSION "0.1.0"
#define RIPTHEAI_VENDOR_NAME "riptheai"

/* ── Config keys (saved to OBS config) ────────────────────── */
#define CONFIG_SECTION "riptheai-plugin"
#define CONFIG_HEALTH_INTERVAL_MS "health_interval_ms"
#define CONFIG_PROFILER_ENABLED "profiler_enabled"
#define CONFIG_PROFILER_THRESHOLD "profiler_threshold_pct"

/* ── Default values ───────────────────────────────────────── */
#define DEFAULT_HEALTH_INTERVAL_MS 5000
#define DEFAULT_PROFILER_ENABLED false
#define DEFAULT_PROFILER_THRESHOLD 15.0f

/* ── Module functions (called from plugin.c) ──────────────── */

/* vendor.c */
void vendor_init(void);
void vendor_shutdown(void);

/* health.c */
void health_init(void);
void health_shutdown(void);
void health_collect(obs_data_t *out);

/* profiler.c */
void profiler_init(void);
void profiler_shutdown(void);
void profiler_collect(obs_data_t *out, const char *source_name);
void profiler_collect_all(obs_data_t *out);
