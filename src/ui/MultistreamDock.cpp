/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#include "MultistreamDock.hpp"
#include "OutputsTab.hpp"
#include "LogsTab.hpp"
#include "SettingsTab.hpp"
#include "Theme.hpp"

#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QSizePolicy>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <QtGui/QResizeEvent>

#include <algorithm>
#include <cmath>

namespace smulti {

MultistreamDock::MultistreamDock(EndpointRegistry &registry,
                                 HealthSampler    &sampler,
                                 EventLog         &log,
                                 const std::string &config_path,
                                 QWidget          *parent)
	: QWidget(parent)
	, m_registry(registry)
	, m_sampler(sampler)
	, m_log(log)
{
	setup_ui(config_path);
}

void MultistreamDock::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);

	/* Fluid web-like scale: 0.60 at a ~200px dock, 1.0 at 760px, slightly
	 * larger on very wide layouts. Everything (QSS px metrics, margins,
	 * card icons/buttons) follows this factor. */
	const int w = event->size().width();
	double scale;
	if (w <= 760) {
		const int clamped = std::max(200, std::min(w, 760));
		scale = 0.60 + (clamped - 200) * (0.40 / 560.0);
	} else {
		scale = 1.0 + std::min(0.15, (w - 760) / 1600.0);
	}
	apply_scale(scale);
}

void MultistreamDock::apply_scale(double scale)
{
	if (std::abs(scale - m_scale) < 0.02)
		return;
	m_scale = scale;

	setStyleSheet(Theme::dock_stylesheet(scale));
	if (m_outputs_tab)
		m_outputs_tab->set_ui_scale(scale);
	if (m_logs_tab)
		m_logs_tab->set_ui_scale(scale);
	if (m_settings_tab)
		m_settings_tab->set_ui_scale(scale);
}

void MultistreamDock::setup_ui(const std::string &config_path)
{
	setObjectName(QStringLiteral("StreamMulticastDock"));
	setAttribute(Qt::WA_StyledBackground, true);
	setStyleSheet(Theme::dock_stylesheet(1.0));
	setMinimumSize(0, 0);
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	auto *layout = new QVBoxLayout(this);
	layout->setSizeConstraint(QLayout::SetNoConstraint);
	layout->setContentsMargins(0, 6, 0, 0);
	layout->setSpacing(0);

	m_tabs = new QTabWidget(this);
	m_tabs->setDocumentMode(true);
	m_tabs->setMinimumSize(0, 0);
	m_tabs->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	m_outputs_tab = new OutputsTab(m_registry, m_sampler, m_log, m_tabs);
	m_outputs_tab->setMinimumSize(0, 0);
	m_outputs_tab->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	m_logs_tab = new LogsTab(m_log, m_tabs);
	m_logs_tab->setMinimumSize(0, 0);
	m_logs_tab->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	m_settings_tab = new SettingsTab(config_path, m_tabs);
	m_settings_tab->setMinimumSize(0, 0);
	m_settings_tab->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	m_tabs->addTab(m_outputs_tab, tr("Outputs"));
	m_tabs->addTab(m_logs_tab, tr("Logs"));
	m_tabs->addTab(m_settings_tab, tr("Settings"));
	m_tabs->setCurrentIndex(0);

	auto *help_btn = new QToolButton(m_tabs);
	help_btn->setObjectName(QStringLiteral("helpButton"));
	help_btn->setText(QStringLiteral("?"));
	help_btn->setCursor(Qt::PointingHandCursor);
	help_btn->setToolTip(tr("StreamMulticast help — opens the project README"));
	help_btn->setAccessibleName(tr("Help"));
	connect(help_btn, &QToolButton::clicked, this, []() {
		QDesktopServices::openUrl(
			QUrl(QStringLiteral("https://github.com/Angelo90810/StreamMulticast#readme")));
	});
	m_tabs->setCornerWidget(help_btn, Qt::TopRightCorner);

	layout->addWidget(m_tabs);
	setLayout(layout);
}

} // namespace smulti
