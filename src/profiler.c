/*
 * profiler.c — OBS Source Profiler data collection
 *
 * Wraps the OBS source profiler API (OBS 31+) to expose per-source
 * and per-filter CPU/GPU render cost data.
 */

#include "plugin.h"
#include <util/platform.h>
#include <util/source-profiler.h>

/* ── State ────────────────────────────────────────────────── */
static bool profiler_active = false;

/* ── Init / Shutdown ──────────────────────────────────────── */

void profiler_init(void)
{
	profiler_active = false;
	blog(LOG_INFO,
	     "[riptheai:profiler] Initialized (inactive until requested)");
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
}

/* ── Helper: fill data for a single source ────────────────── */
static void fill_source_data(obs_data_t *out, obs_source_t *source)
{
	profiler_result_t result;
	const char *name;
	uint64_t frame_ns;
	double cpu_pct;
	double gpu_pct;

	if (!out || !source)
		return;

	memset(&result, 0, sizeof(result));
	source_profiler_fill_result(source, &result);

	name = obs_source_get_name(source);
	frame_ns = obs_get_frame_interval_ns();

	obs_data_set_string(out, "name", name ? name : "(unnamed)");
	obs_data_set_string(out, "type", obs_source_get_id(source));

	/* CPU metrics */
	cpu_pct = frame_ns > 0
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
	gpu_pct = frame_ns > 0 ? (double)result.render_gpu_sum /
					   (double)frame_ns * 100.0
				: 0.0;
	obs_data_set_double(out, "gpuPercent", gpu_pct);
	obs_data_set_double(out, "gpuRenderAvgMs",
			    (double)result.render_gpu_avg / 1000000.0);
	obs_data_set_double(out, "gpuRenderMaxMs",
			    (double)result.render_gpu_max / 1000000.0);

	/* Source info */
	obs_data_set_bool(out, "active", obs_source_active(source));
	obs_data_set_int(out, "width",
			 (long long)obs_source_get_width(source));
	obs_data_set_int(out, "height",
			 (long long)obs_source_get_height(source));
}

/* ── Helper: collect filter data for a source ─────────────── */
static void filter_enum_cb(obs_source_t *parent, obs_source_t *filter,
			   void *param)
{
	obs_data_array_t *arr = (obs_data_array_t *)param;
	obs_data_t *fdata;

	(void)parent;

	fdata = obs_data_create();
	fill_source_data(fdata, filter);
	obs_data_set_string(fdata, "filterKind",
			    obs_source_get_id(filter));
	obs_data_set_bool(fdata, "enabled", obs_source_enabled(filter));
	obs_data_array_push_back(arr, fdata);
	obs_data_release(fdata);
}

static obs_data_array_t *collect_filters(obs_source_t *source)
{
	obs_data_array_t *arr;

	arr = obs_data_array_create();
	obs_source_enum_filters(source, filter_enum_cb, arr);
	return arr;
}

/* ── Callback for obs_enum_sources ────────────────────────── */
struct enum_ctx {
	obs_data_array_t *sources;
};

static bool enum_source_cb(void *param, obs_source_t *source)
{
	struct enum_ctx *ctx = (struct enum_ctx *)param;
	obs_data_t *sdata;
	obs_data_array_t *filters;

	sdata = obs_data_create();
	fill_source_data(sdata, source);

	/* Attach filter profiling data */
	filters = collect_filters(source);
	obs_data_set_array(sdata, "filters", filters);
	obs_data_array_release(filters);

	obs_data_array_push_back(ctx->sources, sdata);
	obs_data_release(sdata);

	return true; /* continue enumeration */
}

/* ── Public: collect profiler data for all sources ─────────── */
void profiler_collect_all(obs_data_t *out)
{
	struct enum_ctx ctx;

	if (!out)
		return;

	ensure_profiler_enabled();

	ctx.sources = obs_data_array_create();
	obs_enum_sources(enum_source_cb, &ctx);
	obs_data_set_array(out, "sources", ctx.sources);
	obs_data_array_release(ctx.sources);
}

/* ── Public: collect profiler data for a single source ─────── */
void profiler_collect(obs_data_t *out, const char *source_name)
{
	obs_source_t *source;
	obs_data_array_t *filters;

	if (!out || !source_name)
		return;

	ensure_profiler_enabled();

	source = obs_get_source_by_name(source_name);
	if (!source) {
		obs_data_set_string(out, "error", "Source not found");
		return;
	}

	fill_source_data(out, source);

	filters = collect_filters(source);
	obs_data_set_array(out, "filters", filters);
	obs_data_array_release(filters);

	obs_source_release(source);
}
