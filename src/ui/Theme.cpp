/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#include "Theme.hpp"

#include <QRegularExpression>
#include <QtGlobal>

namespace smulti {
namespace Theme {

QString dock_stylesheet(double scale)
{
	scale = qBound(0.55, scale, 1.35);
	const QString base = QStringLiteral(R"QSS(
#StreamMulticastDock {
	background-color: #14161c;
}
QTabWidget {
	background-color: #14161c;
}
QTabWidget::pane {
	border: 0;
	background-color: #14161c;
}
QTabBar {
	background: transparent;
}
QTabBar::tab {
	background: transparent;
	color: #8b93a7;
	padding: 10px 2px 9px 2px;
	margin-right: 22px;
	border: none;
	border-bottom: 2px solid transparent;
	font-size: 13px;
	font-weight: bold;
}
QTabBar::tab:selected {
	color: #b392ff;
	border-bottom: 2px solid #8b5cf6;
}
QTabBar::tab:hover:!selected {
	color: #cdd4e3;
}
QToolButton#helpButton {
	background: #242935;
	color: #9aa3b7;
	border: 1px solid #323949;
	border-radius: 13px;
	min-width: 26px;
	max-width: 26px;
	min-height: 26px;
	max-height: 26px;
	font-size: 13px;
	font-weight: bold;
}
QToolButton#helpButton:hover {
	background: #2e3546;
	color: #e6e9ef;
}
QWidget#pageRoot {
	background-color: #14161c;
}
QLabel {
	background: transparent;
	color: #dde2ee;
}
QLabel#pageTitle {
	color: #f5f7fb;
	font-size: 22px;
	font-weight: bold;
}
QLabel#pageSubtitle {
	color: #7c8598;
	font-size: 12px;
}
QLabel#sectionTitle {
	color: #f0f3f9;
	font-size: 14px;
	font-weight: bold;
}
QLabel#mutedText {
	color: #8891a5;
	font-size: 12px;
}
QLabel#pathLabel {
	color: #a9b8ff;
	font-size: 12px;
}
QLabel#emptyLabel {
	color: #7c8598;
	font-size: 13px;
}
QPushButton#primaryButton {
	background-color: #7c4dff;
	color: #ffffff;
	border: none;
	border-radius: 8px;
	padding: 8px 16px;
	font-size: 13px;
	font-weight: bold;
}
QPushButton#primaryButton:hover {
	background-color: #8e63ff;
}
QPushButton#primaryButton:pressed {
	background-color: #6b3ff0;
}
QPushButton#primaryButton:disabled {
	background-color: #3b3358;
	color: #9d92bd;
}
QPushButton#successOutline {
	background-color: rgba(46, 204, 113, 0.07);
	color: #3ddc84;
	border: 1px solid #2ecc71;
	border-radius: 8px;
	padding: 8px 16px;
	font-size: 13px;
	font-weight: bold;
}
QPushButton#successOutline:hover {
	background-color: rgba(46, 204, 113, 0.16);
}
QPushButton#successOutline:disabled {
	color: #3d6b52;
	border-color: #274a38;
	background-color: rgba(46, 204, 113, 0.03);
}
QPushButton#dangerOutline {
	background-color: rgba(229, 72, 77, 0.07);
	color: #ff6b70;
	border: 1px solid #e5484d;
	border-radius: 8px;
	padding: 8px 16px;
	font-size: 13px;
	font-weight: bold;
}
QPushButton#dangerOutline:hover {
	background-color: rgba(229, 72, 77, 0.16);
}
QPushButton#dangerOutline:disabled {
	color: #6e3b3e;
	border-color: #4c2a2d;
	background-color: rgba(229, 72, 77, 0.03);
}
QPushButton#cardButton {
	background-color: #262b36;
	color: #e6e9ef;
	border: 1px solid #343a49;
	border-radius: 7px;
	padding: 6px 12px;
	font-size: 12px;
	font-weight: bold;
}
QPushButton#cardButton:hover {
	background-color: #303646;
	border-color: #414a5d;
}
QPushButton#cardButton:pressed {
	background-color: #222630;
}
QPushButton#cardButton:disabled {
	color: #5f6677;
	background-color: #1e222b;
	border-color: #272c37;
}
QPushButton#cardButton[action="stop"] {
	color: #ff878c;
	background-color: #2b1f24;
	border-color: #5a2e33;
}
QPushButton#cardButton[action="stop"]:hover {
	background-color: #3a252b;
}
QPushButton#ghostButton {
	background: transparent;
	color: #858da1;
	border: none;
	border-radius: 6px;
	font-size: 11px;
	padding: 2px;
}
QPushButton#ghostButton:hover {
	background-color: #262b36;
	color: #dfe4ee;
}
QPushButton#ghostButton:disabled {
	color: #3f4553;
}
QWidget#targetCard {
	background-color: #1b1e26;
	border: 1px solid #2a2f3c;
	border-radius: 12px;
}
QWidget#targetCard:hover {
	background-color: #1e222c;
	border-color: #3a4153;
}
QWidget#infoCard {
	background-color: #1b1e26;
	border: 1px solid #2a2f3c;
	border-radius: 12px;
}
QLabel#cardTitle {
	color: #f2f4f8;
	font-size: 14px;
	font-weight: bold;
}
QLabel#cardUrl {
	color: #7e8799;
	font-size: 12px;
}
QLabel#cardIcon {
	background: transparent;
}
QLabel#statusPill {
	border-radius: 12px;
	padding: 4px 11px;
	font-size: 12px;
	font-weight: bold;
}
QLabel#statusPill[state="live"] {
	background-color: rgba(46, 204, 113, 0.16);
	color: #46e088;
}
QLabel#statusPill[state="idle"] {
	background-color: #262b36;
	color: #9aa3b7;
}
QLabel#statusPill[state="starting"] {
	background-color: rgba(251, 191, 36, 0.14);
	color: #fbbf24;
}
QLabel#statusPill[state="reconnecting"] {
	background-color: rgba(251, 146, 60, 0.16);
	color: #fb923c;
}
QLabel#statusPill[state="error"] {
	background-color: rgba(248, 113, 113, 0.16);
	color: #f87171;
}
QLabel#statusPill[state="stopping"] {
	background-color: #262b36;
	color: #8b93a7;
}
QLabel#statusPill[state="disabled"] {
	background-color: #20242d;
	color: #5f6677;
}
QListWidget#targetList {
	background: transparent;
	border: none;
	outline: 0;
}
QListWidget#targetList::item {
	background: transparent;
	border: none;
}
QListWidget#targetList::item:selected {
	background: transparent;
}
QPlainTextEdit#logView {
	background-color: #101218;
	color: #c9d1e0;
	border: 1px solid #262b37;
	border-radius: 12px;
	padding: 10px;
	font-family: "Consolas";
	font-size: 12px;
	selection-background-color: #3b3358;
	selection-color: #ffffff;
}
QScrollArea#pageScroll {
	background: transparent;
	border: none;
}
QScrollArea#pageScroll > QWidget > QWidget {
	background: transparent;
}
QScrollBar:vertical {
	background: transparent;
	width: 8px;
	margin: 2px;
}
QScrollBar::handle:vertical {
	background: #343b4c;
	border-radius: 4px;
	min-height: 24px;
}
QScrollBar::handle:vertical:hover {
	background: #475068;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
	height: 0;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
	background: transparent;
}
QScrollBar:horizontal {
	background: transparent;
	height: 8px;
	margin: 2px;
}
QScrollBar::handle:horizontal {
	background: #343b4c;
	border-radius: 4px;
	min-width: 24px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
	width: 0;
}
)QSS");

	/* Scale every numeric px metric in the template. 1px borders stay 1px;
	 * font sizes keep a readable 9px floor even in a very narrow dock. */
	static const QRegularExpression px_re(QStringLiteral("(\\d+)px"));
	QString out;
	out.reserve(base.size() + 256);
	qsizetype last = 0;
	QRegularExpressionMatchIterator it = px_re.globalMatch(base);
	while (it.hasNext()) {
		const QRegularExpressionMatch match = it.next();
		const qsizetype start = match.capturedStart();
		out += base.mid(last, start - last);
		const int value = match.captured(1).toInt();
		const QString prefix = base.mid(qMax<qsizetype>(0, start - 14), start - qMax<qsizetype>(0, start - 14));
		const bool is_font = prefix.contains(QStringLiteral("font-size:"));
		int scaled;
		if (value <= 1) {
			scaled = value;
		} else if (is_font) {
			scaled = qMax(9, qRound(value * scale));
		} else {
			scaled = qMax(2, qRound(value * scale));
		}
		out += QString::number(scaled) + QStringLiteral("px");
		last = match.capturedEnd();
	}
	out += base.mid(last);

	/* Scrollbars stay a usable fixed size regardless of scale: a narrow dock
	 * still needs a clearly visible, grabbable vertical scrollbar. */
	out += QStringLiteral(R"QSS(
QScrollBar:vertical {
	background: #0f1116;
	width: 11px;
	margin: 0px;
	border-left: 1px solid #262b37;
}
QScrollBar::handle:vertical {
	background: #4c566e;
	border-radius: 4px;
	min-height: 28px;
	margin: 2px;
}
QScrollBar::handle:vertical:hover {
	background: #63708e;
}
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
	height: 0px;
	background: transparent;
}
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
	background: transparent;
}
QScrollBar:horizontal {
	background: #0f1116;
	height: 11px;
	margin: 0px;
	border-top: 1px solid #262b37;
}
QScrollBar::handle:horizontal {
	background: #4c566e;
	border-radius: 4px;
	min-width: 28px;
	margin: 2px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
	width: 0px;
	background: transparent;
}
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
	background: transparent;
}
)QSS");
	return out;
}

QString dialog_stylesheet()
{
	return QStringLiteral(R"QSS(
QDialog {
	background-color: #14161c;
}
QLabel {
	background: transparent;
	color: #d6dcea;
}
QGroupBox {
	background-color: #1b1e26;
	border: 1px solid #2a2f3c;
	border-radius: 10px;
	margin-top: 14px;
	padding-top: 6px;
	color: #f0f3f9;
	font-weight: bold;
}
QGroupBox::title {
	subcontrol-origin: margin;
	subcontrol-position: top left;
	left: 12px;
	padding: 0 4px;
	color: #b392ff;
}
QLineEdit, QComboBox, QSpinBox {
	background-color: #101218;
	color: #e6e9ef;
	border: 1px solid #2f3644;
	border-radius: 6px;
	padding: 5px 8px;
	selection-background-color: #7c4dff;
	selection-color: #ffffff;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus {
	border-color: #8b5cf6;
}
QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled {
	color: #5f6677;
	background-color: #171a21;
}
QComboBox QAbstractItemView {
	background-color: #1b1e26;
	color: #e6e9ef;
	border: 1px solid #2f3644;
	selection-background-color: #7c4dff;
	selection-color: #ffffff;
	outline: 0;
}
QCheckBox {
	color: #d6dcea;
	spacing: 8px;
}
QPushButton {
	background-color: #262b36;
	color: #e6e9ef;
	border: 1px solid #343a49;
	border-radius: 7px;
	padding: 6px 14px;
	font-size: 12px;
	font-weight: bold;
}
QPushButton:hover {
	background-color: #303646;
}
QPushButton:disabled {
	color: #5f6677;
	background-color: #1e222b;
}
QScrollArea {
	background: transparent;
	border: none;
}
QPushButton#primaryButton {
	background-color: #7c4dff;
	color: #ffffff;
	border: none;
	border-radius: 8px;
	padding: 8px 18px;
	font-size: 13px;
	font-weight: bold;
}
QPushButton#primaryButton:hover {
	background-color: #8e63ff;
}
)QSS");
}

} // namespace Theme
} // namespace smulti
