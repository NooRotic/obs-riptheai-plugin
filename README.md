# obs-riptheai-plugin

OBS Studio plugin that exposes system health, per-source/filter performance profiling, and OBS events over WebSocket vendor requests.

**Built for the [RipTheAI](https://twitch.tv/nooroticx) streaming bot** — but works with any OBS WebSocket client.

## Features

- **System health** — CPU, memory, OBS FPS/render stats, stream status, disk space
- **Source profiler** — per-source and per-filter CPU% and GPU% render cost (OBS 31+)
- **WebSocket vendor API** — all data accessible via `CallVendorRequest("riptheai", ...)`
- **Zero config** — plugin loads, registers vendor requests, done

## Requirements

- OBS Studio 31+ (for source profiler API)
- obs-websocket 5.x (ships with OBS 28+)

## Vendor Requests

All requests use `CallVendorRequest` with `vendorName: "riptheai"`:

| Request | Description | Input |
|---------|-------------|-------|
| `ping` | Check plugin is loaded | — |
| `get_health` | System + OBS health data | — |
| `get_profiler` | All sources with CPU/GPU % and filter breakdown | — |
| `get_profiler_source` | Single source profiler data | `{ sourceName: "..." }` |

### Example (obs-websocket-js)

```javascript
const result = await obs.call('CallVendorRequest', {
  vendorName: 'riptheai',
  requestType: 'get_health',
});
console.log(result.responseData);
// { cpu: { load: 45.2 }, memory: { usedGb: 12.4, ... }, obs: { activeFps: 30.0, ... }, ... }
```

## Building

```bash
mkdir build && cd build
cmake -DOBS_DIR="C:/Program Files/obs-studio" ..
cmake --build . --config Release
```

## Installing

Copy `obs-riptheai-plugin.dll` to:
```
C:\Program Files\obs-studio\obs-plugins\64bit\
```

Or use `cmake --install .`

## License

GPL v2 (same as OBS Studio)

## C.R.E.A.M.

Code Rules Everything Around Me.
