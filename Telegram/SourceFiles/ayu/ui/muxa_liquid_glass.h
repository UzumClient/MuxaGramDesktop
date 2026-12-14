// This is the source code of MuxaGram Desktop (iOS 27 Liquid Glass Edition),
// based on AyuGram Desktop and Telegram Desktop.
#pragma once

#include "ui/effects/animations.h"
#include "ui/rp_widget.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"

namespace style {
struct Toggle;
struct SettingsButton;
} // namespace style

namespace MuxaGlass {

enum class SurfaceStyle {
	Regular,
	Clear,
	Tinted,
	SubtleBar,
};

struct SurfaceParams {
	SurfaceStyle style = SurfaceStyle::Regular;
	qreal radius = 18.;
	QColor tintColor;
	QColor baseColor;
	bool dark = true;
	bool drawShadow = true;
	bool topRimOnly = false;
	bool bottomRimOnly = false;
	qreal opacityScale = 1.;
};

struct SwitchPaintParams {
	QRectF rect;
	qreal progress = 0.;
	qreal hoverProgress = 0.;
	bool pressed = false;
	bool locked = false;
	bool dark = true;
	bool useGreenTint = true;
	bool showAxLabels = false;
	QColor accentColor;
	const style::icon *lockIcon = nullptr;
};

[[nodiscard]] bool IsDarkTheme();
[[nodiscard]] bool IsLiquidGlassEnabled();
[[nodiscard]] bool IsLiquidGlassSwitchesEnabled();
[[nodiscard]] bool IsFloatingBarsEnabled();
[[nodiscard]] qreal GlassIntensityFactor();
[[nodiscard]] QSize LiquidGlassSwitchSize();

void PaintGlassSurface(
	QPainter &p,
	const QRectF &rect,
	const SurfaceParams &params);

void PaintGlassPillBadge(
	QPainter &p,
	const QRectF &rect,
	const QString &text,
	const QColor &accentColor,
	bool dark);

void PaintLiquidGlassSwitch(
	QPainter &p,
	const SwitchPaintParams &params);

class LiquidGlassToggleView final : public Ui::AbstractCheckView {
public:
	LiquidGlassToggleView(
		const style::Toggle &st,
		bool checked,
		Fn<void()> updateCallback = nullptr);

	QSize getSize() const override;
	void paint(
		QPainter &p,
		int left,
		int top,
		int outerWidth) override;
	QImage prepareRippleMask() const override;
	bool checkRippleStartPosition(QPoint position) const override;

	void setStyle(const style::Toggle &st);
	void setLocked(bool locked);

private:
	void checkedChangedHook(anim::type animated) override;
	QSize rippleSize() const;

	not_null<const style::Toggle*> _st;
	bool _locked = false;

};

class LiquidGlassSettingsButton : public Ui::SettingsButton {
public:
	using Ui::SettingsButton::SettingsButton;

protected:
	void paintEvent(QPaintEvent *e) override;
	void onStateChanged(State was, StateChangeSource source) override;

private:
	void syncToggleHook();

	Ui::Animations::Simple _toggleAnim;
	Ui::Animations::Simple _hoverAnim;
	bool _toggleHooked = false;
	bool _lastChecked = false;

};

class LiquidGlassPreviewCard final : public Ui::RpWidget {
public:
	explicit LiquidGlassPreviewCard(QWidget *parent);

protected:
	void paintEvent(QPaintEvent *e) override;
	void mousePressEvent(QMouseEvent *e) override;
	void mouseReleaseEvent(QMouseEvent *e) override;
	void enterEventHook(QEnterEvent *e) override;
	void leaveEventHook(QEvent *e) override;

private:
	[[nodiscard]] QRectF sampleSwitchRect() const;

	Ui::Animations::Simple _switchAnim;
	Ui::Animations::Simple _hoverAnim;
	bool _sampleOn = true;
	bool _pressed = false;
	bool _hovered = false;

};

} // namespace MuxaGlass
