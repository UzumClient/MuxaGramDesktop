// This is the source code of MuxaGram Desktop (iOS 27 Liquid Glass Edition),
// based on AyuGram Desktop and Telegram Desktop.
#include "ayu/ui/muxa_liquid_glass.h"

#include "ayu/ayu_settings.h"
#include "styles/palette.h"
#include "styles/style_ayu_styles.h"
#include "styles/style_basic.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"
#include "ui/effects/ripple_animation.h"
#include "ui/painter.h"

#include <QtGui/QLinearGradient>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainterPath>
#include <QtGui/QPen>
#include <QtGui/QRadialGradient>
#include <algorithm>
#include <cmath>

namespace MuxaGlass {
namespace {

constexpr auto kIosGreenHex = 0x34C759;
constexpr auto kSwitchWidth = 52;
constexpr auto kSwitchHeight = 24;
constexpr auto kSwitchPadding = 2.0;
constexpr auto kSwitchKnobRatio = 39.0 / 64.0;
constexpr auto kSwitchAnimDuration = 220;
constexpr auto kHoverAnimDuration = 160;
constexpr auto kPi = 3.14159265358979323846;

[[nodiscard]] QColor BlendColor(
		const QColor &a,
		const QColor &b,
		qreal t) {
	const auto k = std::clamp(t, 0., 1.);
	return QColor::fromRgbF(
		a.redF() + (b.redF() - a.redF()) * k,
		a.greenF() + (b.greenF() - a.greenF()) * k,
		a.blueF() + (b.blueF() - a.blueF()) * k,
		a.alphaF() + (b.alphaF() - a.alphaF()) * k);
}

[[nodiscard]] QColor WithAlpha(QColor c, qreal alpha) {
	c.setAlphaF(std::clamp(alpha, 0., 1.));
	return c;
}

void PaintLockGlyph(QPainter &p, const QRectF &knobRect, bool dark) {
	const auto cx = knobRect.center().x();
	const auto cy = knobRect.center().y();
	const auto bodyW = 6.5;
	const auto bodyH = 5.2;
	const auto shackleR = 2.1;

	const auto fg = dark
		? QColor(42, 46, 56, 210)
		: QColor(60, 60, 67, 195);

	p.save();
	auto shacklePen = QPen(fg, 1.35, Qt::SolidLine, Qt::RoundCap);
	p.setPen(shacklePen);
	p.setBrush(Qt::NoBrush);
	const auto shackleRect = QRectF(
		cx - shackleR,
		cy - bodyH * 0.5 - shackleR * 1.15,
		shackleR * 2.0,
		shackleR * 2.1);
	p.drawArc(shackleRect, 0, 180 * 16);

	p.setPen(Qt::NoPen);
	p.setBrush(fg);
	p.drawRoundedRect(
		QRectF(
			cx - bodyW * 0.5,
			cy - bodyH * 0.2,
			bodyW,
			bodyH),
		1.4,
		1.4);
	p.restore();
}

} // namespace

bool IsDarkTheme() {
	return st::windowBg->c.lightness() < 128;
}

bool IsLiquidGlassEnabled() {
	return AyuSettings::getInstance().liquidGlassEnabled();
}

bool IsLiquidGlassSwitchesEnabled() {
	return AyuSettings::getInstance().liquidGlassSwitches();
}

bool IsFloatingBarsEnabled() {
	const auto &settings = AyuSettings::getInstance();
	return settings.liquidGlassEnabled() && settings.liquidGlassFloatingBars();
}

qreal GlassIntensityFactor() {
	const auto raw = AyuSettings::getInstance().liquidGlassIntensity();
	return std::clamp(raw, 20, 100) / 100.0;
}

QSize LiquidGlassSwitchSize() {
	return QSize(kSwitchWidth, kSwitchHeight);
}

void PaintGlassSurface(
		QPainter &p,
		const QRectF &rect,
		const SurfaceParams &params) {
	if (rect.width() <= 1. || rect.height() <= 1.) {
		return;
	}

	const auto intensity = GlassIntensityFactor()
		* std::clamp(params.opacityScale, 0., 1.);
	const auto r = std::min(
		params.radius,
		std::min(rect.width(), rect.height()) * 0.5);

	p.save();
	auto hq = PainterHighQualityEnabler(p);

	auto shape = QPainterPath();
	shape.addRoundedRect(rect, r, r);

	if (params.drawShadow && params.style != SurfaceStyle::SubtleBar) {
		const auto baseShadowAlpha = params.dark ? 0.24 : 0.085;
		for (auto i = 3; i >= 1; --i) {
			const auto spread = qreal(i) * 1.4;
			const auto shadowRect = rect.adjusted(
				-spread * 0.65,
				spread * 0.35,
				spread * 0.65,
				spread * 1.25);
			auto shadowPath = QPainterPath();
			shadowPath.addRoundedRect(shadowRect, r + spread * 0.5, r + spread * 0.5);
			const auto layerAlpha = (baseShadowAlpha / (i * 1.35)) * intensity;
			p.fillPath(shadowPath, QColor(0, 0, 0, int(layerAlpha * 255.)));
		}
	}

	auto fillGrad = QLinearGradient(rect.topLeft(), rect.bottomLeft());
	if (params.style == SurfaceStyle::Clear) {
		if (params.dark) {
			fillGrad.setColorAt(0.0, WithAlpha(QColor(255, 255, 255), 0.14 * intensity));
			fillGrad.setColorAt(0.45, WithAlpha(QColor(210, 222, 244), 0.07 * intensity));
			fillGrad.setColorAt(1.0, WithAlpha(QColor(255, 255, 255), 0.11 * intensity));
		} else {
			fillGrad.setColorAt(0.0, WithAlpha(QColor(255, 255, 255), 0.42 * intensity));
			fillGrad.setColorAt(0.5, WithAlpha(QColor(246, 248, 255), 0.20 * intensity));
			fillGrad.setColorAt(1.0, WithAlpha(QColor(255, 255, 255), 0.34 * intensity));
		}
	} else if (params.style == SurfaceStyle::Tinted) {
		const auto tint = params.tintColor.isValid()
			? params.tintColor
			: st::windowBgActive->c;
		const auto topColor = BlendColor(
			tint,
			QColor(255, 255, 255),
			params.dark ? 0.22 : 0.30);
		const auto botColor = BlendColor(
			tint,
			params.dark ? QColor(12, 16, 24) : QColor(240, 246, 255),
			params.dark ? 0.25 : 0.12);
		fillGrad.setColorAt(0.0, WithAlpha(topColor, (params.dark ? 0.34 : 0.24) * intensity));
		fillGrad.setColorAt(1.0, WithAlpha(botColor, (params.dark ? 0.22 : 0.14) * intensity));
	} else if (params.style == SurfaceStyle::SubtleBar) {
		const auto base = params.baseColor.isValid()
			? params.baseColor
			: st::windowBg->c;
		if (params.dark) {
			fillGrad.setColorAt(0.0, BlendColor(base, QColor(255, 255, 255), 0.055 * intensity));
			fillGrad.setColorAt(0.5, base);
			fillGrad.setColorAt(1.0, BlendColor(base, QColor(0, 0, 0), 0.08 * intensity));
		} else {
			fillGrad.setColorAt(0.0, BlendColor(base, QColor(255, 255, 255), 0.35 * intensity));
			fillGrad.setColorAt(0.5, base);
			fillGrad.setColorAt(1.0, BlendColor(base, QColor(225, 232, 245), 0.18 * intensity));
		}
	} else {
		const auto base = params.baseColor.isValid()
			? params.baseColor
			: (params.dark ? QColor(28, 31, 38) : QColor(252, 253, 255));
		if (params.dark) {
			const auto top = BlendColor(base, QColor(255, 255, 255), 0.09 * intensity);
			const auto mid = BlendColor(base, QColor(18, 20, 26), 0.12 * intensity);
			const auto bot = BlendColor(base, QColor(255, 255, 255), 0.045 * intensity);
			fillGrad.setColorAt(0.0, WithAlpha(top, 0.86));
			fillGrad.setColorAt(0.52, WithAlpha(mid, 0.82));
			fillGrad.setColorAt(1.0, WithAlpha(bot, 0.86));
		} else {
			const auto top = BlendColor(base, QColor(255, 255, 255), 0.65 * intensity);
			const auto mid = BlendColor(base, QColor(246, 248, 253), 0.35 * intensity);
			const auto bot = BlendColor(base, QColor(255, 255, 255), 0.50 * intensity);
			fillGrad.setColorAt(0.0, WithAlpha(top, 0.88));
			fillGrad.setColorAt(0.55, WithAlpha(mid, 0.80));
			fillGrad.setColorAt(1.0, WithAlpha(bot, 0.86));
		}
	}
	p.fillPath(shape, fillGrad);

	// Top curved optical refraction sheen matching iOS 27 Liquid Glass lens.
	if (params.style != SurfaceStyle::SubtleBar && rect.height() >= 14.) {
		p.save();
		p.setClipPath(shape);
		const auto sheenRect = QRectF(
			rect.left(),
			rect.top(),
			rect.width(),
			std::min(rect.height() * 0.42, 22.0));
		auto sheenGrad = QLinearGradient(sheenRect.topLeft(), sheenRect.bottomLeft());
		const auto sheenAlpha = (params.dark ? 0.11 : 0.42) * intensity;
		sheenGrad.setColorAt(0.0, WithAlpha(QColor(255, 255, 255), sheenAlpha));
		sheenGrad.setColorAt(1.0, QColor(255, 255, 255, 0));
		p.fillRect(sheenRect, sheenGrad);
		p.restore();
	}

	// Specular glass rim highlight (strongest at top and bottom curved arcs).
	if (params.topRimOnly || params.bottomRimOnly) {
		const auto lineAlpha = (params.dark ? 0.16 : 0.55) * intensity;
		const auto lineColor = params.dark
			? WithAlpha(QColor(255, 255, 255), lineAlpha)
			: WithAlpha(QColor(255, 255, 255), lineAlpha);
		const auto subtleDark = params.dark
			? WithAlpha(QColor(0, 0, 0), 0.30 * intensity)
			: WithAlpha(QColor(15, 23, 42), 0.08 * intensity);
		if (params.topRimOnly) {
			p.fillRect(QRectF(rect.left(), rect.top(), rect.width(), 1.0), lineColor);
		}
		if (params.bottomRimOnly) {
			p.fillRect(QRectF(rect.left(), rect.bottom() - 1.0, rect.width(), 1.0), subtleDark);
			p.fillRect(QRectF(rect.left(), rect.bottom() - 2.0, rect.width(), 1.0),
				WithAlpha(QColor(255, 255, 255), (params.dark ? 0.06 : 0.32) * intensity));
		}
	} else {
		auto rimGrad = QLinearGradient(rect.topLeft(), rect.bottomLeft());
		if (params.dark) {
			rimGrad.setColorAt(0.0, WithAlpha(QColor(255, 255, 255), 0.28 * intensity));
			rimGrad.setColorAt(0.42, WithAlpha(QColor(255, 255, 255), 0.07 * intensity));
			rimGrad.setColorAt(0.65, WithAlpha(QColor(255, 255, 255), 0.05 * intensity));
			rimGrad.setColorAt(1.0, WithAlpha(QColor(255, 255, 255), 0.18 * intensity));
		} else {
			rimGrad.setColorAt(0.0, WithAlpha(QColor(255, 255, 255), 0.92 * intensity));
			rimGrad.setColorAt(0.45, WithAlpha(QColor(15, 23, 42), 0.09 * intensity));
			rimGrad.setColorAt(0.75, WithAlpha(QColor(15, 23, 42), 0.06 * intensity));
			rimGrad.setColorAt(1.0, WithAlpha(QColor(255, 255, 255), 0.80 * intensity));
		}
		const auto rimRect = rect.adjusted(0.5, 0.5, -0.5, -0.5);
		auto rimPath = QPainterPath();
		rimPath.addRoundedRect(rimRect, std::max(0., r - 0.5), std::max(0., r - 0.5));
		p.setPen(QPen(QBrush(rimGrad), 1.0));
		p.setBrush(Qt::NoBrush);
		p.drawPath(rimPath);
	}

	p.restore();
}

void PaintGlassPillBadge(
		QPainter &p,
		const QRectF &rect,
		const QString &text,
		const QColor &accentColor,
		bool dark) {
	PaintGlassSurface(p, rect, {
		.style = SurfaceStyle::Tinted,
		.radius = rect.height() * 0.5,
		.tintColor = accentColor,
		.dark = dark,
		.drawShadow = false,
	});
	p.save();
	auto hq = PainterHighQualityEnabler(p);
	auto font = st::semiboldFont->f;
	font.setPixelSize(11);
	p.setFont(font);
	const auto fg = dark
		? BlendColor(accentColor, QColor(255, 255, 255), 0.65)
		: BlendColor(accentColor, QColor(15, 23, 42), 0.45);
	p.setPen(fg);
	p.drawText(rect, Qt::AlignCenter, text);
	p.restore();
}

void PaintLiquidGlassSwitch(
		QPainter &p,
		const SwitchPaintParams &params) {
	const auto rect = params.rect;
	if (rect.width() < 20. || rect.height() < 12.) {
		return;
	}

	const auto t = std::clamp(params.progress, 0., 1.);
	const auto hover = std::clamp(params.hoverProgress, 0., 1.);
	const auto intensity = GlassIntensityFactor();
	const auto trackRadius = rect.height() * 0.5;

	const auto onTrack = params.useGreenTint
		? QColor::fromRgb(kIosGreenHex)
		: (params.accentColor.isValid()
			? params.accentColor
			: st::windowBgActive->c);
	const auto offTrack = params.dark
		? QColor(120, 120, 128, 96)
		: QColor(60, 60, 67, 74);

	auto trackColor = BlendColor(offTrack, onTrack, t);
	if (params.locked) {
		trackColor.setAlphaF(trackColor.alphaF() * 0.55);
	}

	p.save();
	auto hq = PainterHighQualityEnabler(p);

	auto trackPath = QPainterPath();
	trackPath.addRoundedRect(rect, trackRadius, trackRadius);

	// Track base fill with subtle vertical depth gradient.
	auto trackGrad = QLinearGradient(rect.topLeft(), rect.bottomLeft());
	trackGrad.setColorAt(0.0, BlendColor(trackColor, QColor(0, 0, 0), 0.08 * intensity));
	trackGrad.setColorAt(0.35, trackColor);
	trackGrad.setColorAt(1.0, BlendColor(trackColor, QColor(255, 255, 255), 0.09 * intensity));
	p.fillPath(trackPath, trackGrad);

	// Recessed specular rim around the switch track.
	auto rimGrad = QLinearGradient(rect.topLeft(), rect.bottomLeft());
	if (params.dark) {
		rimGrad.setColorAt(0.0, WithAlpha(QColor(0, 0, 0), 0.26 * intensity));
		rimGrad.setColorAt(0.5, WithAlpha(QColor(255, 255, 255), 0.08 * intensity));
		rimGrad.setColorAt(1.0, WithAlpha(QColor(255, 255, 255), 0.24 * intensity));
	} else {
		rimGrad.setColorAt(0.0, WithAlpha(QColor(0, 0, 0), 0.12 * intensity));
		rimGrad.setColorAt(0.5, WithAlpha(QColor(0, 0, 0), 0.04 * intensity));
		rimGrad.setColorAt(1.0, WithAlpha(QColor(255, 255, 255), 0.65 * intensity));
	}
	p.setPen(QPen(QBrush(rimGrad), 0.9));
	p.setBrush(Qt::NoBrush);
	p.drawRoundedRect(
		rect.adjusted(0.45, 0.45, -0.45, -0.45),
		trackRadius - 0.45,
		trackRadius - 0.45);

	// Optional iOS Accessibility I / O labels matching Figma AX Label node 5803:19598.
	if (params.showAxLabels) {
		if (t > 0.15) {
			const auto onAlpha = std::clamp((t - 0.15) / 0.85, 0., 1.);
			const auto lineX = rect.left() + rect.width() * 0.185;
			const auto lineH = rect.height() * 0.36;
			p.setPen(QPen(WithAlpha(QColor(255, 255, 255), 0.92 * onAlpha), 1.25, Qt::SolidLine, Qt::RoundCap));
			p.drawLine(
				QPointF(lineX, rect.center().y() - lineH * 0.5),
				QPointF(lineX, rect.center().y() + lineH * 0.5));
		}
		if (t < 0.85) {
			const auto offAlpha = std::clamp((0.85 - t) / 0.85, 0., 1.);
			const auto ringR = rect.height() * 0.155;
			const auto ringCx = rect.right() - rect.width() * 0.19;
			const auto ringColor = params.dark
				? WithAlpha(QColor(255, 255, 255), 0.60 * offAlpha)
				: WithAlpha(QColor(60, 60, 67), 0.48 * offAlpha);
			p.setPen(QPen(ringColor, 1.2));
			p.setBrush(Qt::NoBrush);
			p.drawEllipse(QPointF(ringCx, rect.center().y()), ringR, ringR);
		}
	}

	// Elongated iOS 27 Liquid Glass Pill Knob (39/64 width ratio from Figma node 5803:19600).
	const auto pad = std::max(1.8, rect.height() * (kSwitchPadding / 28.0));
	const auto knobH = rect.height() - pad * 2.0;
	const auto baseKnobW = std::max(knobH, rect.width() * kSwitchKnobRatio);
	const auto travelMotion = std::sin(t * kPi);
	const auto stretch = (params.pressed ? 2.6 : 0.0)
		+ hover * 1.1
		+ travelMotion * 2.2;
	const auto knobW = std::min(rect.width() - pad * 2.0, baseKnobW + stretch);
	const auto knobX = rect.left() + pad + (rect.width() - pad * 2.0 - knobW) * t;
	const auto knobRect = QRectF(knobX, rect.top() + pad, knobW, knobH);
	const auto knobR = knobH * 0.5;

	// Soft elevation shadow beneath the floating pill knob.
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0, 0, 0, params.dark ? 68 : 42));
	p.drawRoundedRect(knobRect.translated(0., 1.25), knobR, knobR);
	p.setBrush(QColor(0, 0, 0, params.dark ? 32 : 20));
	p.drawRoundedRect(knobRect.adjusted(-0.5, 0.3, 0.5, 1.8), knobR + 0.5, knobR + 0.5);

	// Liquid glass interactive translucency when gliding or pressed.
	const auto liquidActive = std::clamp(
		travelMotion * 0.85 + (params.pressed ? 0.65 : 0.0) + hover * 0.25,
		0.,
		1.);
	auto knobGrad = QLinearGradient(knobRect.topLeft(), knobRect.bottomLeft());
	const auto topAlpha = 1.0 - (0.14 * liquidActive * intensity);
	const auto midAlpha = 0.99 - (0.20 * liquidActive * intensity);
	const auto botAlpha = 0.97 - (0.10 * liquidActive * intensity);
	knobGrad.setColorAt(0.0, WithAlpha(QColor(255, 255, 255), topAlpha));
	knobGrad.setColorAt(0.5, WithAlpha(QColor(248, 251, 255), midAlpha));
	knobGrad.setColorAt(1.0, WithAlpha(QColor(240, 244, 250), botAlpha));

	auto knobPath = QPainterPath();
	knobPath.addRoundedRect(knobRect, knobR, knobR);
	p.fillPath(knobPath, knobGrad);

	// Crisp specular glass highlight ring on the pill knob.
	auto knobRim = QLinearGradient(knobRect.topLeft(), knobRect.bottomLeft());
	knobRim.setColorAt(0.0, QColor(255, 255, 255, 245));
	knobRim.setColorAt(0.5, QColor(255, 255, 255, 110));
	knobRim.setColorAt(1.0, QColor(225, 232, 244, 195));
	p.setPen(QPen(QBrush(knobRim), 0.85));
	p.setBrush(Qt::NoBrush);
	p.drawRoundedRect(
		knobRect.adjusted(0.4, 0.4, -0.4, -0.4),
		std::max(0., knobR - 0.4),
		std::max(0., knobR - 0.4));

	if (params.locked) {
		if (params.lockIcon && !params.lockIcon->empty()) {
			params.lockIcon->paintInCenter(p, knobRect.toRect());
		} else {
			PaintLockGlyph(p, knobRect, params.dark);
		}
	}

	p.restore();
}

LiquidGlassToggleView::LiquidGlassToggleView(
	const style::Toggle &st,
	bool checked,
	Fn<void()> updateCallback)
: Ui::AbstractCheckView(st.duration, checked, std::move(updateCallback))
, _st(&st) {
}

QSize LiquidGlassToggleView::getSize() const {
	if (IsLiquidGlassSwitchesEnabled()) {
		return LiquidGlassSwitchSize();
	}
	return QSize(
		2 * _st->border + _st->diameter + _st->width,
		2 * _st->border + _st->diameter);
}

void LiquidGlassToggleView::setStyle(const style::Toggle &st) {
	_st = &st;
	update();
}

void LiquidGlassToggleView::setLocked(bool locked) {
	if (_locked != locked) {
		_locked = locked;
		update();
	}
}

void LiquidGlassToggleView::checkedChangedHook(anim::type animated) {
	update();
}

void LiquidGlassToggleView::paint(
		QPainter &p,
		int left,
		int top,
		int outerWidth) {
	const auto size = getSize();
	const auto &settings = AyuSettings::getInstance();
	PaintLiquidGlassSwitch(p, {
		.rect = QRectF(
			style::RightToLeft() ? (outerWidth - left - size.width()) : left,
			top,
			size.width(),
			size.height()),
		.progress = currentAnimationValue(),
		.hoverProgress = 0.,
		.pressed = false,
		.locked = _locked,
		.dark = IsDarkTheme(),
		.useGreenTint = settings.liquidGlassSwitchGreenTint(),
		.showAxLabels = settings.liquidGlassSwitchLabels(),
		.accentColor = _st->toggledFg->c,
		.lockIcon = &_st->lockIcon,
	});
}

QSize LiquidGlassToggleView::rippleSize() const {
	return getSize() + QSize(8, 8);
}

QImage LiquidGlassToggleView::prepareRippleMask() const {
	const auto size = rippleSize();
	return Ui::RippleAnimation::RoundRectMask(size, size.height() / 2);
}

bool LiquidGlassToggleView::checkRippleStartPosition(QPoint position) const {
	return QRect(QPoint(), rippleSize()).contains(position);
}

void LiquidGlassSettingsButton::syncToggleHook() {
	if (_toggleHooked) {
		return;
	}
	if (maybeToggleRect().isEmpty()) {
		return;
	}
	_toggleHooked = true;
	_lastChecked = toggled();
	toggledChanges(
	) | rpl::on_next([=](bool checked) {
		if (checked != _lastChecked) {
			_lastChecked = checked;
			_toggleAnim.start(
				[=] { update(); },
				checked ? 0. : 1.,
				checked ? 1. : 0.,
				kSwitchAnimDuration,
				anim::easeOutCubic);
		}
	}, lifetime());
}

void LiquidGlassSettingsButton::onStateChanged(
		State was,
		StateChangeSource source) {
	Ui::SettingsButton::onStateChanged(was, source);
	if (!IsLiquidGlassSwitchesEnabled() || maybeToggleRect().isEmpty()) {
		return;
	}
	const auto nowOver = isOver() && !isDisabled();
	const auto wasOver = (was & StateFlag::Over) && !(was & StateFlag::Disabled);
	if (nowOver != wasOver) {
		_hoverAnim.start(
			[=] { update(); },
			nowOver ? 0. : 1.,
			nowOver ? 1. : 0.,
			kHoverAnimDuration,
			anim::easeOutCubic);
	}
}

void LiquidGlassSettingsButton::paintEvent(QPaintEvent *e) {
	if (!IsLiquidGlassSwitchesEnabled()) {
		Ui::SettingsButton::paintEvent(e);
		return;
	}
	const auto origToggleRect = maybeToggleRect();
	if (origToggleRect.isEmpty()) {
		Ui::SettingsButton::paintEvent(e);
		return;
	}

	syncToggleHook();
	const auto nowChecked = toggled();
	if (nowChecked != _lastChecked) {
		_lastChecked = nowChecked;
		_toggleAnim.start(
			[=] { update(); },
			nowChecked ? 0. : 1.,
			nowChecked ? 1. : 0.,
			kSwitchAnimDuration,
			anim::easeOutCubic);
	}

	auto p = Painter(this);
	const auto paintOver = (isOver() || isDown()) && !isDisabled();
	SettingsButton::paintBg(p, e->rect(), paintOver);
	SettingsButton::paintRipple(p, 0, 0);
	SettingsButton::paintText(p, paintOver, width());

	const auto switchSize = LiquidGlassSwitchSize();
	const auto &buttonSt = st();
	const auto switchX = style::RightToLeft()
		? buttonSt.toggleSkip
		: (width() - buttonSt.toggleSkip - switchSize.width());
	const auto switchY = (height() - switchSize.height()) / 2;
	const auto switchRect = QRect(
		switchX,
		switchY,
		switchSize.width(),
		switchSize.height());

	const auto &settings = AyuSettings::getInstance();
	const auto progress = _toggleAnim.value(nowChecked ? 1. : 0.);
	const auto hoverProgress = _hoverAnim.value((isOver() && !isDisabled()) ? 1. : 0.);

	PaintLiquidGlassSwitch(p, {
		.rect = QRectF(switchRect),
		.progress = progress,
		.hoverProgress = hoverProgress,
		.pressed = isDown(),
		.locked = isDisabled(),
		.dark = IsDarkTheme(),
		.useGreenTint = settings.liquidGlassSwitchGreenTint(),
		.showAxLabels = settings.liquidGlassSwitchLabels(),
		.accentColor = buttonSt.toggle.toggledFg->c,
		.lockIcon = &buttonSt.toggle.lockIcon,
	});
}

LiquidGlassPreviewCard::LiquidGlassPreviewCard(QWidget *parent)
: Ui::RpWidget(parent) {
	setCursor(style::cur_pointer);
	resize(width(), 126);

	auto &settings = AyuSettings::getInstance();
	rpl::merge(
		settings.liquidGlassEnabledChanges() | rpl::to_empty,
		settings.liquidGlassSwitchesChanges() | rpl::to_empty,
		settings.liquidGlassSwitchLabelsChanges() | rpl::to_empty,
		settings.liquidGlassSwitchGreenTintChanges() | rpl::to_empty,
		settings.liquidGlassIntensityChanges() | rpl::to_empty,
		settings.liquidGlassFloatingBarsChanges() | rpl::to_empty
	) | rpl::on_next([=] {
		update();
	}, lifetime());
}

QRectF LiquidGlassPreviewCard::sampleSwitchRect() const {
	const auto size = LiquidGlassSwitchSize();
	const auto inner = QRectF(rect()).adjusted(14., 12., -14., -12.);
	return QRectF(
		inner.right() - size.width() - 16.,
		inner.center().y() - size.height() * 0.5,
		size.width(),
		size.height());
}

void LiquidGlassPreviewCard::enterEventHook(QEnterEvent *e) {
	_hovered = true;
	_hoverAnim.start([=] { update(); }, 0., 1., kHoverAnimDuration);
	Ui::RpWidget::enterEventHook(e);
}

void LiquidGlassPreviewCard::leaveEventHook(QEvent *e) {
	_hovered = false;
	_pressed = false;
	_hoverAnim.start([=] { update(); }, 1., 0., kHoverAnimDuration);
	Ui::RpWidget::leaveEventHook(e);
}

void LiquidGlassPreviewCard::mousePressEvent(QMouseEvent *e) {
	if (e->button() == Qt::LeftButton) {
		_pressed = true;
		update();
	}
}

void LiquidGlassPreviewCard::mouseReleaseEvent(QMouseEvent *e) {
	if (e->button() == Qt::LeftButton && _pressed) {
		_pressed = false;
		_sampleOn = !_sampleOn;
		_switchAnim.start(
			[=] { update(); },
			_sampleOn ? 0. : 1.,
			_sampleOn ? 1. : 0.,
			kSwitchAnimDuration,
			anim::easeOutCubic);
		update();
	}
}

void LiquidGlassPreviewCard::paintEvent(QPaintEvent *e) {
	auto p = QPainter(this);
	auto hq = PainterHighQualityEnabler(p);

	const auto dark = IsDarkTheme();
	const auto outer = QRectF(rect()).adjusted(2., 4., -2., -4.);
	const auto outerR = 20.0;

	// Ambient mesh backdrop so Liquid Glass refraction is immediately visible.
	auto backdropPath = QPainterPath();
	backdropPath.addRoundedRect(outer, outerR, outerR);
	auto meshGrad = QLinearGradient(outer.topLeft(), outer.bottomRight());
	if (dark) {
		meshGrad.setColorAt(0.0, QColor(18, 28, 56));
		meshGrad.setColorAt(0.45, QColor(34, 22, 62));
		meshGrad.setColorAt(1.0, QColor(12, 42, 60));
	} else {
		meshGrad.setColorAt(0.0, QColor(190, 222, 255));
		meshGrad.setColorAt(0.5, QColor(220, 208, 255));
		meshGrad.setColorAt(1.0, QColor(188, 240, 236));
	}
	p.fillPath(backdropPath, meshGrad);

	p.save();
	p.setClipPath(backdropPath);
	auto orb1 = QRadialGradient(
		QPointF(outer.left() + outer.width() * 0.24, outer.top() + outer.height() * 0.28),
		outer.width() * 0.36);
	orb1.setColorAt(0.0, dark ? QColor(56, 152, 255, 130) : QColor(0, 122, 255, 95));
	orb1.setColorAt(1.0, QColor(0, 122, 255, 0));
	p.fillRect(outer, orb1);

	auto orb2 = QRadialGradient(
		QPointF(outer.right() - outer.width() * 0.22, outer.bottom() - outer.height() * 0.18),
		outer.width() * 0.34);
	orb2.setColorAt(0.0, dark ? QColor(52, 199, 89, 115) : QColor(52, 199, 89, 90));
	orb2.setColorAt(1.0, QColor(52, 199, 89, 0));
	p.fillRect(outer, orb2);
	p.restore();

	const auto cardRect = outer.adjusted(12., 14., -12., -14.);
	PaintGlassSurface(p, cardRect, {
		.style = SurfaceStyle::Regular,
		.radius = 22.0,
		.dark = dark,
		.drawShadow = true,
	});

	const auto swRect = sampleSwitchRect();
	const auto &settings = AyuSettings::getInstance();
	PaintLiquidGlassSwitch(p, {
		.rect = swRect,
		.progress = _switchAnim.value(_sampleOn ? 1. : 0.),
		.hoverProgress = _hoverAnim.value(_hovered ? 1. : 0.),
		.pressed = _pressed,
		.locked = false,
		.dark = dark,
		.useGreenTint = settings.liquidGlassSwitchGreenTint(),
		.showAxLabels = settings.liquidGlassSwitchLabels(),
		.accentColor = st::windowBgActive->c,
	});

	const auto textLeft = cardRect.left() + 16.;
	const auto textW = swRect.left() - textLeft - 12.;

	auto titleFont = st::semiboldFont->f;
	titleFont.setPixelSize(14);
	p.setFont(titleFont);
	p.setPen(dark ? QColor(248, 250, 255) : QColor(15, 23, 42));
	p.drawText(
		QRectF(textLeft, cardRect.top() + 16., textW, 20.),
		Qt::AlignLeft | Qt::AlignVCenter,
		u"MuxaGram Liquid Glass"_q);

	auto subFont = st::normalFont->f;
	subFont.setPixelSize(12);
	p.setFont(subFont);
	p.setPen(dark ? QColor(210, 220, 238, 195) : QColor(60, 60, 67, 175));
	p.drawText(
		QRectF(textLeft, cardRect.top() + 38., textW, 18.),
		Qt::AlignLeft | Qt::AlignVCenter,
		u"iOS 27 Glass & Interactive Switch"_q);

	PaintGlassPillBadge(
		p,
		QRectF(textLeft, cardRect.bottom() - 28., 104., 20.),
		_sampleOn ? u"Ghost Ready"_q : u"Glass Clear"_q,
		_sampleOn ? QColor::fromRgb(kIosGreenHex) : st::windowBgActive->c,
		dark);
}

} // namespace MuxaGlass
