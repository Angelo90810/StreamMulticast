/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#include "LogsTab.hpp"

#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSizePolicy>
#include <QtWidgets/QFrame>
#include <QtWidgets/QScrollBar>
#include <QtCore/QDateTime>

#include <vector>

namespace smulti {

namespace {

QString color_for_level(LogLevel level)
{
	switch (level) {
	case LogLevel::Success:
		return QStringLiteral("#4ade80");
	case LogLevel::Warning:
		return QStringLiteral("#fbbf24");
	case LogLevel::Error:
		return QStringLiteral("#f87171");
	case LogLevel::Info:
	default:
		return QStringLiteral("#9aa4b8");
	}
}

} // namespace

LogsTab::LogsTab(EventLog &log, QWidget *parent)
	: QWidget(parent)
	, m_log(log)
{
	setObjectName(QStringLiteral("pageRoot"));
	setAttribute(Qt::WA_StyledBackground, true);
	setup_ui();

	m_generation = m_log.generation();

	m_timer = new QTimer(this);
	m_timer->setInterval(400);
	connect(m_timer, &QTimer::timeout, this, &LogsTab::on_refresh_timer);
	m_timer->start();
	on_refresh_timer();
}

void LogsTab::setup_ui()
{
	setMinimumSize(0, 0);
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	auto *root = new QVBoxLayout(this);
	m_root_layout = root;
	root->setContentsMargins(16, 14, 16, 14);
	root->setSpacing(12);

	auto *header = new QHBoxLayout();
	header->setContentsMargins(0, 0, 0, 0);
	header->setSpacing(10);

	auto *title_box = new QWidget(this);
	auto *title_layout = new QVBoxLayout(title_box);
	title_layout->setContentsMargins(0, 0, 0, 0);
	title_layout->setSpacing(2);
	auto *title_label = new QLabel(tr("Activity log"), title_box);
	title_label->setObjectName(QStringLiteral("pageTitle"));
	auto *subtitle_label = new QLabel(tr("Plugin events across all targets"), title_box);
	subtitle_label->setObjectName(QStringLiteral("pageSubtitle"));
	title_layout->addWidget(title_label);
	title_layout->addWidget(subtitle_label);
	header->addWidget(title_box, 1);

	m_clear_btn = new QPushButton(tr("Clear"), this);
	m_clear_btn->setObjectName(QStringLiteral("cardButton"));
	m_clear_btn->setCursor(Qt::PointingHandCursor);
	header->addWidget(m_clear_btn, 0, Qt::AlignRight | Qt::AlignVCenter);
	root->addLayout(header);

	m_view = new QPlainTextEdit(this);
	m_view->setObjectName(QStringLiteral("logView"));
	m_view->setReadOnly(true);
	m_view->setFrameShape(QFrame::NoFrame);
	m_view->setLineWrapMode(QPlainTextEdit::NoWrap);
	m_view->setMaximumBlockCount(1000);
	m_view->setPlaceholderText(
		tr("No events yet — start or modify a target to see activity here."));
	m_view->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
	root->addWidget(m_view, 1);

	connect(m_clear_btn, &QPushButton::clicked, this, &LogsTab::on_clear);
}

void LogsTab::set_ui_scale(double scale)
{
	if (!m_root_layout)
		return;
	const int margin_h = qMax(8, qRound(16 * scale));
	const int margin_v = qMax(8, qRound(14 * scale));
	m_root_layout->setContentsMargins(margin_h, margin_v, margin_h, margin_v);
	m_root_layout->setSpacing(qMax(6, qRound(12 * scale)));
	updateGeometry();
}

void LogsTab::append_entry(const LogEntry &entry)
{
	const QString ts = QDateTime::fromMSecsSinceEpoch(entry.epoch_ms).toString("HH:mm:ss");
	const QString source = QString::fromStdString(entry.source).toHtmlEscaped();
	const QString message = QString::fromStdString(entry.message).toHtmlEscaped();
	const QString color = color_for_level(entry.level);

	const QString html = QStringLiteral(
		"<span style=\"color:#5f6878\">[%1]</span> "
		"<span style=\"color:#e6e9ef;font-weight:600\">%2</span> "
		"<span style=\"color:%3\">%4</span>")
		.arg(ts, source, color, message);
	m_view->appendHtml(html);
}

void LogsTab::on_refresh_timer()
{
	const uint64_t generation = m_log.generation();
	if (generation != m_generation) {
		m_generation = generation;
		m_last_seq = 0;
		m_view->clear();
	}

	const std::vector<LogEntry> entries = m_log.since(m_last_seq);
	if (entries.empty())
		return;

	QScrollBar *sb = m_view->verticalScrollBar();
	const bool follow_tail = sb->value() >= sb->maximum() - 4;
	for (const auto &entry : entries) {
		append_entry(entry);
		m_last_seq = entry.seq;
	}
	if (follow_tail)
		sb->setValue(sb->maximum());
}

void LogsTab::on_clear()
{
	m_log.clear();
	m_generation = m_log.generation();
	m_last_seq = 0;
	m_view->clear();
}

} // namespace smulti
