/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/platform.h>

#include "plugin-support.h"
#include "core/ConfigStore.hpp"
#include "core/EndpointRegistry.hpp"
#include "core/EventLog.hpp"
#include "pipeline/ControllerReaper.hpp"
#include "pipeline/HealthSampler.hpp"
#include "pipeline/OutputController.hpp"
#include "pipeline/LifecyclePolicy.hpp"
#include "ui/MultistreamDock.hpp"

#include <QMainWindow>
#include <QAction>
#include <QTimer>
#include <memory>
#include <atomic>
#include <string>
#include <unordered_map>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("streammulticast", "en-US")

/* -----------------------------------------------------------------------
 * Module-level singletons (owned by obs_module_load / obs_module_unload)
 * ----------------------------------------------------------------------- */
static std::unique_ptr<smulti::ControllerReaper>  g_reaper;
static std::unique_ptr<smulti::ConfigStore>      g_config_store;
static std::unique_ptr<smulti::EndpointRegistry> g_registry;
static std::unique_ptr<smulti::HealthSampler>    g_health_sampler;
static std::unique_ptr<smulti::EventLog>         g_event_log;
static std::unique_ptr<QTimer>                    g_lifecycle_timer;
static std::atomic<bool>                          g_exiting {false};
static bool                                       g_loading_finished {false};
static smulti::MultistreamDock *                 g_dock = nullptr; /* owned by Qt only if registration succeeded — see ensure_dock_created */

/* Last runtime state per endpoint, used only to turn state transitions into
 * human-readable Logs-tab entries without touching pipeline internals. */
namespace {
struct TrackedEndpointState {
	smulti::OutputState state {smulti::OutputState::Idle};
	std::string         last_error;
};
std::unordered_map<std::string, TrackedEndpointState> g_tracked_states;

const char *state_log_text(smulti::OutputState state)
{
	switch (state) {
	case smulti::OutputState::Starting:     return "Connecting…";
	case smulti::OutputState::Live:         return "Live";
	case smulti::OutputState::Reconnecting: return "Reconnecting…";
	case smulti::OutputState::FailedHard:   return "Connection failed";
	case smulti::OutputState::Stopping:     return "Stopping…";
	case smulti::OutputState::Idle:
	default:                                return "Stopped";
	}
}
} // namespace

/* Turn OutputController state transitions into EventLog entries for the
 * Logs tab. Runs on the Qt main thread from the lifecycle timer. */
static void track_state_changes()
{
	if (!g_registry || !g_event_log)
		return;

	for (const auto &ep : g_registry->all()) {
		auto ctrl = g_registry->controller_for(ep.id);
		if (!ctrl)
			continue;
		const smulti::OutputState state = ctrl->state();
		const std::string error = ctrl->last_error();

		auto it = g_tracked_states.find(ep.id);
		const bool had_prev = it != g_tracked_states.end();
		smulti::OutputState prev_state = smulti::OutputState::Idle;
		if (!had_prev) {
			TrackedEndpointState initial;
			initial.state = state;
			initial.last_error = error;
			g_tracked_states.emplace(ep.id, std::move(initial));
			if (state == smulti::OutputState::Idle)
				continue;
		} else {
			if (it->second.state == state && it->second.last_error == error)
				continue;
			prev_state = it->second.state;
			if (state == smulti::OutputState::Idle &&
			    prev_state == smulti::OutputState::Idle) {
				it->second.last_error = error;
				continue;
			}
			it->second.state = state;
			it->second.last_error = error;
		}

		smulti::LogLevel level = smulti::LogLevel::Info;
		std::string message = state_log_text(state);
		switch (state) {
		case smulti::OutputState::Live:
			level = smulti::LogLevel::Success;
			break;
		case smulti::OutputState::Reconnecting:
			level = smulti::LogLevel::Warning;
			if (!error.empty())
				message += " — " + error;
			break;
		case smulti::OutputState::FailedHard:
			level = smulti::LogLevel::Error;
			if (!error.empty())
				message += " — " + error;
			break;
		case smulti::OutputState::Idle:
			if (had_prev && prev_state == smulti::OutputState::FailedHard) {
				level = smulti::LogLevel::Warning;
				message = "Stopped after failure";
			}
			break;
		default:
			break;
		}
		g_event_log->push(level, ep.name, message);
	}
}

/* -----------------------------------------------------------------------
 * Lifecycle coordinator
 *
 * Runs independently of the dock/UI.  The UI may disappear, fail to
 * register, or simply be closed; linked outputs and deferred live-edit
 * restarts must continue to obey the OBS main-stream state regardless.
 * ----------------------------------------------------------------------- */
static void reconcile_output_lifecycle()
{
	if (!g_registry || g_exiting.load())
		return;

	const bool main_active = obs_frontend_streaming_active();

	for (const auto &ep : g_registry->all()) {
		auto ctrl = g_registry->controller_for(ep.id);
		if (!ctrl)
			continue;

		const auto decision = smulti::decide_lifecycle(
			ep.enabled,
			ep.linked_to_main,
			main_active,
			ctrl->state(),
			ctrl->start_blocked(),
			ctrl->start_requested(),
			ctrl->has_session_resources(),
			ctrl->manual_override());

		if (decision.cancel_start_request)
			ctrl->cancel_start_request();
		if (decision.stop)
			ctrl->stop();
		if (decision.request_start)
			ctrl->request_start_when_ready();
	}
}

/* Create and register the dock widget on demand, after OBS has restored its
 * saved dock layout. Registering during obs_module_load() runs BEFORE
 * OBSBasic::OBSInit()'s restoreState(); a dock that is absent from the saved
 * QMainWindow state is hidden by restoreState, so existing profiles would
 * never show it. */
static void ensure_dock_created()
{
	if (g_dock || !g_loading_finished || g_exiting.load() || !g_registry ||
	    !g_health_sampler || !g_event_log)
		return;

	g_dock = new smulti::MultistreamDock(
		*g_registry, *g_health_sampler, *g_event_log,
		g_config_store ? g_config_store->config_path() : std::string());

	/* obs_frontend_add_dock_by_id() returns false BEFORE calling setWidget()
	 * on a duplicate dock id, so on failure g_dock has NOT been parented
	 * into any Qt object tree and we still own it exclusively: delete it,
	 * or it leaks for the lifetime of the OBS process. */
	const bool dock_ok = obs_frontend_add_dock_by_id(
		"avanatro_streammulticast",
		obs_module_text("MultistreamDockTitle"),
		g_dock);
	if (!dock_ok) {
		obs_log(LOG_WARNING, "obs_frontend_add_dock_by_id returned false — "
		                     "dock id already in use, deleting unregistered dock");
		delete g_dock;
		g_dock = nullptr;
	}
}

/* -----------------------------------------------------------------------
 * OBS frontend-event handler
 * Reacts to main-stream start/stop to trigger "linked" endpoints.
 * ----------------------------------------------------------------------- */
static void on_frontend_event(enum obs_frontend_event event, void * /*private_data*/)
{
	if (!g_registry)
		return;

	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING) {
		g_loading_finished = true;
		ensure_dock_created();
	} else if (event == OBS_FRONTEND_EVENT_STREAMING_STARTED ||
	    event == OBS_FRONTEND_EVENT_STREAMING_STOPPED) {
		/* Manual overrides apply only to the current OBS streaming cycle.
		 * Starting or stopping the main stream restores the saved automatic
		 * behavior for linked endpoints, without changing their settings. */
		for (const auto &ep : g_registry->all()) {
			if (!ep.linked_to_main)
				continue;
			auto ctrl = g_registry->controller_for(ep.id);
			if (ctrl)
				ctrl->reset_manual_override();
		}
		obs_log(LOG_INFO, "OBS main stream state changed — reconciling linked endpoints");
		if (g_event_log)
			g_event_log->push(smulti::LogLevel::Info, "OBS",
			                  event == OBS_FRONTEND_EVENT_STREAMING_STARTED
			                      ? "Main stream started"
			                      : "Main stream stopped");
		reconcile_output_lifecycle();
	} else if (event == OBS_FRONTEND_EVENT_SCENE_CHANGED ||
	           event == OBS_FRONTEND_EVENT_TRANSITION_CHANGED ||
	           event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP ||
	           event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED) {
		/* Rotated endpoints render OBS output channel 0 (the Program
		 * transition source). Refresh when OBS may have swapped that
		 * object; refresh_program_scene() is a cheap no-op when channel 0
		 * is unchanged and drops its reference during collection cleanup. */
		for (auto &ep : g_registry->all()) {
			auto ctrl = g_registry->controller_for(ep.id);
			if (ctrl)
				ctrl->refresh_program_scene();
		}
	} else if (event == OBS_FRONTEND_EVENT_EXIT) {
		/* Freeze automatic reconciliation immediately. OBS may still report
		 * its main streaming output as active for part of shutdown; without
		 * this gate the 250 ms timer could try to restart an endpoint after
		 * we had already stopped it for exit. */
		g_exiting.store(true);
		if (g_lifecycle_timer)
			g_lifecycle_timer->stop();

		obs_log(LOG_INFO, "OBS exit — stopping all StreamMulticast outputs");
		for (auto &ep : g_registry->all()) {
			auto ctrl = g_registry->controller_for(ep.id);
			if (ctrl) {
				ctrl->cancel_start_request();
				ctrl->reset_manual_override();
				ctrl->stop();
			}
		}
		if (g_health_sampler)
			g_health_sampler->stop();

		/* Remove the dock while the frontend API is still alive. OBS has
		 * already saved the dock layout (saveAll() runs before this event)
		 * and clears the frontend callbacks right after it, so the same
		 * call in obs_module_unload() would be a silent no-op. Removing it
		 * here also guarantees the dock's child widgets (which reference
		 * g_registry/g_health_sampler) are gone before those are destroyed. */
		if (g_dock) {
			obs_frontend_remove_dock("avanatro_streammulticast");
			g_dock = nullptr;
		}
	}
}

/* -----------------------------------------------------------------------
 * obs_module_load — called by OBS when the plugin DLL is loaded
 * ----------------------------------------------------------------------- */
bool obs_module_load()
{
	g_exiting.store(false);
	obs_log(LOG_INFO, "StreamMulticast v%s loading", PLUGIN_VERSION);

	/* 1. Boot the controller reaper first — EndpointRegistry needs it for
	 * every controller it creates. */
	g_reaper = std::make_unique<smulti::ControllerReaper>();

	/* 2. Boot config store — loads endpoints from disk */
	g_config_store = std::make_unique<smulti::ConfigStore>();
	if (!g_config_store->load()) {
		obs_log(LOG_WARNING, "ConfigStore load failed — starting with empty config");
	}

	/* 2b. Activity log (feeds the Logs tab; buffer lives as long as the module) */
	g_event_log = std::make_unique<smulti::EventLog>();
	g_event_log->push(smulti::LogLevel::Info, "Plugin",
	                  std::string("StreamMulticast v") + PLUGIN_VERSION + " loaded");

	/* 3. Boot endpoint registry — populates from config store */
	g_registry = std::make_unique<smulti::EndpointRegistry>(*g_config_store, *g_reaper);

	/* 4. Boot health sampler — starts background 2-Hz polling thread */
	g_health_sampler = std::make_unique<smulti::HealthSampler>(*g_registry);
	g_health_sampler->start();

	/* 5. Register frontend event handler and the UI-independent lifecycle
	 * coordinator.  The timer is module-owned, not dock-owned, so deferred
	 * starts continue to resolve even if the dock is closed/unavailable. */
	obs_frontend_add_event_callback(on_frontend_event, nullptr);
	g_lifecycle_timer = std::make_unique<QTimer>();
	g_lifecycle_timer->setInterval(250);
	QObject::connect(g_lifecycle_timer.get(), &QTimer::timeout, []() {
		reconcile_output_lifecycle();
		track_state_changes();
	});
	g_lifecycle_timer->start();

	/* 6. Dock creation happens in on_frontend_event() on
	 * OBS_FRONTEND_EVENT_FINISHED_LOADING. Registering during module load
	 * runs BEFORE OBSBasic::OBSInit()'s restoreState(); a dock absent from
	 * the saved QMainWindow state is hidden by restoreState, so existing
	 * profiles would never show it. FINISHED_LOADING fires after the layout
	 * is restored, so the dock is added visible. */

	/* Catch up linked endpoints immediately, including plugin reload while
	 * OBS is already live. The timer keeps this invariant true afterwards. */
	reconcile_output_lifecycle();
	track_state_changes();

	obs_log(LOG_INFO, "StreamMulticast v%s loaded successfully", PLUGIN_VERSION);
	return true;
}

/* -----------------------------------------------------------------------
 * obs_module_unload — called by OBS on shutdown / plugin disable
 * ----------------------------------------------------------------------- */
void obs_module_unload()
{
	g_exiting.store(true);
	obs_log(LOG_INFO, "StreamMulticast unloading");

	obs_frontend_remove_event_callback(on_frontend_event, nullptr);
	if (g_lifecycle_timer) {
		g_lifecycle_timer->stop();
		g_lifecycle_timer.reset();
	}

	/* Request every output to stop, unconditionally — no is_running() gate
	 * (fix-round 2, 2026-07-07).  is_running() excludes Reconnecting, which
	 * left a window where a reconnecting controller reached
	 * EndpointRegistry::~EndpointRegistry() (and, via it, the reaper) without
	 * ever having its session detached here.  stop() is non-blocking and
	 * idempotent (see OutputController's detach-and-reaper rule) — this just
	 * kicks off a graceful RTMP stop before the registry destructor (and, via
	 * it, the ControllerReaper) does the real, potentially-blocking teardown
	 * below. */
	if (g_registry) {
		for (auto &ep : g_registry->all()) {
			auto ctrl = g_registry->controller_for(ep.id);
			if (ctrl)
				ctrl->stop();
		}
	}

	/* Stop health sampler thread */
	if (g_health_sampler) {
		g_health_sampler->stop();
		g_health_sampler.reset();
	}

	/* Save config to disk */
	if (g_config_store && g_registry) {
		g_config_store->save(g_registry->all());
	}

	/* Dock must be explicitly removed: obs_frontend_add_dock_by_id() only
	 * hands ownership to Qt on success (see obs_module_load) — if it failed,
	 * g_dock was already deleted there and is nullptr here.  If it
	 * succeeded, the dock is still owned by OBS's frontend registry until
	 * explicitly removed; removing it before destroying g_registry avoids a
	 * dangling EndpointRegistry&/HealthSampler& reference inside the dock's
	 * child widgets during the teardown below. */
	if (g_dock) /* normally already removed on OBS_FRONTEND_EVENT_EXIT */
		obs_frontend_remove_dock("avanatro_streammulticast");
	g_dock = nullptr;

	if (g_event_log)
		g_event_log->clear();

	/* Destroying the registry enqueues every remaining OutputController to
	 * the reaper (see EndpointRegistry::~EndpointRegistry) instead of
	 * blocking here inside obs_output_release().  g_reaper->shutdown() then
	 * drains that queue and block-joins the reaper's worker thread — NEVER
	 * detach: a detached thread would keep running inside this DLL's code
	 * segment after Windows unloads it, a guaranteed use-after-free. */
	g_registry.reset();

	/* Reaper destruction is the shutdown barrier. Keeping shutdown private
	 * removes the former alive-but-closed window in which a late producer
	 * could enqueue after shutdown but before object destruction. */
	g_reaper.reset();

	g_config_store.reset();
	g_event_log.reset();

	obs_log(LOG_INFO, "StreamMulticast unloaded");
}

/* -----------------------------------------------------------------------
 * Module metadata
 * ----------------------------------------------------------------------- */
const char *obs_module_description()
{
	return "StreamMulticast — free, open-source multi-RTMP output with per-output bitrate";
}

const char *obs_module_name()
{
	return "StreamMulticast by Avanatro";
}
