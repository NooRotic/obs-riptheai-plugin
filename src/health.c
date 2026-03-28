/*
 * health.c — System health data collection
 *
 * Collects CPU, memory, OBS stats, and stream status.
 * GPU metrics (NVML) deferred to v0.2.
 */

#include "plugin.h"
#include <util/platform.h>

/* ── CPU usage tracking ───────────────────────────────────── */
static os_cpu_usage_info_t *cpu_info = NULL;

void health_init(void)
{
	cpu_info = os_cpu_usage_info_start();
	if (cpu_info)
		blog(LOG_INFO, "[riptheai:health] CPU usage tracking started");
	else
		blog(LOG_WARNING, "[riptheai:health] Failed to start CPU usage tracking");
}

void health_shutdown(void)
{
	if (cpu_info) {
		os_cpu_usage_info_destroy(cpu_info);
		cpu_info = NULL;
	}
}

/* ── Collect all health data into an obs_data_t ───────────── */
void health_collect(obs_data_t *out)
{
	if (!out)
		return;

	/* ── CPU ──────────────────────────────────────────────── */
	obs_data_t *cpu = obs_data_create();
	double cpu_usage = cpu_info ? os_cpu_usage_info_query(cpu_info) : -1.0;
	obs_data_set_double(cpu, "load", cpu_usage);
	obs_data_set_obj(out, "cpu", cpu);
	obs_data_release(cpu);

	/* ── Memory ──────────────────────────────────────────── */
	obs_data_t *mem = obs_data_create();
	uint64_t total_mem = os_get_sys_total_size();
	uint64_t free_mem = os_get_sys_free_size();
	uint64_t used_mem = total_mem - free_mem;
	uint64_t obs_mem = os_get_proc_resident_size();

	obs_data_set_double(mem, "totalGb",
			    (double)total_mem / (1024.0 * 1024.0 * 1024.0));
	obs_data_set_double(mem, "usedGb",
			    (double)used_mem / (1024.0 * 1024.0 * 1024.0));
	obs_data_set_double(
		mem, "percent",
		total_mem > 0 ? (double)used_mem / (double)total_mem * 100.0
			      : 0.0);
	obs_data_set_double(mem, "obsProcessMb",
			    (double)obs_mem / (1024.0 * 1024.0));
	obs_data_set_obj(out, "memory", mem);
	obs_data_release(mem);

	/* ── OBS rendering stats ─────────────────────────────── */
	obs_data_t *obs_stats = obs_data_create();

	obs_data_set_double(obs_stats, "activeFps", obs_get_active_fps());
	obs_data_set_double(
		obs_stats, "avgFrameTimeMs",
		(double)obs_get_average_frame_time_ns() / 1000000.0);
	obs_data_set_int(obs_stats, "totalFrames",
			 (long long)obs_get_total_frames());
	obs_data_set_int(obs_stats, "laggedFrames",
			 (long long)obs_get_lagged_frames());

	/* Encoder/output frame stats */
	video_t *video = obs_get_video();
	if (video) {
		obs_data_set_int(obs_stats, "outputTotalFrames",
				 (long long)video_output_get_total_frames(video));
		obs_data_set_int(
			obs_stats, "outputSkippedFrames",
			(long long)video_output_get_skipped_frames(video));
	}

	obs_data_set_obj(out, "obs", obs_stats);
	obs_data_release(obs_stats);

	/* ── Stream status ───────────────────────────────────── */
	obs_data_t *stream = obs_data_create();
	obs_output_t *stream_output = obs_frontend_get_streaming_output();

	if (stream_output) {
		bool active = obs_output_active(stream_output);
		obs_data_set_bool(stream, "active", active);

		if (active) {
			obs_data_set_int(
				stream, "totalBytes",
				(long long)obs_output_get_total_bytes(
					stream_output));
			obs_data_set_int(
				stream, "droppedFrames",
				obs_output_get_frames_dropped(stream_output));
			obs_data_set_int(
				stream, "totalFrames",
				obs_output_get_total_frames(stream_output));
			obs_data_set_double(
				stream, "congestion",
				(double)obs_output_get_congestion(
					stream_output));
		}

		obs_output_release(stream_output);
	} else {
		obs_data_set_bool(stream, "active", false);
	}

	obs_data_set_obj(out, "stream", stream);
	obs_data_release(stream);

	/* ── Disk space ──────────────────────────────────────── */
	int64_t free_disk = os_get_free_disk_space(".");
	obs_data_set_double(out, "diskFreeGb",
			    free_disk > 0
				    ? (double)free_disk /
					      (1024.0 * 1024.0 * 1024.0)
				    : -1.0);
}
