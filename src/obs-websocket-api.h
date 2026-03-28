/*
 * obs-websocket-api.h — Vendor API header
 *
 * Minimal header for OBS WebSocket vendor request/event registration.
 * Based on: https://github.com/obsproject/obs-websocket/blob/master/lib/obs-websocket-api.h
 *
 * The functions are resolved at runtime via obs_get_proc_handler().
 * No linking against obs-websocket is needed — just include this header.
 */

#pragma once

#include <obs.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Opaque handle returned by obs_websocket_register_vendor() */
typedef void *obs_websocket_vendor;

/*
 * Callback signature for vendor requests.
 *   request_data  — JSON data sent by the client (may be NULL)
 *   response_data — JSON data to return to the client (pre-created, add fields)
 *   priv_data     — user pointer passed at registration time
 */
typedef void (*obs_websocket_request_callback)(obs_data_t *request_data,
					       obs_data_t *response_data,
					       void *priv_data);

/*
 * Register a vendor namespace. Returns a handle used for subsequent calls.
 * The vendor name must be unique across all loaded plugins.
 *
 * Returns NULL if obs-websocket is not loaded or the name is already taken.
 */
static inline obs_websocket_vendor
obs_websocket_register_vendor(const char *vendor_name)
{
	proc_handler_t *ph = obs_get_proc_handler();
	if (!ph)
		return NULL;

	calldata_t cd = {0};
	calldata_set_string(&cd, "name", vendor_name);

	proc_handler_call(ph, "WS_API_RegisterVendor", &cd);

	obs_websocket_vendor ret =
		(obs_websocket_vendor)calldata_ptr(&cd, "vendor");
	calldata_free(&cd);
	return ret;
}

/*
 * Register a vendor request. The callback is invoked when a client sends:
 *   { "requestType": "CallVendorRequest",
 *     "requestData": { "vendorName": "<vendor>", "requestType": "<name>", "requestData": {...} } }
 */
static inline bool obs_websocket_vendor_register_request(
	obs_websocket_vendor vendor, const char *request_name,
	obs_websocket_request_callback callback, void *priv_data)
{
	proc_handler_t *ph = obs_get_proc_handler();
	if (!ph || !vendor)
		return false;

	calldata_t cd = {0};
	calldata_set_ptr(&cd, "vendor", vendor);
	calldata_set_string(&cd, "type", request_name);
	calldata_set_ptr(&cd, "callback", (void *)callback);
	calldata_set_ptr(&cd, "priv_data", priv_data);

	bool success = proc_handler_call(
		ph, "WS_API_VendorRegisterRequest", &cd);
	calldata_free(&cd);
	return success;
}

/*
 * Emit a vendor event to all connected WebSocket clients subscribed to vendor events.
 *   { "eventType": "VendorEvent",
 *     "eventData": { "vendorName": "<vendor>", "eventType": "<type>", "eventData": {...} } }
 */
static inline void
obs_websocket_vendor_emit_event(obs_websocket_vendor vendor,
				const char *event_type,
				obs_data_t *event_data)
{
	proc_handler_t *ph = obs_get_proc_handler();
	if (!ph || !vendor)
		return;

	calldata_t cd = {0};
	calldata_set_ptr(&cd, "vendor", vendor);
	calldata_set_string(&cd, "type", event_type);
	calldata_set_ptr(&cd, "data", (void *)event_data);

	proc_handler_call(ph, "WS_API_VendorEmitEvent", &cd);
	calldata_free(&cd);
}

#ifdef __cplusplus
}
#endif
