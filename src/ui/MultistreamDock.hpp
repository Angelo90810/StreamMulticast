/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QTabWidget>
#include <string>

class QResizeEvent;

namespace smulti {

class EndpointRegistry;
class HealthSampler;
class EventLog;
class OutputsTab;
class LogsTab;
class SettingsTab;

/**
 * MultistreamDock — top-level Qt widget registered as an OBS dock.
 *
 * Styled as a self-contained dark dashboard (Qt Style Sheets in Theme.cpp)
 * with three tabs:
 *   Outputs  — target cards, "+ Add target", "Start all", "Stop all"
 *   Logs     — activity console fed by EventLog
 *   Settings — config file location and plugin info
 *
 * Registered via obs_frontend_add_dock_by_id("avanatro_streammulticast", ...).
 * Ownership rule unchanged: on success Qt owns the dock and plugin-main
 * unregisters it via obs_frontend_remove_dock(); on failure the caller
 * still owns and deletes it.
 */
class MultistreamDock : public QWidget {
	Q_OBJECT

public:
	explicit MultistreamDock(EndpointRegistry &registry,
	                         HealthSampler    &sampler,
	                         EventLog         &log,
	                         const std::string &config_path,
	                         QWidget          *parent = nullptr);
	~MultistreamDock() override = default;

	QSize minimumSizeHint() const override { return QSize(0, 0); }
	QSize sizeHint() const override { return QSize(420, 340); }

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	void setup_ui(const std::string &config_path);
	void apply_scale(double scale);

	EndpointRegistry &m_registry;
	HealthSampler    &m_sampler;
	EventLog         &m_log;
	double            m_scale {0.0};

	QTabWidget  *m_tabs         {nullptr};
	OutputsTab  *m_outputs_tab  {nullptr};
	LogsTab     *m_logs_tab     {nullptr};
	SettingsTab *m_settings_tab {nullptr};
};

} // namespace smulti
