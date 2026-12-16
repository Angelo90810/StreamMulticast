/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#include "OutputsTab.hpp"
#include "EndpointDialog.hpp"
#include "PlatformIcon.hpp"

#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSizePolicy>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QStyle>
#include <QtWidgets/QFrame>
#include <QtCore/QEvent>
#include <QtCore/QMargins>
#include <QtCore/QMetaObject>
#include <QtCore/QTimer>
#include <QtGui/QFontMetrics>
#include <QtGui/QResizeEvent>

#include <algorithm>
#include <cstddef>

namespace smulti {

namespace {

void repolish(QWidget *widget)
{
	if (!widget || !widget->style())
		return;
	widget->style()->unpolish(widget);
	widget->style()->polish(widget);
	widget->update();
}

QString format_uptime(int64_t seconds)
{
	if (seconds < 0)
		seconds = 0;
	const int64_t h = seconds / 3600;
	const int64_t m = (seconds % 3600) / 60;
	const int64_t s = seconds % 60;
	if (h > 0)
		return QString::asprintf("%lld:%02lld:%02lld",
		                         static_cast<long long>(h),
		                         static_cast<long long>(m),
		                         static_cast<long long>(s));
	return QString::asprintf("%02lld:%02lld",
	                         static_cast<long long>(m),
	                         static_cast<long long>(s));
}

} // namespace

/* -----------------------------------------------------------------------
 * TargetCard
 * ----------------------------------------------------------------------- */

TargetCard::TargetCard(const Endpoint &ep, QWidget *parent)
	: QWidget(parent)
	, m_id(ep.id)
	, m_ep(ep)
{
	setObjectName(QStringLiteral("targetCard"));
	setAttribute(Qt::WA_StyledBackground, true);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	setMinimumSize(0, 0);
	setup_ui();
	update_state(ep);
	update_runtime(OutputState::Idle, {}, ManualOverride::Automatic);
}

void TargetCard::setup_ui()
{
	m_grid = new QGridLayout(this);
	m_grid->setContentsMargins(14, 12, 14, 12);
	m_grid->setHorizontalSpacing(12);
	m_grid->setVerticalSpacing(10);

	m_icon = new QLabel(this);
	m_icon->setObjectName(QStringLiteral("cardIcon"));
	m_icon->setFixedSize(46, 46);
	m_icon->setAlignment(Qt::AlignCenter);
	m_icon->setPixmap(platform_icon(m_ep.server_url).pixmap(46, 46));

	m_text_box = new QWidget(this);
	m_text_box->setMinimumWidth(0);
	m_text_box->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	auto *text_layout = new QVBoxLayout(m_text_box);
	text_layout->setContentsMargins(0, 0, 0, 0);
	text_layout->setSpacing(2);

	m_name_label = new QLabel(m_text_box);
	m_name_label->setObjectName(QStringLiteral("cardTitle"));
	m_name_label->setMinimumWidth(0);
	m_name_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	text_layout->addWidget(m_name_label);

	m_url_label = new QLabel(m_text_box);
	m_url_label->setObjectName(QStringLiteral("cardUrl"));
	m_url_label->setMinimumWidth(0);
	m_url_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	text_layout->addWidget(m_url_label);

	m_pill = new QLabel(this);
	m_pill->setObjectName(QStringLiteral("statusPill"));
	m_pill->setAlignment(Qt::AlignCenter);
	m_pill->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

	m_buttons = new QWidget(this);
	m_buttons->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	auto *btn_layout = new QHBoxLayout(m_buttons);
	btn_layout->setContentsMargins(0, 0, 0, 0);
	btn_layout->setSpacing(6);

	auto make_ghost = [this](const QString &glyph, const QString &tip) {
		auto *btn = new QPushButton(glyph, m_buttons);
		btn->setObjectName(QStringLiteral("ghostButton"));
		btn->setFixedSize(22, 22);
		btn->setAutoDefault(false);
		btn->setToolTip(tip);
		btn->setAccessibleName(tip);
		btn->setCursor(Qt::PointingHandCursor);
		return btn;
	};
	m_up_btn = make_ghost(QStringLiteral("▲"), tr("Move up"));
	m_down_btn = make_ghost(QStringLiteral("▼"), tr("Move down"));
	btn_layout->addWidget(m_up_btn);
	btn_layout->addWidget(m_down_btn);

	m_start_btn = new QPushButton(tr("Start"), m_buttons);
	m_start_btn->setObjectName(QStringLiteral("cardButton"));
	m_start_btn->setMinimumHeight(30);
	m_start_btn->setCursor(Qt::PointingHandCursor);
	btn_layout->addWidget(m_start_btn);

	m_edit_btn = new QPushButton(tr("Modify"), m_buttons);
	m_edit_btn->setObjectName(QStringLiteral("cardButton"));
	m_edit_btn->setMinimumHeight(30);
	m_edit_btn->setCursor(Qt::PointingHandCursor);
	btn_layout->addWidget(m_edit_btn);

	m_delete_btn = new QPushButton(tr("Delete"), m_buttons);
	m_delete_btn->setObjectName(QStringLiteral("cardButton"));
	m_delete_btn->setMinimumHeight(30);
	m_delete_btn->setCursor(Qt::PointingHandCursor);
	btn_layout->addWidget(m_delete_btn);

	relayout(true);

	connect(m_edit_btn, &QPushButton::clicked, this, [this]() {
		emit editRequested(m_id);
	});
	connect(m_delete_btn, &QPushButton::clicked, this, [this]() {
		emit deleteRequested(m_id);
	});
	connect(m_start_btn, &QPushButton::clicked, this, [this]() {
		if (m_stop_mode)
			emit manualStopRequested(m_id);
		else
			emit manualStartRequested(m_id);
	});
	connect(m_up_btn, &QPushButton::clicked, this, [this]() {
		emit moveRequested(m_id, -1);
	});
	connect(m_down_btn, &QPushButton::clicked, this, [this]() {
		emit moveRequested(m_id, +1);
	});
}

void TargetCard::relayout(bool wide)
{
	m_grid->removeWidget(m_icon);
	m_grid->removeWidget(m_text_box);
	m_grid->removeWidget(m_pill);
	m_grid->removeWidget(m_buttons);
	for (int col = 0; col < 4; ++col)
		m_grid->setColumnStretch(col, 0);

	m_wide = wide;
	if (wide) {
		m_grid->addWidget(m_icon, 0, 0, 2, 1, Qt::AlignVCenter);
		m_grid->addWidget(m_text_box, 0, 1, 2, 1, Qt::AlignVCenter);
		m_grid->addWidget(m_pill, 0, 2, 2, 1, Qt::AlignVCenter);
		m_grid->addWidget(m_buttons, 0, 3, 2, 1, Qt::AlignVCenter);
	} else {
		m_grid->addWidget(m_icon, 0, 0, 2, 1, Qt::AlignTop);
		m_grid->addWidget(m_text_box, 0, 1, 1, 1, Qt::AlignTop);
		m_grid->addWidget(m_pill, 0, 2, 1, 1, Qt::AlignTop | Qt::AlignRight);
		m_grid->addWidget(m_buttons, 1, 1, 1, 2, Qt::AlignRight);
	}
	m_grid->setColumnStretch(1, 1);
	m_grid->invalidate();
	updateGeometry();
}

void TargetCard::apply_responsive(int width)
{
	const int threshold = qRound(620.0 * m_scale);
	/* Small hysteresis so a scrollbar appearing/disappearing (11px width
	 * change) cannot flip the layout back and forth. */
	const bool wide = m_wide ? (width >= threshold - 12) : (width >= threshold + 12);
	if (wide != m_wide)
		relayout(wide);
	update_texts();
}

void TargetCard::set_ui_scale(double scale)
{
	m_scale = scale;
	const int margin_h = qMax(8, qRound(14 * scale));
	const int margin_v = qMax(7, qRound(12 * scale));
	m_grid->setContentsMargins(margin_h, margin_v, margin_h, margin_v);
	m_grid->setHorizontalSpacing(qMax(6, qRound(12 * scale)));
	m_grid->setVerticalSpacing(qMax(6, qRound(10 * scale)));

	const int icon_px = qMax(30, qRound(46 * scale));
	if (m_icon_px != icon_px) {
		m_icon_px = icon_px;
		m_icon->setFixedSize(icon_px, icon_px);
		m_icon->setPixmap(platform_icon(m_ep.server_url).pixmap(icon_px, icon_px));
	}

	const int ghost_px = qMax(15, qRound(22 * scale));
	m_up_btn->setFixedSize(ghost_px, ghost_px);
	m_down_btn->setFixedSize(ghost_px, ghost_px);

	const int btn_h = qMax(20, qRound(30 * scale));
	m_start_btn->setMinimumHeight(btn_h);
	m_edit_btn->setMinimumHeight(btn_h);
	m_delete_btn->setMinimumHeight(btn_h);
	if (m_buttons && m_buttons->layout())
		m_buttons->layout()->setSpacing(qMax(2, qRound(6 * scale)));

	update_texts();
	m_grid->invalidate();
	updateGeometry();
}

void TargetCard::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	update_texts();
}

void TargetCard::update_texts()
{
	const int avail = qMax(40, m_text_box->width() - 2);
	m_name_label->setText(QFontMetrics(m_name_label->font())
	                          .elidedText(m_full_name, Qt::ElideRight, avail));
	m_url_label->setText(QFontMetrics(m_url_label->font())
	                         .elidedText(m_full_url, Qt::ElideRight, avail));
}

void TargetCard::update_state(const Endpoint &ep)
{
	const bool url_changed = m_ep.server_url != ep.server_url;
	m_ep = ep;
	m_full_name = QString::fromStdString(ep.name);
	m_full_url = QString::fromStdString(ep.server_url);
	m_name_label->setToolTip(m_full_name);
	m_url_label->setToolTip(m_full_url);

	if (url_changed)
		m_icon->setPixmap(platform_icon(ep.server_url).pixmap(m_icon_px, m_icon_px));

	update_texts();
	update_runtime(m_state, m_last_error, m_manual_override);
}

void TargetCard::set_pill(const QString &state_key, const QString &text)
{
	m_pill->setText(text);
	if (m_pill->property("state").toString() != state_key) {
		m_pill->setProperty("state", state_key);
		repolish(m_pill);
	}
}

void TargetCard::refresh_tooltip()
{
	QString tip = m_health_tip;
	if (m_manual_override == ManualOverride::ForceStop && m_ep.linked_to_main) {
		if (!tip.isEmpty())
			tip += QStringLiteral("\n");
		tip += tr("Stopped manually. Automatic starting resumes on the next OBS stream cycle.");
	}
	if (!m_last_error.empty()) {
		if (!tip.isEmpty())
			tip += QStringLiteral("\n");
		tip += QString::fromStdString(m_last_error);
	}
	m_pill->setToolTip(tip);
}

void TargetCard::update_runtime(OutputState state, const std::string &last_error,
                                ManualOverride manual_override)
{
	m_state = state;
	m_last_error = last_error;
	m_manual_override = manual_override;

	QString key;
	QString text;
	if (!m_ep.enabled) {
		key = QStringLiteral("disabled");
		text = tr("Disabled");
	} else {
		switch (state) {
		case OutputState::Starting:
			key = QStringLiteral("starting");
			text = tr("● Starting");
			break;
		case OutputState::Live:
			key = QStringLiteral("live");
			text = tr("● Live");
			break;
		case OutputState::Reconnecting:
			key = QStringLiteral("reconnecting");
			text = tr("● Reconnecting");
			break;
		case OutputState::FailedHard:
			key = QStringLiteral("error");
			text = tr("● Error");
			break;
		case OutputState::Stopping:
			key = QStringLiteral("stopping");
			text = tr("● Stopping");
			break;
		case OutputState::Idle:
		default:
			key = QStringLiteral("idle");
			text = tr("○ Idle");
			break;
		}
	}
	set_pill(key, text);

	const bool session_state = state == OutputState::Starting || state == OutputState::Live ||
	                           state == OutputState::Reconnecting ||
	                           state == OutputState::Stopping;
	m_stop_mode = m_ep.enabled && session_state;
	m_start_btn->setText(m_stop_mode ? tr("Stop") : tr("Start"));
	m_start_btn->setProperty("action", m_stop_mode ? QStringLiteral("stop") : QString());
	repolish(m_start_btn);

	const bool can_start = m_ep.enabled &&
	                       (state == OutputState::Idle || state == OutputState::FailedHard);
	const bool can_stop = m_ep.enabled &&
	                      (state == OutputState::Starting || state == OutputState::Live ||
	                       state == OutputState::Reconnecting);
	m_start_btn->setEnabled(m_stop_mode ? can_stop : can_start);

	const QString help =
		m_ep.linked_to_main
			? tr("Manual commands override automatic linking until the next OBS main-stream transition.")
			: tr("Start or stop only this target, independently from OBS.");
	m_start_btn->setToolTip(help);
	m_edit_btn->setToolTip(tr("Edit this target's connection, encoding and canvas settings."));
	m_delete_btn->setToolTip(tr("Remove this target."));
	refresh_tooltip();
}

void TargetCard::update_health(const HealthSnapshot &health)
{
	if (health.state == OutputState::Live || health.actual_bitrate > 0.0) {
		m_health_tip = tr("%1 kbps · %2 dropped frames · %3 reconnect(s) · uptime %4")
		                   .arg(QString::number(health.actual_bitrate, 'f', 0))
		                   .arg(health.dropped_frames)
		                   .arg(health.reconnect_count)
		                   .arg(format_uptime(health.uptime_sec));
	} else {
		m_health_tip.clear();
	}
	refresh_tooltip();
}

void TargetCard::set_move_enabled(bool can_move_up, bool can_move_down)
{
	m_up_btn->setEnabled(can_move_up);
	m_down_btn->setEnabled(can_move_down);
}

/* -----------------------------------------------------------------------
 * OutputsTab
 * ----------------------------------------------------------------------- */

OutputsTab::OutputsTab(EndpointRegistry &registry, HealthSampler &sampler, EventLog &log,
                       QWidget *parent)
	: QWidget(parent)
	, m_registry(registry)
	, m_sampler(sampler)
	, m_log(log)
{
	setObjectName(QStringLiteral("pageRoot"));
	setAttribute(Qt::WA_StyledBackground, true);
	setup_ui();

	m_observer_token = m_registry.register_observer(
		[this](ChangeKind kind, const Endpoint &ep) {
			QMetaObject::invokeMethod(
				this,
				[this, kind, ep]() { on_registry_changed(kind, ep); },
				Qt::QueuedConnection);
		});

	m_runtime_timer = new QTimer(this);
	m_runtime_timer->setInterval(350);
	connect(m_runtime_timer, &QTimer::timeout, this, &OutputsTab::refresh_runtime_states);
	m_runtime_timer->start();
	refresh_runtime_states();
}

OutputsTab::~OutputsTab()
{
	if (m_observer_token >= 0)
		m_registry.unregister_observer(m_observer_token);
}

void OutputsTab::setup_ui()
{
	setMinimumSize(0, 0);
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	auto *root = new QVBoxLayout(this);
	m_root_layout = root;
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(0);

	/* The whole page lives inside a vertical scroll area. Small docks show
	 * a scrollbar instead of clipping the cards or the Stop all footer. */
	m_scroll = new QScrollArea(this);
	m_scroll->setObjectName(QStringLiteral("pageScroll"));
	m_scroll->setWidgetResizable(true);
	m_scroll->setFrameShape(QFrame::NoFrame);
	m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	m_scroll->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
	m_scroll->viewport()->installEventFilter(this);

	m_content = new QWidget(m_scroll);
	m_content->setObjectName(QStringLiteral("pageRoot"));
	m_content->setAttribute(Qt::WA_StyledBackground, true);
	m_content->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

	m_content_layout = new QVBoxLayout(m_content);
	m_content_layout->setContentsMargins(16, 14, 16, 14);
	m_content_layout->setSpacing(12);

	m_header_grid = new QGridLayout();
	m_header_grid->setContentsMargins(0, 0, 0, 0);
	m_header_grid->setHorizontalSpacing(10);
	m_header_grid->setVerticalSpacing(8);

	m_title_box = new QWidget(m_content);
	auto *title_layout = new QVBoxLayout(m_title_box);
	title_layout->setContentsMargins(0, 0, 0, 0);
	title_layout->setSpacing(2);
	auto *title_label = new QLabel(tr("Stream targets"), m_title_box);
	title_label->setObjectName(QStringLiteral("pageTitle"));
	auto *subtitle_label = new QLabel(tr("Manage multistream destinations"), m_title_box);
	subtitle_label->setObjectName(QStringLiteral("pageSubtitle"));
	title_layout->addWidget(title_label);
	title_layout->addWidget(subtitle_label);

	m_actions_box = new QWidget(m_content);
	auto *actions_layout = new QHBoxLayout(m_actions_box);
	actions_layout->setContentsMargins(0, 0, 0, 0);
	actions_layout->setSpacing(8);
	m_add_btn = new QPushButton(tr("+ Add target"), m_actions_box);
	m_add_btn->setObjectName(QStringLiteral("primaryButton"));
	m_add_btn->setCursor(Qt::PointingHandCursor);
	m_start_all_btn = new QPushButton(tr("Start all"), m_actions_box);
	m_start_all_btn->setObjectName(QStringLiteral("successOutline"));
	m_start_all_btn->setCursor(Qt::PointingHandCursor);
	actions_layout->addWidget(m_add_btn);
	actions_layout->addWidget(m_start_all_btn);

	m_header_grid->addWidget(m_title_box, 0, 0);
	m_header_grid->addWidget(m_actions_box, 0, 1, Qt::AlignRight | Qt::AlignVCenter);
	m_header_grid->setColumnStretch(0, 1);
	m_content_layout->addLayout(m_header_grid);

	m_persist_banner = new QLabel(m_content);
	m_persist_banner->setWordWrap(true);
	m_persist_banner->setMinimumWidth(0);
	m_persist_banner->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	m_persist_banner->setStyleSheet(
		"background: #3a2024; color: #ffb3b6; border: 1px solid #5a2e33; "
		"border-radius: 8px; padding: 8px;");
	m_persist_banner->setVisible(false);
	m_content_layout->addWidget(m_persist_banner);

	m_empty_label = new QLabel(
		tr("No stream targets yet.\nAdd a destination with “+ Add target”."), m_content);
	m_empty_label->setObjectName(QStringLiteral("emptyLabel"));
	m_empty_label->setAlignment(Qt::AlignCenter);
	m_empty_label->setWordWrap(true);
	m_empty_label->setMinimumHeight(90);
	m_empty_label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	m_content_layout->addWidget(m_empty_label);

	m_cards_box = new QWidget(m_content);
	m_cards_box->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	m_cards_layout = new QVBoxLayout(m_cards_box);
	m_cards_layout->setContentsMargins(0, 0, 0, 0);
	m_cards_layout->setSpacing(10);
	m_content_layout->addWidget(m_cards_box);

	m_content_layout->addStretch(1);

	auto *footer = new QHBoxLayout();
	footer->setContentsMargins(0, 0, 0, 0);
	footer->addStretch(1);
	m_stop_all_btn = new QPushButton(tr("Stop all"), m_content);
	m_stop_all_btn->setObjectName(QStringLiteral("dangerOutline"));
	m_stop_all_btn->setCursor(Qt::PointingHandCursor);
	footer->addWidget(m_stop_all_btn);
	m_content_layout->addLayout(footer);

	m_scroll->setWidget(m_content);
	root->addWidget(m_scroll);

	connect(m_add_btn, &QPushButton::clicked, this, &OutputsTab::on_add_endpoint);
	connect(m_start_all_btn, &QPushButton::clicked, this, &OutputsTab::on_start_all);
	connect(m_stop_all_btn, &QPushButton::clicked, this, &OutputsTab::on_stop_all);

	rebuild_list();
}

void OutputsTab::layout_header(int width)
{
	const bool compact = width < qRound(540.0 * m_scale);
	if (compact == m_header_compact)
		return;
	m_header_compact = compact;

	m_header_grid->removeWidget(m_title_box);
	m_header_grid->removeWidget(m_actions_box);
	m_header_grid->setColumnStretch(0, 0);
	m_header_grid->setColumnStretch(1, 0);

	m_header_grid->addWidget(m_title_box, 0, 0);
	if (compact) {
		m_header_grid->addWidget(m_actions_box, 1, 0, Qt::AlignLeft);
	} else {
		m_header_grid->addWidget(m_actions_box, 0, 1,
		                         Qt::AlignRight | Qt::AlignVCenter);
	}
	m_header_grid->setColumnStretch(0, 1);
	m_header_grid->invalidate();
	updateGeometry();
}

static int OutputsTab_viewport_width(QScrollArea *scroll, int fallback)
{
	if (!scroll)
		return fallback;
	const int w = scroll->viewport()->width();
	return w > 0 ? w : fallback;
}

void OutputsTab::set_ui_scale(double scale)
{
	m_scale = scale;
	if (m_content_layout) {
		const int margin_h = qMax(8, qRound(16 * scale));
		const int margin_v = qMax(8, qRound(14 * scale));
		m_content_layout->setContentsMargins(margin_h, margin_v, margin_h, margin_v);
		m_content_layout->setSpacing(qMax(6, qRound(12 * scale)));
	}
	if (m_header_grid) {
		m_header_grid->setHorizontalSpacing(qMax(6, qRound(10 * scale)));
		m_header_grid->setVerticalSpacing(qMax(6, qRound(8 * scale)));
	}
	if (m_actions_box && m_actions_box->layout())
		m_actions_box->layout()->setSpacing(qMax(4, qRound(8 * scale)));
	if (m_cards_layout)
		m_cards_layout->setSpacing(qMax(6, qRound(10 * scale)));
	if (m_empty_label)
		m_empty_label->setMinimumHeight(qMax(60, qRound(90 * scale)));

	/* Fonts/paddings already updated by Theme::dock_stylesheet(); refresh the
	 * reflow thresholds and every card's internal metrics. */
	layout_header(OutputsTab_viewport_width(m_scroll, width()));
	update_cards_geometry();
}

void OutputsTab::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	layout_header(OutputsTab_viewport_width(m_scroll, event->size().width()));
	update_cards_geometry();
}

bool OutputsTab::eventFilter(QObject *watched, QEvent *event)
{
	if (m_scroll && watched == m_scroll->viewport() && event->type() == QEvent::Resize) {
		layout_header(m_scroll->viewport()->width());
		update_cards_geometry();
	}
	return QWidget::eventFilter(watched, event);
}

void OutputsTab::update_cards_geometry()
{
	int margins = 0;
	if (m_content_layout) {
		const QMargins m = m_content_layout->contentsMargins();
		margins = m.left() + m.right();
	}
	const int viewport_width = OutputsTab_viewport_width(m_scroll, width());
	const int avail = qMax(120, viewport_width - margins);
	for (TargetCard *card : m_cards) {
		card->set_ui_scale(m_scale);
		card->apply_responsive(avail);
	}
	if (m_cards_layout) {
		m_cards_layout->invalidate();
		m_cards_layout->activate();
	}
	if (m_cards_box)
		m_cards_box->updateGeometry();
	if (m_content_layout) {
		m_content_layout->invalidate();
		m_content_layout->activate();
	}
	if (m_content)
		m_content->updateGeometry();
}

void OutputsTab::rebuild_list()
{
	for (TargetCard *card : m_cards) {
		m_cards_layout->removeWidget(card);
		delete card;
	}
	m_cards.clear();

	const auto endpoints = m_registry.all();
	const bool empty = endpoints.empty();
	m_empty_label->setVisible(empty);
	m_cards_box->setVisible(!empty);
	m_stop_all_btn->setVisible(!empty);

	const int last_index = static_cast<int>(endpoints.size()) - 1;
	int index = 0;
	for (const auto &ep : endpoints) {
		auto *card = new TargetCard(ep, m_cards_box);
		card->set_ui_scale(m_scale);
		card->set_move_enabled(index > 0, index < last_index);
		++index;
		m_cards_layout->addWidget(card);
		m_cards.append(card);

		connect(card, &TargetCard::editRequested, this, &OutputsTab::on_edit_endpoint);
		connect(card, &TargetCard::deleteRequested, this, &OutputsTab::on_delete_endpoint);
		connect(card, &TargetCard::manualStartRequested,
		        this, &OutputsTab::on_manual_start);
		connect(card, &TargetCard::manualStopRequested,
		        this, &OutputsTab::on_manual_stop);
		connect(card, &TargetCard::moveRequested,
		        this, &OutputsTab::on_move_endpoint);
	}
	update_cards_geometry();
	refresh_runtime_states();
}

void OutputsTab::on_add_endpoint()
{
	Endpoint new_ep = Endpoint::make_default("New Target");
	EndpointDialog dlg(new_ep, m_registry, this);
	if (dlg.exec() != QDialog::Accepted)
		return;

	const Endpoint result = dlg.result_endpoint();
	m_registry.add(result);
	m_log.push(LogLevel::Info, result.name, "Target added");
}

void OutputsTab::on_edit_endpoint(const std::string &id)
{
	auto ep = m_registry.find(id);
	if (!ep)
		return;

	EndpointDialog dlg(*ep, m_registry, this);
	if (dlg.exec() != QDialog::Accepted)
		return;

	const Endpoint updated = dlg.result_endpoint();
	m_registry.update(updated);
	m_log.push(LogLevel::Info, updated.name, "Target updated");
}

void OutputsTab::on_delete_endpoint(const std::string &id)
{
	auto ep = m_registry.find(id);
	if (!ep)
		return;

	auto reply = QMessageBox::question(
		this,
		tr("Remove Target"),
		tr("Remove target \"%1\"?").arg(QString::fromStdString(ep->name)),
		QMessageBox::Yes | QMessageBox::No);
	if (reply != QMessageBox::Yes)
		return;

	const std::string name = ep->name;
	m_registry.remove(id);
	m_log.push(LogLevel::Warning, name, "Target removed");
}

void OutputsTab::on_manual_start(const std::string &id)
{
	auto ep = m_registry.find(id);
	if (!ep || !ep->enabled)
		return;

	auto ctrl = m_registry.controller_for(id);
	if (!ctrl || ctrl->state() == OutputState::Stopping)
		return;

	/* A linked endpoint is allowed to start even while the main OBS output
	 * is off. The runtime override prevents the coordinator from stopping
	 * it on its next 250 ms tick. */
	if (ep->linked_to_main)
		ctrl->set_manual_override(ManualOverride::ForceStart);
	ctrl->request_start_when_ready();
	m_log.push(LogLevel::Info, ep->name, "Start requested");

	refresh_runtime_states();
}

void OutputsTab::on_manual_stop(const std::string &id)
{
	auto ep = m_registry.find(id);
	if (!ep || !ep->enabled)
		return;

	auto ctrl = m_registry.controller_for(id);
	if (!ctrl)
		return;

	/* Set the override BEFORE stop() so the module coordinator never
	 * interprets the transient Idle/Stopping state as an auto-start cue. */
	if (ep->linked_to_main)
		ctrl->set_manual_override(ManualOverride::ForceStop);
	ctrl->cancel_start_request();
	ctrl->stop();
	m_log.push(LogLevel::Info, ep->name, "Stop requested");

	refresh_runtime_states();
}

void OutputsTab::on_start_all()
{
	size_t enabled = 0;
	for (const auto &ep : m_registry.all()) {
		if (ep.enabled)
			++enabled;
	}
	m_registry.start_all();
	m_log.push(LogLevel::Info, "Targets",
	           QStringLiteral("Start all requested (%1 target(s))")
	               .arg(static_cast<int>(enabled))
	               .toStdString());
	refresh_runtime_states();
}

void OutputsTab::on_stop_all()
{
	m_registry.stop_all();
	m_log.push(LogLevel::Info, "Targets", "Stop all requested");
	refresh_runtime_states();
}

void OutputsTab::on_move_endpoint(const std::string &id, int delta)
{
	const auto endpoints = m_registry.all(); /* sorted by sort_order */
	std::vector<std::string> ids;
	ids.reserve(endpoints.size());
	for (const auto &ep : endpoints)
		ids.push_back(ep.id);

	const auto it = std::find(ids.begin(), ids.end(), id);
	if (it == ids.end())
		return;
	const auto from = static_cast<std::ptrdiff_t>(it - ids.begin());
	const auto to = from + delta;
	if (to < 0 || to >= static_cast<std::ptrdiff_t>(ids.size()))
		return;

	std::swap(ids[static_cast<size_t>(from)], ids[static_cast<size_t>(to)]);
	m_registry.reorder(ids);

	/* Deferred: this slot runs inside the clicked() emission of a button
	 * owned by one of the cards rebuild_list() is about to delete. */
	QTimer::singleShot(0, this, [this]() { rebuild_list(); });
}

void OutputsTab::refresh_runtime_states()
{
	switch (m_registry.persistence_status()) {
	case PersistenceStatus::ReadOnlyNewerSchema:
		m_persist_banner->setText(
			tr("Settings are read-only: config.json was written by a newer version of "
			   "StreamMulticast. Changes made here will NOT be saved. Update the plugin "
			   "to edit targets."));
		m_persist_banner->setVisible(true);
		break;
	case PersistenceStatus::WriteFailed:
		m_persist_banner->setText(
			tr("The last change could not be saved to disk. Check the OBS log for "
			   "details; your targets keep working for this session."));
		m_persist_banner->setVisible(true);
		break;
	case PersistenceStatus::Ok:
	default:
		m_persist_banner->setVisible(false);
		break;
	}

	bool any_enabled = false;
	const auto endpoints = m_registry.all();
	for (const auto &ep : endpoints) {
		if (ep.enabled) {
			any_enabled = true;
			break;
		}
	}
	m_start_all_btn->setEnabled(any_enabled);
	m_stop_all_btn->setEnabled(any_enabled);

	for (TargetCard *card : m_cards) {
		auto ctrl = m_registry.controller_for(card->endpoint_id());
		if (ctrl)
			card->update_runtime(ctrl->state(), ctrl->last_error(),
			                     ctrl->manual_override());
		else
			card->update_runtime(OutputState::Idle, {}, ManualOverride::Automatic);
		card->update_health(m_sampler.snapshot_for(card->endpoint_id()));
	}
}

void OutputsTab::on_registry_changed(ChangeKind kind, const Endpoint &ep)
{
	if (kind == ChangeKind::Added || kind == ChangeKind::Removed) {
		rebuild_list();
		return;
	}

	for (TargetCard *card : m_cards) {
		if (card->endpoint_id() == ep.id) {
			card->update_state(ep);
			break;
		}
	}
	refresh_runtime_states();
}

} // namespace smulti
