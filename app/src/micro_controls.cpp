#include "shared_ui/qt/micro_controls.hpp"

#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionButton>
#include <QWheelEvent>

#include <algorithm>
#include <tuple>

namespace shared_ui::qt {
int control_extent(const platform_profile profile) {
    return profile == platform_profile::android ? 48 : 26;
}

namespace {
    class stepper_accessible final : public QAccessibleWidget {
    public:
        explicit stepper_accessible(QWidget* widget)
            : QAccessibleWidget(widget, QAccessible::SpinBox) { }

        [[nodiscard]] QString text(const QAccessible::Text t) const override {
            if (t == QAccessible::Value)
                return dynamic_cast<const stepper*>(widget())->text();
            return QAccessibleWidget::text(t);
        }
    };

    QAccessibleInterface* stepper_factory(const QString& key, QObject* object) {
        if (key == QLatin1String("shared_ui::qt::stepper"))
            if (auto* widget = qobject_cast<QWidget*>(object))
                return new stepper_accessible(widget);
        return nullptr;
    }

    // Foreground and ground of a micro-control: the paper card on Felt when
    // asked, else the panel.
    struct ground {
        QColor fill;
        QColor ink;
        QColor edge;
    };

    ground ground_of(const material_tokens& t, const bool on_card) {
        if (on_card)
            return { t.card, t.card_text,
                     mix_colors(t.card_muted, t.card, 0.4) };
        return { flatten(t.panel, t.surface), t.text,
                 flatten(t.control_line, t.panel) };
    }
} // namespace

stepper::stepper(QWidget* parent)
    : QWidget(parent) {
    static const bool factory_installed
        = (QAccessible::installFactory(stepper_factory), true);
    Q_UNUSED(factory_installed);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    tokens_ = tokens_for(material_, profile_, palette(), context_);
}

void stepper::set_range(const double minimum, const double maximum) {
    minimum_ = std::min(minimum, maximum);
    maximum_ = std::max(minimum, maximum);
    set_value(value_);
    updateGeometry();
}

void stepper::set_step(const double step) { step_ = step > 0 ? step : 1; }

void stepper::set_decimals(const int decimals) {
    decimals_ = std::clamp(decimals, 0, 6);
    updateGeometry();
    update();
}

void stepper::set_value(const double value) {
    const double clamped = std::clamp(value, minimum_, maximum_);
    if (clamped == value_)
        return;
    value_ = clamped;
    update();
    QAccessibleValueChangeEvent event(this, value_);
    QAccessible::updateAccessibility(&event);
    emit value_changed(value_);
}

QString stepper::text() const {
    return locale().toString(value_, 'f', decimals_);
}

void stepper::set_presentation(
    const material value, const platform_profile profile, const bool on_card,
    const material_context& context
) {
    material_ = value;
    profile_ = profile;
    context_ = context;
    on_card_ = on_card;
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    updateGeometry();
    update();
}

bool stepper::touch() const { return profile_ == platform_profile::android; }

QFont stepper::value_font() const {
    if (resolve_material(material_, profile_) == material::system)
        return font();
    QFont font(tokens_.mono_family);
    font.setPixelSize(touch() ? 22 : 13);
    font.setWeight(touch() ? QFont::Bold : QFont::Normal);
    return font;
}

QSize stepper::sizeHint() const {
    const int e = control_extent(profile_);
    const QFontMetrics fm(value_font());
    const int digits = std::max(
        fm.horizontalAdvance(locale().toString(minimum_, 'f', decimals_)),
        fm.horizontalAdvance(locale().toString(maximum_, 'f', decimals_))
    );
    const int gap = touch() ? 10 : 0;
    return { 2 * e + digits + 20 + 2 * gap, std::max(e, fm.height()) };
}

QRect stepper::decrease_rect() const {
    const int e = control_extent(profile_);
    return QStyle::visualRect(layoutDirection(), rect(), QRect(0, 0, e, e));
}

QRect stepper::increase_rect() const {
    const int e = control_extent(profile_);
    return QStyle::visualRect(
        layoutDirection(), rect(), QRect(width() - e, 0, e, e)
    );
}

void stepper::paintEvent(QPaintEvent*) {
    const material_tokens& t = tokens_;
    const ground g = ground_of(t, on_card_);
    const bool enabled = isEnabled();
    const auto dim = [&](const QColor& c, const bool on) {
        return enabled && on ? c : mix_colors(c, g.fill, 0.55);
    };
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool round
        = touch() || resolve_material(material_, profile_) == material::felt;
    const QRect dec = decrease_rect();
    const QRect inc = increase_rect();
    const bool can_dec = value_ > minimum_;
    const bool can_inc = value_ < maximum_;

    if (round) {
        const QColor ink = touch() && !on_card_ ? t.primary : g.ink;
        for (const auto& [box, on, shape] :
             { std::tuple { dec, can_dec, glyph::minus },
               std::tuple { inc, can_inc, glyph::plus } }) {
            p.setPen(QPen(dim(g.edge, on), 1));
            p.setBrush(touch() && !on_card_ ? g.fill : Qt::transparent);
            p.drawEllipse(QRectF(box).adjusted(0.5, 0.5, -0.5, -0.5));
            const int s = touch() ? 20 : 12;
            paint_glyph(
                p, shape,
                QRectF(
                    box.center().x() - s / 2.0 + 0.5,
                    box.center().y() - s / 2.0 + 0.5, s, s
                ),
                dim(ink, on)
            );
        }
    } else {
        // A boxed stepper: one frame, button faces at both ends.
        const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        p.setPen(QPen(flatten(t.line, g.fill), 1));
        p.setBrush(g.fill);
        p.drawRoundedRect(frame, t.radius, t.radius);
        p.setPen(Qt::NoPen);
        p.setBrush(flatten(t.control, g.fill));
        for (const QRect& box : { dec, inc })
            p.drawRect(QRectF(box).adjusted(1, 1, -1, -1));
        paint_glyph(
            p, glyph::minus, QRectF(dec).adjusted(7, 7, -7, -7),
            dim(g.ink, can_dec)
        );
        paint_glyph(
            p, glyph::plus, QRectF(inc).adjusted(7, 7, -7, -7),
            dim(g.ink, can_inc)
        );
    }

    p.setFont(value_font());
    p.setPen(dim(g.ink, true));
    const QRect middle(
        std::min(dec.right(), inc.right()) + 1, 0,
        width() - 2 * control_extent(profile_), height()
    );
    p.drawText(middle, Qt::AlignCenter, text());

    if (hasFocus()) {
        p.setPen(QPen(t.focus, 2));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(
            QRectF(rect()).adjusted(1, 1, -1, -1), t.radius, t.radius
        );
    }
}

void stepper::step_by(const int steps) { set_value(value_ + steps * step_); }

void stepper::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton)
        return QWidget::mousePressEvent(event);
    if (decrease_rect().contains(event->position().toPoint()))
        step_by(-1);
    else if (increase_rect().contains(event->position().toPoint()))
        step_by(1);
    event->accept();
}

void stepper::keyPressEvent(QKeyEvent* event) {
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    switch (event->key()) {
    case Qt::Key_Up:
        step_by(1);
        break;
    case Qt::Key_Down:
        step_by(-1);
        break;
    case Qt::Key_Right:
        step_by(rtl ? -1 : 1);
        break;
    case Qt::Key_Left:
        step_by(rtl ? 1 : -1);
        break;
    case Qt::Key_PageUp:
        step_by(10);
        break;
    case Qt::Key_PageDown:
        step_by(-10);
        break;
    case Qt::Key_Home:
        set_value(minimum_);
        break;
    case Qt::Key_End:
        set_value(maximum_);
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    event->accept();
}

void stepper::wheelEvent(QWheelEvent* event) {
    if (!hasFocus())
        return QWidget::wheelEvent(event);
    const int delta = event->angleDelta().y();
    if (delta != 0)
        step_by(delta > 0 ? 1 : -1);
    event->accept();
}

void stepper::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::StyleChange) {
        tokens_ = tokens_for(material_, profile_, palette(), context_);
        updateGeometry();
        update();
    }
}

toggle_switch::toggle_switch(QWidget* parent)
    : QAbstractButton(parent) {
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    tokens_ = tokens_for(material_, profile_, palette(), context_);
}

toggle_switch::toggle_switch(const QString& text, QWidget* parent)
    : toggle_switch(parent) {
    setText(text);
}

void toggle_switch::set_presentation(
    const material value, const platform_profile profile, const bool on_card,
    const material_context& context
) {
    material_ = value;
    profile_ = profile;
    context_ = context;
    on_card_ = on_card;
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    updateGeometry();
    update();
}

bool toggle_switch::native() const {
    return resolve_material(material_, profile_) == material::system;
}

QSize toggle_switch::track() const {
    return profile_ == platform_profile::android ? QSize(44, 24)
                                                 : QSize(36, 20);
}

QSize toggle_switch::sizeHint() const {
    if (native()) {
        QStyleOptionButton option;
        option.initFrom(this);
        option.text = text();
        const QSize contents = fontMetrics().size(Qt::TextShowMnemonic, text());
        const QSize native_size = style()->sizeFromContents(
            QStyle::CT_CheckBox, &option, contents, this
        );
        return profile_ == platform_profile::android
            ? native_size.expandedTo(QSize(48, 48))
            : native_size;
    }
    const QSize t = track();
    int w = t.width();
    if (!text().isEmpty())
        w += 8 + fontMetrics().horizontalAdvance(text());
    const int h = std::max(t.height(), fontMetrics().height());
    return { w + 4,
             std::max(h + 4, profile_ == platform_profile::android ? 48 : 0) };
}

void toggle_switch::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (native()) {
        QStyleOptionButton option;
        option.initFrom(this);
        option.text = text();
        option.state |= isChecked() ? QStyle::State_On : QStyle::State_Off;
        if (isDown())
            option.state |= QStyle::State_Sunken;
        style()->drawControl(QStyle::CE_CheckBox, &option, &p, this);
        return;
    }
    p.setRenderHint(QPainter::Antialiasing);
    const material_tokens& t = tokens_;
    const ground g = ground_of(t, on_card_);
    const QSize ts = track();
    QRect box(QPoint(2, (height() - ts.height()) / 2), ts);
    box = QStyle::visualRect(layoutDirection(), rect(), box);
    QColor fill = isChecked() ? t.active : flatten(t.line, g.fill);
    QColor knob
        = on_card_ || resolve_material(material_, profile_) == material::felt
        ? t.card
        : QColor(Qt::white);
    if (!isEnabled()) {
        fill = mix_colors(fill, g.fill, 0.55);
        knob = mix_colors(knob, g.fill, 0.4);
    }
    p.setPen(
        resolve_material(material_, profile_) == material::felt && !on_card_
            ? QPen(flatten(t.control_line, g.fill), 1)
            : Qt::NoPen
    );
    p.setBrush(fill);
    const qreal r = ts.height() / 2.0;
    p.drawRoundedRect(QRectF(box).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
    const int k = ts.height() - 4;
    const bool right = isChecked() != (layoutDirection() == Qt::RightToLeft);
    const int x = right ? box.right() - 1 - k : box.left() + 2;
    p.setPen(Qt::NoPen);
    p.setBrush(knob);
    p.drawEllipse(QRect(x, box.top() + 2, k, k));
    if (hasFocus()) {
        p.setPen(QPen(t.focus, 2));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(box).adjusted(-2, -2, 2, 2), r + 2, r + 2);
    }
    if (!text().isEmpty()) {
        p.setPen(isEnabled() ? g.ink : t.disabled_text);
        QRect label(box.width() + 10, 0, width() - box.width() - 10, height());
        label = QStyle::visualRect(layoutDirection(), rect(), label);
        p.drawText(
            label,
            static_cast<int>(
                QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft)
                    .toInt()
            ) | Qt::AlignVCenter,
            text()
        );
    }
}

void toggle_switch::changeEvent(QEvent* event) {
    QAbstractButton::changeEvent(event);
    if (event->type() == QEvent::PaletteChange
        || event->type() == QEvent::FontChange
        || event->type() == QEvent::StyleChange) {
        tokens_ = tokens_for(material_, profile_, palette(), context_);
        updateGeometry();
        update();
    }
}
} // namespace shared_ui::qt
