/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#include "PlatformIcon.hpp"

#include <QPen>
#include <QColor>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace smulti {

namespace {

enum class Platform {
	Custom,
	Twitch,
	Kick,
	YouTube,
	Facebook,
	TikTok,
	Instagram,
	Trovo,
};

Platform detect_platform(const std::string &server_url)
{
	const QString url = QString::fromStdString(server_url).toLower();
	if (url.contains(QStringLiteral("twitch")))
		return Platform::Twitch;
	if (url.contains(QStringLiteral("kick")))
		return Platform::Kick;
	if (url.contains(QStringLiteral("youtube")) || url.contains(QStringLiteral("ytimg")))
		return Platform::YouTube;
	if (url.contains(QStringLiteral("facebook")) || url.contains(QStringLiteral("fbcdn")))
		return Platform::Facebook;
	if (url.contains(QStringLiteral("tiktok")) || url.contains(QStringLiteral("musical.ly")))
		return Platform::TikTok;
	if (url.contains(QStringLiteral("instagram")))
		return Platform::Instagram;
	if (url.contains(QStringLiteral("trovo")))
		return Platform::Trovo;
	return Platform::Custom;
}

void draw_letter(QPainter &p, const QRectF &box, const QString &letter, const QColor &color,
                 qreal pixel_size, const QPointF &offset = QPointF(0.0, 0.0))
{
	QFont font(QStringLiteral("Segoe UI"));
	font.setBold(true);
	font.setPixelSize(qMax(6, static_cast<int>(pixel_size)));
	p.setFont(font);
	p.setPen(color);
	const QRectF target = box.translated(offset);
	p.drawText(target, Qt::AlignCenter, letter);
}

void draw_twitch(QPainter &p, const QRectF &box)
{
	const QRectF b = box;
	auto X = [&](qreal f) { return b.left() + b.width() * f; };
	auto Y = [&](qreal f) { return b.top() + b.height() * f; };

	QPainterPath bubble;
	bubble.moveTo(X(0.02), Y(0.02));
	bubble.lineTo(X(0.92), Y(0.02));
	bubble.lineTo(X(1.02), Y(0.14));
	bubble.lineTo(X(1.02), Y(0.68));
	bubble.lineTo(X(0.76), Y(0.96));
	bubble.lineTo(X(0.56), Y(0.96));
	bubble.lineTo(X(0.48), Y(1.06));
	bubble.lineTo(X(0.34), Y(1.06));
	bubble.lineTo(X(0.34), Y(0.96));
	bubble.lineTo(X(0.02), Y(0.96));
	bubble.closeSubpath();
	p.fillPath(bubble, QColor(0xff, 0xff, 0xff));

	// Slits cut out in the tile colour read as the Twitch glitch mark.
	const QColor cut = QColor(0x91, 0x46, 0xff);
	p.fillRect(QRectF(X(0.36), Y(0.26), X(0.47) - X(0.36), Y(0.66) - Y(0.26)), cut);
	p.fillRect(QRectF(X(0.60), Y(0.26), X(0.71) - X(0.60), Y(0.66) - Y(0.26)), cut);
}

void draw_youtube(QPainter &p, const QRectF &box)
{
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0xff, 0xff, 0xff));
	QPainterPath play;
	play.moveTo(box.left() + box.width() * 0.38, box.top() + box.height() * 0.24);
	play.lineTo(box.left() + box.width() * 0.38, box.top() + box.height() * 0.76);
	play.lineTo(box.left() + box.width() * 0.76, box.top() + box.height() * 0.50);
	play.closeSubpath();
	p.drawPath(play);
}

void draw_instagram(QPainter &p, const QRectF &box)
{
	const QColor white(0xff, 0xff, 0xff);
	const qreal stroke = qMax(1.5, box.width() * 0.09);
	QPen pen(white, stroke, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
	p.setPen(pen);
	p.setBrush(Qt::NoBrush);
	const qreal inset = stroke * 0.9;
	p.drawRoundedRect(box.adjusted(inset, inset, -inset, -inset),
	                   box.width() * 0.22, box.width() * 0.22);
	const QPointF center = box.center();
	const qreal lens = box.width() * 0.16;
	p.drawEllipse(center, lens, lens);
	p.setPen(Qt::NoPen);
	p.setBrush(white);
	const qreal dot = box.width() * 0.055;
	p.drawEllipse(QPointF(box.left() + box.width() * 0.76, box.top() + box.height() * 0.24), dot, dot);
}

void draw_tiktok(QPainter &p, const QRectF &box)
{
	const QColor white(0xff, 0xff, 0xff);
	const qreal note_cx = box.left() + box.width() * 0.36;
	const qreal note_cy = box.top() + box.height() * 0.68;
	const qreal head_r = box.width() * 0.13;
	p.setPen(Qt::NoPen);
	p.setBrush(white);
	p.drawEllipse(QPointF(note_cx, note_cy), head_r, head_r);
	p.fillRect(QRectF(note_cx + head_r * 0.65, box.top() + box.height() * 0.14,
	                  box.width() * 0.085, box.height() * 0.54), white);
	QPainterPath flag;
	flag.moveTo(note_cx + head_r * 0.65 + box.width() * 0.085, box.top() + box.height() * 0.14);
	flag.quadTo(box.left() + box.width() * 0.78, box.top() + box.height() * 0.20,
	            box.left() + box.width() * 0.78, box.top() + box.height() * 0.38);
	flag.quadTo(box.left() + box.width() * 0.62, box.top() + box.height() * 0.30,
	            note_cx + head_r * 0.65 + box.width() * 0.085, box.top() + box.height() * 0.34);
	flag.closeSubpath();
	p.drawPath(flag);
}

void draw_generic(QPainter &p, const QRectF &box)
{
	const QColor white(0xff, 0xff, 0xff);
	const QPointF c = box.center();
	const qreal ring = box.width() * 0.30;
	const qreal stroke = qMax(1.5, box.width() * 0.085);
	p.setPen(QPen(white, stroke));
	p.setBrush(Qt::NoBrush);
	p.drawEllipse(c, ring, ring);
	p.setPen(Qt::NoPen);
	p.setBrush(white);
	p.drawEllipse(c, box.width() * 0.10, box.width() * 0.10);
}

void paint_tile(QPainter &p, Platform platform, const QRectF &tile, qreal size)
{
	// Default glyph box: centred 62% of the tile.
	const qreal g = size * 0.62;
	const QRectF glyph(tile.left() + (size - g) / 2.0, tile.top() + (size - g) / 2.0, g, g);

	switch (platform) {
	case Platform::Twitch: {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0x91, 0x46, 0xff));
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_twitch(p, glyph.adjusted(0, -size * 0.02, 0, size * 0.02));
		break;
	}
	case Platform::Kick: {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0x0c, 0x0f, 0x12));
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_letter(p, glyph, QStringLiteral("K"), QColor(0x53, 0xfc, 0x18), size * 0.62);
		break;
	}
	case Platform::YouTube: {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0xff, 0x00, 0x00));
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_youtube(p, glyph);
		break;
	}
	case Platform::Facebook: {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0x18, 0x77, 0xf2));
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_letter(p, glyph, QStringLiteral("f"), QColor(0xff, 0xff, 0xff),
		            size * 0.72, QPointF(size * 0.02, size * 0.05));
		break;
	}
	case Platform::TikTok: {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0x10, 0x11, 0x16));
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_tiktok(p, glyph);
		break;
	}
	case Platform::Instagram: {
		QLinearGradient grad(tile.topLeft(), tile.bottomRight());
		grad.setColorAt(0.0, QColor(0xfd, 0xd4, 0x6c));
		grad.setColorAt(0.45, QColor(0xd6, 0x29, 0x76));
		grad.setColorAt(1.0, QColor(0x96, 0x2f, 0xbf));
		p.setPen(Qt::NoPen);
		p.setBrush(grad);
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_instagram(p, glyph);
		break;
	}
	case Platform::Trovo: {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0x19, 0xd1, 0x6f));
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_letter(p, glyph, QStringLiteral("T"), QColor(0xff, 0xff, 0xff), size * 0.60);
		break;
	}
	case Platform::Custom:
	default: {
		p.setPen(Qt::NoPen);
		p.setBrush(QColor(0x2a, 0x32, 0x45));
		p.drawRoundedRect(tile, size * 0.24, size * 0.24);
		draw_generic(p, glyph);
		break;
	}
	}
}

QPixmap render_icon(Platform platform, int size)
{
	const qreal dpr = 2.0;
	QPixmap pm(static_cast<int>(size * dpr), static_cast<int>(size * dpr));
	pm.fill(Qt::transparent);
	pm.setDevicePixelRatio(dpr);

	QPainter p(&pm);
	p.setRenderHint(QPainter::Antialiasing, true);
	p.setRenderHint(QPainter::TextAntialiasing, true);
	paint_tile(p, platform, QRectF(0.0, 0.0, size, size), size);
	return pm;
}

} // namespace

QString platform_name(const std::string &server_url)
{
	switch (detect_platform(server_url)) {
	case Platform::Twitch:    return QStringLiteral("Twitch");
	case Platform::Kick:      return QStringLiteral("Kick");
	case Platform::YouTube:   return QStringLiteral("YouTube");
	case Platform::Facebook:  return QStringLiteral("Facebook");
	case Platform::TikTok:    return QStringLiteral("TikTok");
	case Platform::Instagram: return QStringLiteral("Instagram");
	case Platform::Trovo:     return QStringLiteral("Trovo");
	case Platform::Custom:
	default:                  return QStringLiteral("Custom RTMP");
	}
}

QIcon platform_icon(const std::string &server_url)
{
	const Platform platform = detect_platform(server_url);
	QIcon icon;
	for (int size : {24, 40, 56}) {
		icon.addPixmap(render_icon(platform, size));
	}
	return icon;
}

} // namespace smulti
