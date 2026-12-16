/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#pragma once

#include "../core/EventLog.hpp"

#include <QtWidgets/QWidget>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtCore/QTimer>
#include <cstdint>

class QVBoxLayout;

namespace smulti {

class LogsTab : public QWidget {
	Q_OBJECT

public:
	explicit LogsTab(EventLog &log, QWidget *parent = nullptr);

	/** Scale margins/spacings to match the dock width (fonts are QSS-scaled). */
	void set_ui_scale(double scale);

private slots:
	void on_refresh_timer();
	void on_clear();

private:
	void setup_ui();
	void append_entry(const LogEntry &entry);

	EventLog &m_log;
	QVBoxLayout *m_root_layout {nullptr};
	QPlainTextEdit *m_view {nullptr};
	QPushButton *m_clear_btn {nullptr};
	QTimer *m_timer {nullptr};
	uint64_t m_last_seq {0};
	uint64_t m_generation {0};
};

} // namespace smulti
