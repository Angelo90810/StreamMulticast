/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#pragma once

#include <QString>

namespace smulti {
namespace Theme {

/** Dark "web dashboard" stylesheet applied to the StreamMulticast dock.
 *  scale shrinks/expands every px metric (fonts, paddings, radii, margins)
 *  so the dock fits narrow and wide OBS layouts. */
QString dock_stylesheet(double scale = 1.0);

/** Matching dark stylesheet applied to the Endpoint Settings dialog. */
QString dialog_stylesheet();

} // namespace Theme
} // namespace smulti
