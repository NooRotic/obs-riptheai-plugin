/*
 * plugin.c — OBS plugin lifecycle
 *
 * Entry point for OBS to load/unload the plugin.
 * Initializes vendor requests, health collection, and profiler.
 */

#include "plugin.h"
#include <util/platform.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-riptheai-plugin", "en-US")

MODULE_EXPORT const char *obs_module_name(void)
{
	return "RipTheAI Plugin";
}

MODULE_EXPORT const char *obs_module_description(void)
{
	return "Exposes system health, source profiling, and OBS events "
	       "over WebSocket vendor requests for the RipTheAI bot.";
}

bool obs_module_load(void)
{
	blog(LOG_INFO,
	     "[riptheai] Loading obs-riptheai-plugin v%s",
	     RIPTHEAI_PLUGIN_VERSION);

	/* Initialize non-vendor subsystems */
	health_init();
	profiler_init();

	blog(LOG_INFO, "[riptheai] Plugin loaded — waiting for post_load to register vendor");
	return true;
}

/*
 * obs_module_post_load — called AFTER all plugins are loaded.
 * This is where vendor registration MUST happen, because obs-websocket
 * needs to be loaded first for the proc handler to be available.
 */
void obs_module_post_load(void)
{
	vendor_init();
	blog(LOG_INFO, "[riptheai] Vendor requests registered");
}

void obs_module_unload(void)
{
	blog(LOG_INFO, "[riptheai] Unloading plugin...");

	vendor_shutdown();
	profiler_shutdown();
	health_shutdown();

	blog(LOG_INFO, "[riptheai] Plugin unloaded");
}
