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

void MultistreamDock::setup_ui(const std::string &config_path)
{
	setObjectName(QStringLiteral("StreamMulticastDock"));
	setAttribute(Qt::WA_StyledBackground, true);
	setStyleSheet(Theme::dock_stylesheet());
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
