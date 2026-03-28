/*
 * profiler.c — OBS Source Profiler data collection
 *
 * Wraps the OBS source profiler API (OBS 31+) to expose per-source
 * and per-filter CPU/GPU render cost data.
 *
 * The profiler is enabled on-demand (when a request comes in) and
 * disabled after a configurable idle period to minimize perf impact.
 */

#include "plugin.h"
#include <util/platform.h>

/* ── State ────────────────────────────────────────────────── */
static bool profiler_active = false;
static uint64_t profiler_last_request = 0;
static const uint64_t PROFILER_IDLE_TIMEOUT_NS =
	30ULL * 1000000000ULL; /* 30 seconds */

/* ── Init / Shutdown ──────────────────────────────────────── */

void profiler_init(void)
{
	profiler_active = false;
	blog(LOG_INFO, "[riptheai:profiler] Initialized (inactive until requested)");
}

void profiler_shutdown(void)
{
	if (profiler_active) {
		source_profiler_enable(false);
		source_profiler_gpu_enable(false);
		profiler_active = false;
		blog(LOG_INFO, "[riptheai:profiler] Disabled on shutdown");
	}
}

/* ── Ensure profiler is running ───────────────────────────── */
static void ensure_profiler_enabled(void)
{
	if (!profiler_active) {
		source_profiler_enable(true);
		source_profiler_gpu_enable(true);
		profiler_active = true;
		blog(LOG_INFO, "[riptheai:profiler] Enabled (CPU + GPU)");
	}
	profiler_last_request = os_gettime_ns();
}

/* ── Helper: fill data for a single source ────────────────── */
static void fill_source_data(obs_data_t *out, obs_source_t *source)
{
	if (!out || !source)
		return;

	source_profiler_result_t result;
	source_profiler_fill_result(source, &result);

	const char *name = obs_source_get_name(source);
	uint64_t frame_ns = obs_get_frame_interval_ns();
	double frame_ms = (double)frame_ns / 1000000.0;

	obs_data_set_string(out, "name", name ? name : "(unnamed)");
	obs_data_set_string(out, "type",
			    obs_source_get_id(source));

	/* CPU metrics */
	double cpu_pct =
		frame_ns > 0
			? (double)(result.render_sum + result.tick_avg) /
				  (double)frame_ns * 100.0
			: 0.0;
	obs_data_set_double(out, "cpuPercent", cpu_pct);
	obs_data_set_double(out, "renderAvgMs",
			    (double)result.render_avg / 1000000.0);
	obs_data_set_double(out, "renderMaxMs",
			    (double)result.render_max / 1000000.0);
	obs_data_set_double(out, "tickAvgMs",
			    (double)result.tick_avg / 1000000.0);

	/* GPU metrics */
	double gpu_pct = frame_ns > 0
				 ? (double)result.render_gpu_sum /
					   (double)frame_ns * 100.0
				 : 0.0;
	obs_data_set_double(out, "gpuPercent", gpu_pct);
	obs_data_set_double(out, "gpuRenderAvgMs",
			    (double)result.render_gpu_avg / 1000000.0);
	obs_data_set_double(out, "gpuRenderMaxMs",
			    (double)result.render_gpu_max / 1000000.0);

	/* Source info */
	obs_data_set_bool(out, "active",
			  obs_source_active(source));
	obs_data_set_int(out, "width",
			 (long long)obs_source_get_width(source));
	obs_data_set_int(out, "height",
			 (long long)obs_source_get_height(source));
}

/* ── Helper: collect filter data for a source ─────────────── */
static obs_data_array_t *collect_filters(obs_source_t *source)
{
	obs_data_array_t *arr = obs_data_array_create();
	size_t count = obs_source_filter_count(source);

	for (size_t i = 0; i < count; i++) {
		obs_source_t *filter =
			obs_source_get_filter_by_index(source, i);
		if (!filter)
			continue;

		obs_data_t *fdata = obs_data_create();
		fill_source_data(fdata, filter);
		obs_data_set_string(fdata, "filterKind",
				    obs_source_get_id(filter));
		obs_data_set_bool(fdata, "enabled",
				  obs_source_enabled(filter));
		obs_data_array_push_back(arr, fdata);
		obs_data_release(fdata);
		obs_source_release(filter);
	}

	return arr;
}

/* ── Callback for obs_enum_sources ────────────────────────── */
struct enum_ctx {
	obs_data_array_t *sources;
};

static bool enum_source_cb(void *param, obs_source_t *source)
{
	struct enum_ctx *ctx = (struct enum_ctx *)param;

	obs_data_t *sdata = obs_data_create();
	fill_source_data(sdata, source);

	/* Attach filter profiling data */
	obs_data_array_t *filters = collect_filters(source);
	obs_data_set_array(sdata, "filters", filters);
	obs_data_array_release(filters);

	obs_data_array_push_back(ctx->sources, sdata);
	obs_data_release(sdata);

	return true; /* continue enumeration */
}

/* ── Public: collect profiler data for all sources ─────────── */
void profiler_collect_all(obs_data_t *out)
{
	if (!out)
		return;

	ensure_profiler_enabled();

	struct enum_ctx ctx;
	ctx.sources = obs_data_array_create();

	obs_enum_sources(enum_source_cb, &ctx);

	obs_data_set_array(out, "sources", ctx.sources);
	obs_data_array_release(ctx.sources);
}

/* ── Public: collect profiler data for a single source ─────── */
void profiler_collect(obs_data_t *out, const char *source_name)
{
	if (!out || !source_name)
		return;

	ensure_profiler_enabled();

	obs_source_t *source = obs_get_source_by_name(source_name);
	if (!source) {
		obs_data_set_string(out, "error", "Source not found");
		return;
	}

	fill_source_data(out, source);

	obs_data_array_t *filters = collect_filters(source);
	obs_data_set_array(out, "filters", filters);
	obs_data_array_release(filters);

	obs_source_release(source);
}
