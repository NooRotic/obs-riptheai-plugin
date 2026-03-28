/*
 * vendor.c — OBS WebSocket vendor request registration
 *
 * Registers custom vendor requests on the "riptheai" vendor namespace.
 * Bot calls these via CallVendorRequest("riptheai", "request_name", data).
 *
 * Requests:
 *   "ping"         → { version, features[] }
 *   "get_health"   → { cpu, memory, obs, stream, diskFreeGb }
 *   "get_profiler"      → { sources: [{ name, cpuPercent, gpuPercent, filters: [...] }] }
 *   "get_profiler_source" → single source profiler data (requires sourceName in request)
 */

#include "plugin.h"
#include "obs-websocket-api.h"

/* ── Vendor handle ────────────────────────────────────────── */
static obs_websocket_vendor vendor = NULL;

/* ── Request handlers ─────────────────────────────────────── */

static void on_ping(obs_data_t *request, obs_data_t *response, void *priv)
{
	UNUSED_PARAMETER(request);
	UNUSED_PARAMETER(priv);

	obs_data_set_string(response, "version", RIPTHEAI_PLUGIN_VERSION);

	obs_data_array_t *features = obs_data_array_create();

	obs_data_t *f1 = obs_data_create();
	obs_data_set_string(f1, "name", "health");
	obs_data_array_push_back(features, f1);
	obs_data_release(f1);

	obs_data_t *f2 = obs_data_create();
	obs_data_set_string(f2, "name", "profiler");
	obs_data_array_push_back(features, f2);
	obs_data_release(f2);

	obs_data_set_array(response, "features", features);
	obs_data_array_release(features);

	blog(LOG_DEBUG, "[riptheai:vendor] ping → v%s",
	     RIPTHEAI_PLUGIN_VERSION);
}

static void on_get_health(obs_data_t *request, obs_data_t *response,
			  void *priv)
{
	UNUSED_PARAMETER(request);
	UNUSED_PARAMETER(priv);

	health_collect(response);

	blog(LOG_DEBUG, "[riptheai:vendor] get_health → collected");
}

static void on_get_profiler(obs_data_t *request, obs_data_t *response,
			    void *priv)
{
	UNUSED_PARAMETER(request);
	UNUSED_PARAMETER(priv);

	profiler_collect_all(response);

	blog(LOG_DEBUG, "[riptheai:vendor] get_profiler → collected all sources");
}

static void on_get_profiler_source(obs_data_t *request, obs_data_t *response,
				   void *priv)
{
	UNUSED_PARAMETER(priv);

	const char *source_name =
		obs_data_get_string(request, "sourceName");

	if (!source_name || !*source_name) {
		obs_data_set_string(response, "error",
				    "sourceName is required");
		return;
	}

	profiler_collect(response, source_name);

	blog(LOG_DEBUG,
	     "[riptheai:vendor] get_profiler_source → %s",
	     source_name);
}

/* ── Init / Shutdown ──────────────────────────────────────── */

void vendor_init(void)
{
	vendor = obs_websocket_register_vendor(RIPTHEAI_VENDOR_NAME);

	if (!vendor) {
		blog(LOG_WARNING,
		     "[riptheai:vendor] Failed to register vendor — "
		     "obs-websocket may not be loaded yet. "
		     "Vendor requests will not be available.");
		return;
	}

	obs_websocket_vendor_register_request(
		vendor, "ping", on_ping, NULL);
	obs_websocket_vendor_register_request(
		vendor, "get_health", on_get_health, NULL);
	obs_websocket_vendor_register_request(
		vendor, "get_profiler", on_get_profiler, NULL);
	obs_websocket_vendor_register_request(
		vendor, "get_profiler_source", on_get_profiler_source, NULL);

	blog(LOG_INFO,
	     "[riptheai:vendor] Registered 4 vendor requests on \"%s\"",
	     RIPTHEAI_VENDOR_NAME);
}

void vendor_shutdown(void)
{
	/* OBS handles vendor cleanup on module unload —
	   no explicit deregistration needed */
	vendor = NULL;
}
