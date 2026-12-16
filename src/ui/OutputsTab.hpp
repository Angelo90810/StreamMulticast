/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#pragma once

#include "../core/EndpointRegistry.hpp"
#include "../core/EventLog.hpp"
#include "../pipeline/HealthSampler.hpp"
#include "../pipeline/OutputController.hpp"

#include <QtWidgets/QWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtCore/QList>
#include <QtCore/QTimer>

#include <string>
#include <vector>

class QEvent;
class QGridLayout;
class QResizeEvent;
class QScrollArea;
class QVBoxLayout;

namespace smulti {

/**
 * TargetCard — one destination card styled like a web dashboard row.
 *
 * Wide layout: icon | name+url | status pill | actions on a single row.
 * Compact layout (narrow OBS dock): icon + name/url + pill on top, actions
 * below right-aligned. OutputsTab drives apply_responsive() and scale; the
 * card is a normal layout child (no fixed list item height), so it is never
 * vertically clipped.
 */
class TargetCard : public QWidget {
	Q_OBJECT

public:
	explicit TargetCard(const Endpoint &ep, QWidget *parent = nullptr);

	void update_state(const Endpoint &ep);
	void update_runtime(OutputState state, const std::string &last_error,
	                    ManualOverride manual_override);
	void update_health(const HealthSnapshot &health);
	void set_move_enabled(bool can_move_up, bool can_move_down);
	void apply_responsive(int width);
	void set_ui_scale(double scale);
	const std::string &endpoint_id() const { return m_id; }

signals:
	void editRequested(const std::string &id);
	void deleteRequested(const std::string &id);
	void manualStartRequested(const std::string &id);
	void manualStopRequested(const std::string &id);
	void moveRequested(const std::string &id, int delta);

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	void setup_ui();
	void relayout(bool wide);
	void update_texts();
	void set_pill(const QString &state_key, const QString &text);
	void refresh_tooltip();

	std::string m_id;
	Endpoint m_ep;
	bool m_wide {true};
	bool m_stop_mode {false};
	double m_scale {1.0};
	int m_icon_px {46};
	OutputState m_state {OutputState::Idle};
	ManualOverride m_manual_override {ManualOverride::Automatic};
	std::string m_last_error;
	QString m_full_name;
	QString m_full_url;
	QString m_health_tip;

	QGridLayout *m_grid {nullptr};
	QLabel *m_icon {nullptr};
	QWidget *m_text_box {nullptr};
	QLabel *m_name_label {nullptr};
	QLabel *m_url_label {nullptr};
	QLabel *m_pill {nullptr};
	QWidget *m_buttons {nullptr};
	QPushButton *m_up_btn {nullptr};
	QPushButton *m_down_btn {nullptr};
	QPushButton *m_start_btn {nullptr};
	QPushButton *m_delete_btn {nullptr};
	QPushButton *m_edit_btn {nullptr};
};

/**
 * OutputsTab — "Outputs" tab: a single vertically scrollable page containing
 * the header, target cards and bulk actions. Everything scrolls together,
 * so small dock/window sizes never hide cards or the Stop all footer.
 */
class OutputsTab : public QWidget {
	Q_OBJECT

public:
	OutputsTab(EndpointRegistry &registry, HealthSampler &sampler, EventLog &log,
	           QWidget *parent = nullptr);
	~OutputsTab() override;

	/** Scale margins/spacings and card internals to match the dock width. */
	void set_ui_scale(double scale);

protected:
	void resizeEvent(QResizeEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
	void on_add_endpoint();
	void on_edit_endpoint(const std::string &id);
	void on_delete_endpoint(const std::string &id);
	void on_manual_start(const std::string &id);
	void on_manual_stop(const std::string &id);
	void on_start_all();
	void on_stop_all();
	void on_move_endpoint(const std::string &id, int delta);
	void refresh_runtime_states();

private:
	void setup_ui();
	void rebuild_list();
	void layout_header(int width);
	void update_cards_geometry();
	void on_registry_changed(ChangeKind kind, const Endpoint &ep);

	EndpointRegistry &m_registry;
	HealthSampler    &m_sampler;
	EventLog         &m_log;

	QVBoxLayout *m_root_layout {nullptr};
	QScrollArea *m_scroll {nullptr};
	QWidget *m_content {nullptr};
	QVBoxLayout *m_content_layout {nullptr};
	QGridLayout *m_header_grid {nullptr};
	QWidget *m_title_box {nullptr};
	QWidget *m_actions_box {nullptr};
	QPushButton *m_add_btn {nullptr};
	QPushButton *m_start_all_btn {nullptr};
	QPushButton *m_stop_all_btn {nullptr};
	QLabel *m_persist_banner {nullptr};
	QLabel *m_empty_label {nullptr};
	QWidget *m_cards_box {nullptr};
	QVBoxLayout *m_cards_layout {nullptr};
	QList<TargetCard *> m_cards;
	QTimer *m_runtime_timer {nullptr};
	bool m_header_compact {false};
	double m_scale {1.0};

	int m_observer_token = -1;
};

} // namespace smulti
