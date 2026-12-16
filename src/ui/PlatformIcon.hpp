/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#pragma once

#include <QIcon>
#include <QString>
#include <string>

namespace smulti {

/** Human-readable platform name derived from an RTMP server URL. */
QString platform_name(const std::string &server_url);

/** Crisp painted brand tile icon for the target's platform (Twitch, Kick, YouTube, ...). */
QIcon platform_icon(const std::string &server_url);

} // namespace smulti
