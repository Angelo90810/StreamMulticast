/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#pragma once

#include <QtWidgets/QWidget>
#include <string>

namespace smulti {

/**
 * SettingsTab — read-only plugin information: where the config lives and
 * what this build is. Per-target options live in Modify on each target;
 * this tab deliberately invents no global settings.
 */
class SettingsTab : public QWidget {
	Q_OBJECT

public:
	explicit SettingsTab(const std::string &config_path, QWidget *parent = nullptr);

private:
	void setup_ui(const std::string &config_path);
};

} // namespace smulti
