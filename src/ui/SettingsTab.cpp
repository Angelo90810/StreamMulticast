/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#include "SettingsTab.hpp"
#include "../plugin-support.h"

#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QFrame>
#include <QtWidgets/QSizePolicy>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>

namespace smulti {

namespace {

QWidget *make_info_card(QWidget *parent, QVBoxLayout *&body)
{
	auto *card = new QWidget(parent);
	card->setObjectName(QStringLiteral("infoCard"));
	card->setAttribute(Qt::WA_StyledBackground, true);
	card->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
	body = new QVBoxLayout(card);
	body->setContentsMargins(16, 14, 16, 14);
	body->setSpacing(8);
	return card;
}

} // namespace

SettingsTab::SettingsTab(const std::string &config_path, QWidget *parent)
	: QWidget(parent)
{
	setObjectName(QStringLiteral("pageRoot"));
	setAttribute(Qt::WA_StyledBackground, true);
	setup_ui(config_path);
}

void SettingsTab::setup_ui(const std::string &config_path)
{
	setMinimumSize(0, 0);
	setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	auto *root = new QVBoxLayout(this);
	m_root_layout = root;
	root->setContentsMargins(16, 14, 16, 14);
	root->setSpacing(12);

	auto *title_box = new QWidget(this);
	auto *title_layout = new QVBoxLayout(title_box);
	title_layout->setContentsMargins(0, 0, 0, 0);
	title_layout->setSpacing(2);
	auto *title_label = new QLabel(tr("Settings"), title_box);
	title_label->setObjectName(QStringLiteral("pageTitle"));
	auto *subtitle_label = new QLabel(tr("Plugin configuration and about"), title_box);
	subtitle_label->setObjectName(QStringLiteral("pageSubtitle"));
	title_layout->addWidget(title_label);
	title_layout->addWidget(subtitle_label);
	root->addWidget(title_box);

	auto *scroll = new QScrollArea(this);
	scroll->setObjectName(QStringLiteral("pageScroll"));
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	scroll->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);

	auto *content = new QWidget(scroll);
	content->setObjectName(QStringLiteral("pageRoot"));
	content->setAttribute(Qt::WA_StyledBackground, true);
	auto *content_layout = new QVBoxLayout(content);
	m_content_layout = content_layout;
	content_layout->setContentsMargins(0, 0, 2, 0);
	content_layout->setSpacing(12);

	/* ---- Storage ---- */
	QVBoxLayout *storage_layout = nullptr;
	QWidget *storage_card = make_info_card(content, storage_layout);
	auto *storage_title = new QLabel(tr("Configuration file"), storage_card);
	storage_title->setObjectName(QStringLiteral("sectionTitle"));
	storage_layout->addWidget(storage_title);

	auto *path_label = new QLabel(storage_card);
	path_label->setObjectName(QStringLiteral("pathLabel"));
	path_label->setWordWrap(true);
	path_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
	const QString path_text = config_path.empty()
		? tr("Unavailable")
		: QString::fromStdString(config_path);
	path_label->setText(path_text);
	storage_layout->addWidget(path_label);

	auto *storage_buttons = new QHBoxLayout();
	storage_buttons->setContentsMargins(0, 0, 0, 0);
	storage_buttons->setSpacing(8);
	auto *open_btn = new QPushButton(tr("Open config folder"), storage_card);
	open_btn->setObjectName(QStringLiteral("cardButton"));
	open_btn->setCursor(Qt::PointingHandCursor);
	open_btn->setEnabled(!config_path.empty());
	connect(open_btn, &QPushButton::clicked, this, [config_path]() {
		if (config_path.empty())
			return;
		const QString folder = QFileInfo(QString::fromStdString(config_path)).absolutePath();
		QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
	});
	storage_buttons->addWidget(open_btn);
	storage_buttons->addStretch(1);
	storage_layout->addLayout(storage_buttons);
	m_cards.append(storage_card);
	content_layout->addWidget(storage_card);

	/* ---- Per-target options ---- */
	QVBoxLayout *options_layout = nullptr;
	QWidget *options_card = make_info_card(content, options_layout);
	auto *options_title = new QLabel(tr("Per-target options"), options_card);
	options_title->setObjectName(QStringLiteral("sectionTitle"));
	options_layout->addWidget(options_title);
	auto *options_text = new QLabel(
		tr("Encoder, bitrate, canvas orientation and OBS main-stream linkage are "
		   "configured per target. Use Modify on a target to change them."),
		options_card);
	options_text->setObjectName(QStringLiteral("mutedText"));
	options_text->setWordWrap(true);
	options_layout->addWidget(options_text);
	m_cards.append(options_card);
	content_layout->addWidget(options_card);

	/* ---- About ---- */
	QVBoxLayout *about_layout = nullptr;
	QWidget *about_card = make_info_card(content, about_layout);
	auto *about_title = new QLabel(tr("StreamMulticast"), about_card);
	about_title->setObjectName(QStringLiteral("sectionTitle"));
	about_layout->addWidget(about_title);
	auto *about_desc = new QLabel(
		tr("Multi-RTMP output for OBS Studio with per-target bitrate, encoder and "
		   "orientation. Free and open source, GPLv2."),
		about_card);
	about_desc->setObjectName(QStringLiteral("mutedText"));
	about_desc->setWordWrap(true);
	about_layout->addWidget(about_desc);
	auto *version_label = new QLabel(
		tr("Version %1").arg(QString::fromUtf8(PLUGIN_VERSION)), about_card);
	version_label->setObjectName(QStringLiteral("pathLabel"));
	about_layout->addWidget(version_label);

	auto *about_buttons = new QHBoxLayout();
	about_buttons->setContentsMargins(0, 0, 0, 0);
	auto *repo_btn = new QPushButton(tr("Open GitHub repository"), about_card);
	repo_btn->setObjectName(QStringLiteral("cardButton"));
	repo_btn->setCursor(Qt::PointingHandCursor);
	connect(repo_btn, &QPushButton::clicked, this, []() {
		QDesktopServices::openUrl(
			QUrl(QStringLiteral("https://github.com/Angelo90810/StreamMulticast")));
	});
	about_buttons->addWidget(repo_btn);
	about_buttons->addStretch(1);
	about_layout->addLayout(about_buttons);
	m_cards.append(about_card);
	content_layout->addWidget(about_card);

	content_layout->addStretch(1);
	scroll->setWidget(content);
	root->addWidget(scroll, 1);
}

void SettingsTab::set_ui_scale(double scale)
{
	if (m_root_layout) {
		const int margin_h = qMax(8, qRound(16 * scale));
		const int margin_v = qMax(8, qRound(14 * scale));
		m_root_layout->setContentsMargins(margin_h, margin_v, margin_h, margin_v);
		m_root_layout->setSpacing(qMax(6, qRound(12 * scale)));
	}
	if (m_content_layout)
		m_content_layout->setSpacing(qMax(6, qRound(12 * scale)));
	for (QWidget *card : m_cards) {
		if (!card || !card->layout())
			continue;
		const int margin_h = qMax(8, qRound(16 * scale));
		const int margin_v = qMax(8, qRound(14 * scale));
		card->layout()->setContentsMargins(margin_h, margin_v, margin_h, margin_v);
		if (auto *vbox = qobject_cast<QVBoxLayout *>(card->layout()))
			vbox->setSpacing(qMax(4, qRound(8 * scale)));
	}
	updateGeometry();
}

} // namespace smulti
