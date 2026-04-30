<p align="center">
  <img src="favicon.png" alt="NooRoticX" width="48"/>
</p>

<h1 align="center">obs-riptheai-plugin</h1>

<p align="center">
  <a href="#vendor-requests">API</a>
  &nbsp;&middot;&nbsp;
  <a href="#response-schemas">Schemas</a>
  &nbsp;&middot;&nbsp;
  <a href="#building">Building</a>
  &nbsp;&middot;&nbsp;
  <a href="#installing">Installing</a>
</p>

---

<p align="center">
  <img src="obs_studio_with_text.png" alt="OBS Studio" height="48"/>
  &nbsp;&nbsp;&nbsp;&nbsp;
  <img src="websocket_logo_image.png" alt="WebSocket" height="48"/>
</p>

<p align="center">
  <strong>OBS Studio plugin. System health + source profiling over WebSocket.</strong>
</p>

<p align="center">
  CPU, memory, FPS, stream stats, per-source GPU/CPU render cost.<br/>
  Any WebSocket client can query it. Bots, dashboards, overlays, whatever.
</p>

## Why does this exist?

The [RipTheAI](https://twitch.tv/nooroticx) bot needed real-time OBS health data: is the stream lagging? Which source is eating GPU? How much disk is left? Polling obs-websocket's built-in stats gets you some of that, but not per-source profiler breakdowns.

This plugin registers vendor requests on the `"riptheai"` namespace. Four calls give you everything. Zero config: the plugin loads, registers its handlers, done.

Works with any obs-websocket 5.x client, not just the RipTheAI bot.

## Quick Start

```javascript
import OBSWebSocket from 'obs-websocket-js';

const obs = new OBSWebSocket();
await obs.connect('ws://localhost:4455');

// check plugin is loaded
const ping = await obs.call('CallVendorRequest', {
  vendorName: 'riptheai',
  requestType: 'ping',
});
// { version: "0.1.0", features: ["health", "profiler"] }

// get system health
const health = await obs.call('CallVendorRequest', {
  vendorName: 'riptheai',
  requestType: 'get_health',
});
// { cpu: { load: 12.4 }, memory: { usedGb: 14.2 }, obs: { activeFps: 60 }, ... }
```

## Requirements

| What | Version |
|------|---------|
| OBS Studio | **31+** (source profiler API) |
| obs-websocket | **5.x** (ships with OBS 28+) |
| CMake | 3.16+ (build only) |
| MSVC or GCC | C11 (build only) |

## Vendor Requests

All requests go through `CallVendorRequest` with `vendorName: "riptheai"`:

| Request | What you get | Input |
|---------|-------------|-------|
| `ping` | Plugin version + feature list | none |
| `get_health` | CPU, memory, OBS render stats, stream status, disk space | none |
| `get_profiler` | All sources with CPU/GPU % + per-filter breakdown | none |
| `get_profiler_source` | Single source profiler data | `{ sourceName: "..." }` |

## Response Schemas

### `ping`

```json
{
  "version": "0.1.0",
  "features": ["health", "profiler"]
}
```

### `get_health`

```json
{
  "cpu": { "load": 12.4 },
  "memory": {
    "totalGb": 31.9,
    "usedGb": 14.2,
    "percent": 44.5,
    "obsProcessMb": 842.3
  },
  "obs": {
    "activeFps": 60.0,
    "avgFrameTimeMs": 4.2,
    "totalFrames": 185420,
    "laggedFrames": 12,
    "outputTotalFrames": 185400,
    "outputSkippedFrames": 3
  },
  "stream": {
    "active": true,
    "totalBytes": 482910234,
    "droppedFrames": 0,
    "totalFrames": 92400,
    "congestion": 0.0
  },
  "diskFreeGb": 234.5
}
```

### `get_profiler`

```json
{
  "sources": [
    {
      "name": "Game Capture",
      "type": "game_capture",
      "cpuPercent": 2.1,
      "gpuPercent": 8.4,
      "renderAvgMs": 0.35,
      "renderMaxMs": 1.2,
      "tickAvgMs": 0.02,
      "gpuRenderAvgMs": 1.4,
      "gpuRenderMaxMs": 3.1,
      "active": true,
      "width": 1920,
      "height": 1080,
      "filters": [
        {
          "name": "Color Correction",
          "filterKind": "color_filter_v2",
          "enabled": true,
          "cpuPercent": 0.3,
          "gpuPercent": 1.1
        }
      ]
    }
  ]
}
```

## Architecture

```
src/
  plugin.c      # OBS module lifecycle (load > post_load > unload)
  plugin.h      # Version, config keys, function declarations
  vendor.c      # WebSocket vendor request handlers
  health.c      # CPU, memory, OBS stats, stream status, disk
  profiler.c    # Source profiler (CPU/GPU %) with per-filter enumeration
```

The plugin registers vendor requests in `obs_module_post_load` so obs-websocket is guaranteed to be loaded first. The profiler activates lazily on first request, not at startup.

## Building

```bash
mkdir build && cd build
cmake -DOBS_DIR="C:/Program Files/obs-studio" ..
cmake --build . --config Release
```

## Installing

```bash
cmake --install .
```

Or copy `obs-riptheai-plugin.dll` to:

```
C:\Program Files\obs-studio\obs-plugins\64bit\
```

Restart OBS. Look for `[riptheai]` in the log.

## Configuration

| Key | Default | What it does |
|-----|---------|-------------|
| `health_interval_ms` | 5000 | Health collection interval |
| `profiler_enabled` | false | Enable profiler at startup |
| `profiler_threshold_pct` | 15.0 | Profiler alert threshold (%) |

## License

GPL v2 (same as OBS Studio)

---

<p align="center">
  <img src="wutang_fullyellow.png" alt="Wu-Tang" width="28"/>
</p>

<p align="center"><strong>C.R.E.A.M.</strong><br/>Code Rules Everything Around Me.</p>
