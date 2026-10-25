#include "shared_ui/qt/readout_group.hpp"

#include "shared_ui/qt/style_sheet.hpp"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QEvent>
#include <QFontMetrics>
#include <QLabel>
#include <QPainter>
#include <QStyle>

#include <algorithm>

namespace shared_ui::qt {
presentation_support readout_variant_support(const readout_variant variant) {
    return variant == readout_variant::list
        ? presentation_support { { platform_profile::desktop_qt,
                                   platform_profile::desktop_kde },
                                 {} }
        : presentation_support {};
}

bool readout_variant_available(
    const readout_variant variant, const platform_profile profile
) {
    return readout_variant_support(variant).allows(material::system, profile);
}

readout_variant resolve_readout_variant(
    const readout_variant requested, const platform_profile profile
) {
    return readout_variant_available(requested, profile)
        ? requested
        : readout_variant::strip;
}

namespace {
    QFont
    face(const QString& family, const int pixels, const int weight = 400) {
        QFont font(family);
        font.setPixelSize(std::max(1, pixels));
        font.setWeight(static_cast<QFont::Weight>(weight));
        return font;
    }

    constexpr QChar dash(0x2014);
} // namespace

// One item, drawn by hand so labels, figures and units share a baseline and
// labels can elide without losing their accessible text. The list variant's
// value and detail are plain-text labels instead, so they wrap and can be
// selected.
class readout_cell final : public QWidget {
public:
    explicit readout_cell(readout_group* group)
        : QWidget(group)
        , group_(group) {
        setFocusPolicy(Qt::TabFocus);
    }

    void set_item(const readout_item& item) {
        if (initialized_ && item_ == item)
            return;
        item_ = item;
        restyle();
        initialized_ = true;
    }

    // The widget that takes keyboard focus for this item.
    [[nodiscard]] QWidget* focus_widget() {
        return selectable_text() ? static_cast<QWidget*>(value_label_)
                                 : static_cast<QWidget*>(this);
    }

    [[nodiscard]] QString shown_value() const {
        if (loading())
            return {};
        const QString unit = unit_text();
        return unit.isEmpty() ? value_text() : value_text() + u' ' + unit;
    }

    [[nodiscard]] QString shown_detail() const {
        return shows_detail() ? item_.detail : QString();
    }

    void restyle() {
        const material_tokens& t = group_->tokens();
        const qreal m = type_scale(group_->profile());
        switch (group_->variant()) {
        case readout_variant::strip:
            label_font_ = face(t.mono_family, qRound(10.5 * m));
            label_font_.setLetterSpacing(
                QFont::AbsoluteSpacing, 0.14 * label_font_.pixelSize()
            );
            value_font_ = face(t.mono_family, qRound(16 * m), 600);
            break;
        case readout_variant::tiles:
            label_font_ = face(t.font_family, qRound(12 * m));
            value_font_ = face(t.mono_family, qRound(24 * m), 600);
            break;
        case readout_variant::list:
            label_font_ = face(t.font_family, qRound(13 * m));
            // Sentences read better unbolded than a short figure.
            value_font_ = face(
                t.mono_family, qRound(13 * m),
                item_.value.contains(u'\n') ? 400 : 600
            );
            break;
        }
        unit_font_ = face(t.mono_family, qRound(11 * m));
        detail_font_ = face(t.font_family, qRound(11.5 * m));
        if (group_->presentation_material() == material::system) {
            label_font_ = group_->font();
            value_font_ = group_->font();
            value_font_.setFamily(t.mono_family);
            value_font_.setWeight(
                group_->variant() == readout_variant::list
                        && item_.value.contains(u'\n')
                    ? QFont::Normal
                    : QFont::DemiBold
            );
            unit_font_ = group_->font();
            detail_font_ = group_->font();
        }
        // Upper-cased text, not a font capitalization, so measuring, eliding
        // and drawing agree.
        shown_label_ = group_->variant() == readout_variant::strip
            ? item_.label.toUpper()
            : item_.label;
        restyle_texts();
        update_accessibility();
        update();
    }

    // Places the list variant's text labels for the current width.
    void place_texts() {
        if (!value_label_ || group_->variant() != readout_variant::list)
            return;
        const int inner = std::max(1, width() - 2 * pad_h());
        int y = pad_v();
        if (stacked(width())) {
            if (labels())
                y += caption_height(width()) + 2;
            const int h = value_label_->heightForWidth(inner);
            value_label_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
            value_label_->setGeometry(visual(QRect(pad_h(), y, inner, h)));
            y += h;
        } else {
            // All the room after the label, so a wrapping label never
            // breaks a value that was measured to fit.
            const QFontMetrics fm(text_font());
            const int lead = labels() ? label_advance() + label_gap() : 0;
            const int w = std::max(1, inner - lead);
            const int top = pad_v() + line_ascent() - fm.ascent();
            value_label_->setAlignment(Qt::AlignRight | Qt::AlignTop);
            value_label_->setGeometry(
                visual(QRect(width() - pad_h() - w, top, w, fm.height() + 1))
            );
            y = pad_v() + line_ascent() + line_descent();
        }
        if (detail_label_->isVisibleTo(this))
            detail_label_->setGeometry(visual(QRect(
                pad_h(), y + 2, inner, detail_label_->heightForWidth(inner)
            )));
    }

    void set_leading_separator(const bool on) {
        if (leading_separator_ != on) {
            leading_separator_ = on;
            update();
        }
    }

    void set_trailing_rule(const bool on) {
        if (trailing_rule_ != on) {
            trailing_rule_ = on;
            update();
        }
    }

    [[nodiscard]] int natural_width() const {
        return chrome_width() + (labels() ? label_advance() + label_gap() : 0);
    }

    [[nodiscard]] int minimum_width() const {
        if (!labels())
            return chrome_width();
        const QFontMetrics fm(label_font_);
        // Below about eight characters a label stops reading as one; the
        // strip wraps to another row instead.
        const int shortest = fm.horizontalAdvance(shown_label_.left(8))
            + fm.horizontalAdvance(QChar(0x2026));
        return chrome_width() + std::min(label_advance(), shortest)
            + label_gap();
    }

    [[nodiscard]] int height_for(const int width) const {
        switch (group_->variant()) {
        case readout_variant::strip:
            return 2 * pad_v() + line_ascent() + line_descent();
        case readout_variant::tiles: {
            const int inner = std::max(1, width - 2 * pad_h());
            int h = 2 * pad_v() + value_line_height();
            if (labels())
                h += wrapped_height(label_font_, item_.label, inner) + gap();
            if (shows_detail())
                h += wrapped_height(detail_font_, item_.detail, inner) + gap();
            return h;
        }
        case readout_variant::list: {
            const int inner = std::max(1, width - 2 * pad_h());
            int h = 2 * pad_v();
            if (stacked(width))
                h += (labels() ? caption_height(width) + 2 : 0)
                    + (value_label_
                           ? value_label_->heightForWidth(inner)
                           : wrapped_height(value_font_, shown_value(), inner));
            else
                h += line_ascent() + line_descent();
            if (shows_detail())
                h += 2
                    + (detail_label_
                           ? detail_label_->heightForWidth(inner)
                           : wrapped_height(detail_font_, item_.detail, inner));
            return h;
        }
        }
        return 0;
    }

    // The label is visible but drawn shortened at the current width. A list
    // value that leaves its label no room wraps below it instead.
    [[nodiscard]] bool elided() const {
        if (!labels() || group_->variant() == readout_variant::tiles)
            return false;
        // A list label that leaves its value no room wraps above it.
        if (group_->variant() == readout_variant::list)
            return false;
        return label_room(width()) < label_advance();
    }

    void update_accessibility() {
        QString spoken;
        if (loading())
            spoken = readout_group::tr("loading");
        else if (!item_.available)
            spoken = item_.detail.isEmpty()
                ? readout_group::tr("unavailable")
                : readout_group::tr("unavailable, %1").arg(item_.detail);
        else {
            spoken = item_.unit.isEmpty() ? item_.value
                                          : item_.value + u' ' + item_.unit;
            if (freshness() == readout_freshness::stale)
                spoken = readout_group::tr("%1, stale").arg(spoken);
        }
        const QString name
            = item_.label.isEmpty() ? spoken : item_.label + u": " + spoken;
        const QString description = item_.available ? item_.detail : QString();
        for (QWidget* target : { static_cast<QWidget*>(this),
                                 static_cast<QWidget*>(value_label_) }) {
            if (!target)
                continue;
            target->setAccessibleName(name);
            target->setAccessibleDescription(description);
        }
        setToolTip(!labels() || elided() ? item_.label : QString());
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        place_texts();
        update_accessibility();
    }

    bool eventFilter(QObject* watched, QEvent* event) override {
        // The focus ring belongs to the item, also when its text has focus.
        if (watched == value_label_
            && (event->type() == QEvent::FocusIn
                || event->type() == QEvent::FocusOut))
            update();
        return QWidget::eventFilter(watched, event);
    }

    void focusInEvent(QFocusEvent* event) override {
        QWidget::focusInEvent(event);
        update();
    }

    void focusOutEvent(QFocusEvent* event) override {
        QWidget::focusOutEvent(event);
        update();
    }

    void paintEvent(QPaintEvent*) override {
        const material_tokens& t = group_->tokens();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setLayoutDirection(layoutDirection());
        const readout_variant variant = group_->variant();
        const QColor line = group_->shade(t.line);
        const bool stale = freshness() == readout_freshness::stale;

        if (variant == readout_variant::tiles) {
            QPen pen(
                item_.available ? line : absent_color(), 1,
                stale ? Qt::DashLine : Qt::SolidLine
            );
            p.setPen(pen);
            p.setBrush(group_->shade(t.panel));
            p.drawRoundedRect(
                QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), t.radius,
                t.radius
            );
        } else if (variant == readout_variant::strip && leading_separator_) {
            p.fillRect(visual(QRect(0, 0, 1, height())), line);
        } else if (variant == readout_variant::list && trailing_rule_) {
            p.fillRect(QRect(0, height() - 1, width(), 1), line);
        }

        // A value older than its group (the group is not itself stale) gets
        // a dashed leading edge: a shape, not colour alone.
        if (stale && group_->freshness() != readout_freshness::stale
            && variant != readout_variant::tiles) {
            QPen pen(group_->shade(t.warning), 2, Qt::DashLine);
            p.setPen(pen);
            const int x = isRightToLeft() ? width() - 2 : 1;
            p.drawLine(QPoint(x, 3), QPoint(x, height() - 4));
        }

        switch (variant) {
        case readout_variant::strip:
            paint_strip(p);
            break;
        case readout_variant::tiles:
            paint_tile(p);
            break;
        case readout_variant::list:
            paint_list(p);
            break;
        }

        if (hasFocus() || (value_label_ && value_label_->hasFocus())) {
            p.setPen(QPen(t.focus, 2));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(
                QRectF(rect()).adjusted(1, 1, -1, -1), t.radius, t.radius
            );
        }
    }

private:
    [[nodiscard]] qreal scale() const {
        return group_->variant() == readout_variant::list
            ? 1.0
            : type_scale(group_->profile());
    }

    [[nodiscard]] int px(const qreal value) const {
        return qRound(value * scale());
    }

    [[nodiscard]] int pad_h() const {
        switch (group_->variant()) {
        case readout_variant::strip:
        case readout_variant::tiles:
            return px(14);
        case readout_variant::list:
            return 4;
        }
        return 0;
    }

    [[nodiscard]] int pad_v() const {
        switch (group_->variant()) {
        case readout_variant::strip:
            return px(6);
        case readout_variant::tiles:
            return px(12);
        case readout_variant::list:
            return 7;
        }
        return 0;
    }

    [[nodiscard]] int gap() const { return px(4); }

    [[nodiscard]] int label_gap() const {
        switch (group_->variant()) {
        case readout_variant::strip:
            return px(8);
        case readout_variant::tiles:
            return 0;
        case readout_variant::list:
            return 16;
        }
        return 0;
    }

    [[nodiscard]] bool labels() const {
        return group_->labels_visible() && !item_.label.isEmpty();
    }

    [[nodiscard]] readout_freshness freshness() const {
        return item_.freshness.value_or(group_->freshness());
    }

    [[nodiscard]] bool loading() const {
        return freshness() == readout_freshness::loading;
    }

    [[nodiscard]] bool selectable_text() const {
        return value_label_ && group_->variant() == readout_variant::list
            && group_->text_selectable();
    }

    // Height of a stacked list label, wrapped to the row at @p width.
    [[nodiscard]] int caption_height(const int width) const {
        return wrapped_height(
            label_font_, shown_label_, std::max(1, width - 2 * pad_h())
        );
    }

    // The face the list's value text really uses: a host style sheet may
    // still set fonts on System, so measure the label, not the request.
    [[nodiscard]] QFont text_font() const {
        if (!value_label_ || group_->variant() != readout_variant::list)
            return value_font_;
        value_label_->ensurePolished();
        return value_label_->font();
    }

    [[nodiscard]] int value_advance() const {
        // One pixel of slack against rounding in the label's own layout.
        return QFontMetrics(text_font()).horizontalAdvance(shown_value()) + 1;
    }

    // The list value wraps below its label: it has several lines or does not
    // fit beside the full label.
    [[nodiscard]] bool stacked(const int width) const {
        if (group_->variant() != readout_variant::list || loading())
            return false;
        if (shown_value().contains(u'\n'))
            return true;
        const int inner = std::max(1, width - 2 * pad_h());
        return (labels() ? label_advance() + label_gap() : 0) + value_advance()
            > inner;
    }

    // Value and detail labels of the list variant: plain text, wrapping,
    // selectable when the group asks, coloured like the painted values. The
    // kits colour them with their own style sheet so a host's window style
    // sheet cannot repaint a tone.
    void restyle_texts() {
        if (group_->variant() != readout_variant::list) {
            if (value_label_) {
                value_label_->hide();
                detail_label_->hide();
            }
            setFocusPolicy(Qt::TabFocus);
            return;
        }
        if (!value_label_) {
            value_label_ = new QLabel(this);
            detail_label_ = new QLabel(this);
            for (QLabel* text : { value_label_, detail_label_ }) {
                text->setTextFormat(Qt::PlainText);
                text->setWordWrap(true);
            }
            value_label_->installEventFilter(this);
        }
        const material_tokens& t = group_->tokens();
        const bool selectable = group_->text_selectable();
        const bool system = group_->presentation_material() == material::system;
        const auto paint = [&](QLabel* text, const QColor& color,
                               const QFont& font) {
            QPalette palette = text->palette();
            palette.setColor(QPalette::WindowText, color);
            text->setPalette(palette);
            text->setFont(font);
            // The kits also name their face, so a window style sheet's
            // `QWidget { font-… }` cannot replace it.
            text->setStyleSheet(
                system ? QString()
                       : QStringLiteral(
                             "QLabel { color: %1; background: transparent; "
                             "selection-background-color: %2; "
                             "selection-color: %3; font-family: \"%4\"; "
                             "font-size: %5px; font-weight: %6; }"
                         )
                             .arg(
                                 color.name(), t.focus.name(),
                                 t.on_primary.name(), font.family()
                             )
                             .arg(font.pixelSize())
                             .arg(font.weight())
            );
            text->setTextInteractionFlags(
                selectable
                    ? Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard
                    : Qt::NoTextInteraction
            );
            text->setAttribute(Qt::WA_TransparentForMouseEvents, !selectable);
        };
        if (value_label_->text() != shown_value())
            value_label_->setText(shown_value());
        paint(value_label_, value_color(), value_font_);
        value_label_->setFocusPolicy(
            selectable ? Qt::StrongFocus : Qt::NoFocus
        );
        value_label_->setVisible(!loading());
        if (detail_label_->text() != item_.detail)
            detail_label_->setText(item_.detail);
        paint(
            detail_label_,
            item_.available ? group_->shade(t.muted) : absent_color(),
            detail_font_
        );
        detail_label_->setFocusPolicy(Qt::NoFocus);
        detail_label_->setVisible(shows_detail());
        setFocusPolicy(selectable ? Qt::NoFocus : Qt::TabFocus);
        place_texts();
    }

    [[nodiscard]] bool shows_detail() const {
        if (item_.detail.isEmpty() || loading())
            return false;
        if (!item_.available)
            return true;
        return group_->density() == readout_density::detailed
            && group_->variant() != readout_variant::strip;
    }

    [[nodiscard]] QString value_text() const {
        return item_.available ? item_.value : QString(dash);
    }

    [[nodiscard]] QString unit_text() const {
        return item_.available ? item_.unit : QString();
    }

    [[nodiscard]] QSize skeleton() const {
        return group_->variant() == readout_variant::tiles
            ? QSize(px(64), px(20))
            : QSize(px(42), px(12));
    }

    [[nodiscard]] int value_block_width() const {
        if (loading())
            return skeleton().width();
        if (group_->variant() == readout_variant::list)
            return value_advance();
        const QString unit = unit_text();
        int w = QFontMetrics(value_font_).horizontalAdvance(value_text());
        if (!unit.isEmpty())
            w += unit_gap() + QFontMetrics(unit_font_).horizontalAdvance(unit);
        return w;
    }

    [[nodiscard]] int unit_gap() const {
        return group_->variant() == readout_variant::tiles ? 5 : 4;
    }

    [[nodiscard]] int strip_detail_width() const {
        if (group_->variant() != readout_variant::strip || !shows_detail())
            return 0;
        return px(8)
            + QFontMetrics(detail_font_).horizontalAdvance(item_.detail);
    }

    // Everything but the label.
    [[nodiscard]] int chrome_width() const {
        switch (group_->variant()) {
        case readout_variant::strip:
            return 2 * pad_h() + value_block_width() + strip_detail_width();
        case readout_variant::tiles:
        case readout_variant::list:
            return 2 * pad_h() + value_block_width();
        }
        return 0;
    }

    [[nodiscard]] int label_advance() const {
        return QFontMetrics(label_font_).horizontalAdvance(shown_label_);
    }

    [[nodiscard]] int label_room(const int width) const {
        return std::max(0, width - chrome_width() - label_gap());
    }

    [[nodiscard]] int line_ascent() const {
        int a = std::max(
            QFontMetrics(value_font_).ascent(),
            QFontMetrics(unit_font_).ascent()
        );
        if (labels())
            a = std::max(a, QFontMetrics(label_font_).ascent());
        if (group_->variant() == readout_variant::strip && shows_detail())
            a = std::max(a, QFontMetrics(detail_font_).ascent());
        return a;
    }

    [[nodiscard]] int line_descent() const {
        int d = std::max(
            QFontMetrics(value_font_).descent(),
            QFontMetrics(unit_font_).descent()
        );
        if (labels())
            d = std::max(d, QFontMetrics(label_font_).descent());
        if (group_->variant() == readout_variant::strip && shows_detail())
            d = std::max(d, QFontMetrics(detail_font_).descent());
        return d;
    }

    [[nodiscard]] int value_line_height() const {
        const QFontMetrics fm(value_font_);
        return std::max(fm.ascent() + fm.descent(), skeleton().height());
    }

    [[nodiscard]] static int
    wrapped_height(const QFont& font, const QString& text, const int width) {
        return QFontMetrics(font)
            .boundingRect(QRect(0, 0, width, 100000), Qt::TextWordWrap, text)
            .height();
    }

    [[nodiscard]] QRect visual(const QRect& logical) const {
        return QStyle::visualRect(layoutDirection(), rect(), logical);
    }

    // Leading, top-aligned text flags plus @p extra.
    [[nodiscard]] int leading(const Qt::TextFlag extra) const {
        return static_cast<int>(
                   QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft)
                       .toInt()
               )
            | Qt::AlignTop | extra;
    }

    // A missing observation is not a failure: its dash and reason are muted
    // unless the host itself marks the item negative.
    [[nodiscard]] QColor absent_color() const {
        const material_tokens& t = group_->tokens();
        return group_->shade(
            item_.tone == readout_tone::negative ? t.negative : t.muted
        );
    }

    [[nodiscard]] QColor value_color() const {
        const material_tokens& t = group_->tokens();
        if (!item_.available)
            return absent_color();
        if (freshness() == readout_freshness::stale)
            return group_->shade(t.muted);
        switch (item_.tone) {
        case readout_tone::accent:
            return group_->shade(t.accent);
        case readout_tone::negative:
            return group_->shade(t.negative);
        case readout_tone::warning:
            return group_->shade(t.warning);
        case readout_tone::normal:
            break;
        }
        return group_->shade(t.text);
    }

    // Draws one run with its logical left edge at @p x on @p baseline.
    void
    run(QPainter& p, const QFont& font, const QColor& color, const int x,
        const int baseline, const int width, const QString& text) const {
        const QFontMetrics fm(font);
        p.setFont(font);
        p.setPen(color);
        const QRect box = visual(
            QRect(x, baseline - fm.ascent(), width, fm.ascent() + fm.descent())
        );
        p.drawText(box, leading(Qt::TextSingleLine), text);
    }

    // Value, unit (or the loading skeleton) from @p x; returns the end.
    int paint_value(QPainter& p, int x, const int baseline) const {
        const material_tokens& t = group_->tokens();
        if (loading()) {
            const QSize s = skeleton();
            const int top = baseline - s.height();
            QColor fill = group_->shade(t.line);
            fill.setAlphaF(fill.alphaF() * 0.55f);
            p.setPen(Qt::NoPen);
            p.setBrush(fill);
            p.drawRoundedRect(visual(QRect(QPoint(x, top), s)), 3, 3);
            return x + s.width();
        }
        const QString value = value_text();
        const int vw = QFontMetrics(value_font_).horizontalAdvance(value);
        run(p, value_font_, value_color(), x, baseline, vw, value);
        x += vw;
        const QString unit = unit_text();
        if (!unit.isEmpty()) {
            x += unit_gap();
            const int uw = QFontMetrics(unit_font_).horizontalAdvance(unit);
            run(p, unit_font_, group_->shade(t.muted), x, baseline, uw, unit);
            x += uw;
        }
        return x;
    }

    void paint_label(
        QPainter& p, const int x, const int baseline, const int room
    ) const {
        const QFontMetrics fm(label_font_);
        const QString text = room >= label_advance()
            ? shown_label_
            : fm.elidedText(shown_label_, Qt::ElideRight, room);
        run(p, label_font_, group_->shade(group_->tokens().muted), x, baseline,
            room, text);
    }

    void paint_strip(QPainter& p) const {
        const int baseline = pad_v() + line_ascent();
        int x = pad_h();
        if (labels()) {
            const int room = std::min(label_advance(), label_room(width()));
            paint_label(p, x, baseline, room);
            x += room + label_gap();
        }
        x = paint_value(p, x, baseline);
        if (shows_detail())
            run(p, detail_font_, absent_color(), x + px(8), baseline,
                QFontMetrics(detail_font_).horizontalAdvance(item_.detail),
                item_.detail);
    }

    void paint_tile(QPainter& p) const {
        const material_tokens& t = group_->tokens();
        const int inner = std::max(1, width() - 2 * pad_h());
        int y = pad_v();
        if (labels()) {
            const int h = wrapped_height(label_font_, item_.label, inner);
            p.setFont(label_font_);
            p.setPen(group_->shade(t.muted));
            p.drawText(
                visual(QRect(pad_h(), y, inner, h)), leading(Qt::TextWordWrap),
                item_.label
            );
            y += h + gap();
        }
        const QFontMetrics fm(value_font_);
        const int line = value_line_height();
        paint_value(
            p, pad_h(),
            y + (line - fm.descent() - fm.ascent()) / 2 + fm.ascent()
        );
        y += line;
        if (shows_detail()) {
            y += gap();
            const int h = wrapped_height(detail_font_, item_.detail, inner);
            p.setFont(detail_font_);
            p.setPen(item_.available ? group_->shade(t.muted) : absent_color());
            p.drawText(
                visual(QRect(pad_h(), y, inner, h)), leading(Qt::TextWordWrap),
                item_.detail
            );
        }
    }

    // The caption only; value and detail are the text labels placed by
    // place_texts(). Loading draws the skeleton where the value goes.
    void paint_list(QPainter& p) const {
        const int inner = std::max(1, width() - 2 * pad_h());
        if (stacked(width())) {
            // Above its value the label has the full row and wraps.
            if (labels()) {
                p.setFont(label_font_);
                p.setPen(group_->shade(group_->tokens().muted));
                p.drawText(
                    visual(
                        QRect(pad_h(), pad_v(), inner, caption_height(width()))
                    ),
                    leading(Qt::TextWordWrap), shown_label_
                );
            }
            return;
        }
        const int baseline = pad_v() + line_ascent();
        if (labels())
            paint_label(
                p, pad_h(), baseline,
                std::min(label_advance(), label_room(width()))
            );
        if (loading())
            paint_value(p, width() - pad_h() - skeleton().width(), baseline);
    }

    readout_group* group_;
    QLabel* value_label_ = nullptr;
    QLabel* detail_label_ = nullptr;
    readout_item item_;
    QString shown_label_;
    QFont label_font_;
    QFont value_font_;
    QFont unit_font_;
    QFont detail_font_;
    bool leading_separator_ = false;
    bool trailing_rule_ = false;
    bool initialized_ = false;
};

namespace {
    QAccessibleInterface*
    accessible_factory(const QString& key, QObject* object) {
        auto* widget = qobject_cast<QWidget*>(object);
        if (!widget)
            return nullptr;
        if (key == QLatin1String("shared_ui::qt::readout_group"))
            return new QAccessibleWidget(widget, QAccessible::Grouping);
        if (dynamic_cast<readout_cell*>(widget))
            return new QAccessibleWidget(widget, QAccessible::StaticText);
        return nullptr;
    }

}

namespace {
    // The stale tag sits over the frame's top edge, above the cells.
    class stale_tag final : public QWidget {
    public:
        explicit stale_tag(readout_group* group)
            : QWidget(group)
            , group_(group) {
            setAttribute(Qt::WA_TransparentForMouseEvents);
        }

        void set_text(const QString& text) {
            text_ = text;
            font_ = face(group_->tokens().mono_family, 10);
            font_.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
            const QFontMetrics fm(font_);
            resize(fm.horizontalAdvance(text_) + 16, fm.height() + 4);
            update();
        }

    protected:
        void paintEvent(QPaintEvent*) override {
            const material_tokens& t = group_->tokens();
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(group_->isEnabled() ? t.warning : t.muted, 1));
            p.setBrush(t.surface);
            p.drawRoundedRect(
                QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3
            );
            p.setFont(font_);
            p.drawText(rect(), Qt::AlignCenter, text_);
        }

    private:
        readout_group* group_;
        QString text_;
        QFont font_;
    };

} // namespace

readout_group::readout_group(QWidget* parent)
    : QWidget(parent)
    , empty_text_(tr("No readouts supplied")) {
    static const bool factory_installed
        = (QAccessible::installFactory(accessible_factory), true);
    Q_UNUSED(factory_installed);
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    tag_ = new stale_tag(this);
    tag_->hide();
    refresh();
}

readout_group::~readout_group() = default;

void readout_group::set_items(const QList<readout_item>& items) {
    if (items_ == items)
        return;
    items_ = items;
    rebuild();
}

void readout_group::set_variant(const readout_variant variant) {
    requested_variant_ = variant;
    refresh();
}

readout_variant readout_group::variant() const {
    return resolve_readout_variant(requested_variant_, profile_);
}

void readout_group::set_presentation(
    const material value, const platform_profile profile,
    const material_context& context
) {
    material_ = value;
    profile_ = profile;
    context_ = context;
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    refresh();
}

material readout_group::presentation_material() const {
    return resolve_material(material_, profile_);
}

void readout_group::set_labels_visible(const bool visible) {
    labels_visible_ = visible;
    refresh();
}

void readout_group::set_density(const readout_density density) {
    density_ = density;
    refresh();
}

void readout_group::set_freshness(
    const readout_freshness freshness, const QString& stale_note
) {
    freshness_ = freshness;
    stale_note_ = stale_note;
    refresh();
}

void readout_group::set_empty_text(const QString& text) {
    empty_text_ = text;
    refresh();
}

void readout_group::set_group_name(const QString& name) {
    group_name_ = name;
    setAccessibleName(group_name_.isEmpty() ? title_ : group_name_);
}

void readout_group::set_title(const QString& title) {
    title_ = title;
    setAccessibleName(group_name_.isEmpty() ? title_ : group_name_);
    refresh();
}

void readout_group::set_text_selectable(const bool selectable) {
    selectable_ = selectable;
    refresh();
}

QList<QWidget*> readout_group::item_widgets() const {
    QList<QWidget*> widgets;
    for (readout_cell* cell : cells_)
        widgets.append(cell->focus_widget());
    return widgets;
}

QString readout_group::shown_value(const qsizetype index) const {
    return index >= 0 && index < cells_.size() ? cells_[index]->shown_value()
                                               : QString();
}

QString readout_group::shown_detail(const qsizetype index) const {
    return index >= 0 && index < cells_.size() ? cells_[index]->shown_detail()
                                               : QString();
}

int readout_group::elided_label_count() const {
    return static_cast<int>(std::count_if(
        cells_.begin(), cells_.end(),
        [](const readout_cell* cell) { return cell->elided(); }
    ));
}

void readout_group::rebuild() {
    while (cells_.size() > items_.size())
        delete cells_.takeLast();
    while (cells_.size() < items_.size()) {
        auto* cell = new readout_cell(this);
        cell->show();
        cells_.append(cell);
    }
    for (qsizetype i = 0; i < items_.size(); ++i)
        cells_[i]->set_item(items_[i]);
    refresh(false);
}

void readout_group::refresh(const bool restyle_cells) {
    QWidget* previous = nullptr;
    for (readout_cell* cell : cells_) {
        if (restyle_cells)
            cell->restyle();
        // Focus moves between items in their order, whichever widget of an
        // item takes it.
        if (previous)
            setTabOrder(previous, cell->focus_widget());
        previous = cell->focus_widget();
    }
    auto* tag = dynamic_cast<stale_tag*>(tag_);
    const bool tagged
        = freshness_ == readout_freshness::stale && !items_.isEmpty();
    tag->set_text(tag_text());
    tag->setVisible(tagged);
    tag->raise();
    setAccessibleDescription(
        freshness_ == readout_freshness::stale ? tag_text() : QString()
    );
    updateGeometry();
    (void)arrange(width(), true);
    update();
    emit presentation_changed();
}

QString readout_group::tag_text() const {
    const QString word = tr("STALE");
    return stale_note_.isEmpty() ? word : word + u" · " + stale_note_;
}

QColor readout_group::shade(const QColor& color) const {
    if (isEnabled())
        return color;
    return mix_colors(
        flatten(color, flatten(tokens_.panel, tokens_.surface)),
        flatten(tokens_.surface, QColor(Qt::white)), 0.55
    );
}

int readout_group::tag_height() const {
    return tag_ && freshness_ == readout_freshness::stale && !items_.isEmpty()
        ? tag_->height()
        : 0;
}

QFont readout_group::title_font() const {
    if (presentation_material() == material::system) {
        QFont bold = font();
        bold.setWeight(QFont::DemiBold);
        return bold;
    }
    QFont caption
        = face(tokens_.mono_family, qRound(10.5 * type_scale(profile_)), 600);
    caption.setLetterSpacing(
        QFont::AbsoluteSpacing, 0.14 * caption.pixelSize()
    );
    return caption;
}

QString readout_group::shown_title() const {
    return presentation_material() == material::system ? title_
                                                       : title_.toUpper();
}

int readout_group::title_height() const {
    if (title_.isEmpty())
        return 0;
    return QFontMetrics(title_font()).height() + 6;
}

readout_group::frame_metrics readout_group::metrics() const {
    const qreal m = type_scale(profile_);
    const int lift = tag_height() / 2;
    const int heading = title_height();
    if (items_.isEmpty()) {
        const int pad = qRound(18 * m);
        return { pad, pad + heading, pad, pad, 0 };
    }
    switch (variant()) {
    case readout_variant::strip: {
        const int h = 1 + qRound(4 * m);
        const int v = 1 + qRound(6 * m);
        return { h, v + lift + heading, h, v, 6 };
    }
    case readout_variant::tiles:
        return { 0, lift + heading, 0, 0, qRound(10 * m) };
    case readout_variant::list:
        return { 13, 5 + lift + heading, 13, 5, 0 };
    }
    return { 0, 0, 0, 0, 0 };
}

int readout_group::arrange(const int width, const bool apply) const {
    const frame_metrics f = metrics();
    const int inner = std::max(1, width - f.left - f.right);
    const QRect area(f.left, f.top, inner, 1 << 20);
    const auto place = [&](readout_cell* cell, const QRect& logical) {
        cell->setGeometry(QStyle::visualRect(layoutDirection(), area, logical));
    };
    int y = f.top;

    if (items_.isEmpty()) {
        const qreal m = type_scale(profile_);
        const QFont font = face(tokens_.font_family, qRound(13 * m));
        return QFontMetrics(font)
                   .boundingRect(
                       QRect(0, 0, inner, 100000),
                       Qt::TextWordWrap | Qt::AlignHCenter, empty_text_
                   )
                   .height()
            + f.top + f.bottom;
    }

    switch (variant()) {
    case readout_variant::strip: {
        qsizetype first = 0;
        while (first < cells_.size()) {
            qsizetype last = first;
            int minimum = cells_[first]->minimum_width();
            while (last + 1 < cells_.size()
                   && minimum + cells_[last + 1]->minimum_width() <= inner)
                minimum += cells_[++last]->minimum_width();
            int natural = 0;
            for (qsizetype i = first; i <= last; ++i)
                natural += cells_[i]->natural_width();
            const int excess = std::max(0, natural - inner);
            const int slack = natural - minimum;
            int x = f.left;
            int row = 0;
            for (qsizetype i = first; i <= last; ++i) {
                readout_cell* cell = cells_[i];
                int w = cell->natural_width();
                if (excess > 0 && slack > 0)
                    w -= static_cast<int>(
                        static_cast<qint64>(w - cell->minimum_width()) * excess
                            / slack
                        + 1
                    );
                w = std::max(w, cell->minimum_width());
                const int h = cell->height_for(w);
                row = std::max(row, h);
                if (apply) {
                    place(cell, QRect(x, y, w, h));
                    cell->set_leading_separator(i != first);
                }
                x += w;
            }
            y += row;
            first = last + 1;
            if (first < cells_.size())
                y += f.gap;
        }
        break;
    }
    case readout_variant::tiles: {
        // Touch tiles are narrower so a phone still fits two columns.
        const int least = profile_ == platform_profile::android ? 140 : 150;
        const int columns = std::max(1, (inner + f.gap) / (least + f.gap));
        const int tile = (inner - f.gap * (columns - 1)) / columns;
        for (qsizetype first = 0; first < cells_.size(); first += columns) {
            const qsizetype end
                = std::min<qsizetype>(cells_.size(), first + columns);
            int row = 0;
            for (qsizetype i = first; i < end; ++i)
                row = std::max(row, cells_[i]->height_for(tile));
            if (apply)
                for (qsizetype i = first; i < end; ++i) {
                    const int column = static_cast<int>(i - first);
                    place(
                        cells_[i],
                        QRect(f.left + column * (tile + f.gap), y, tile, row)
                    );
                }
            y += row;
            if (end < cells_.size())
                y += f.gap;
        }
        break;
    }
    case readout_variant::list:
        for (qsizetype i = 0; i < cells_.size(); ++i) {
            readout_cell* cell = cells_[i];
            const int h = cell->height_for(inner);
            if (apply) {
                place(cell, QRect(f.left, y, inner, h));
                cell->set_trailing_rule(i + 1 < cells_.size());
            }
            y += h;
        }
        break;
    }

    if (apply)
        if (!tag_->isHidden()) {
            const QRect logical(
                width - 10 - tag_->width(), 0, tag_->width(), tag_->height()
            );
            tag_->move(
                QStyle::visualRect(layoutDirection(), rect(), logical).topLeft()
            );
        }
    return y + f.bottom;
}

QSize readout_group::sizeHint() const {
    const frame_metrics f = metrics();
    int w = 320;
    if (!items_.isEmpty())
        switch (variant()) {
        case readout_variant::strip:
            w = f.left + f.right;
            for (const readout_cell* cell : cells_)
                w += cell->natural_width();
            break;
        case readout_variant::tiles:
            w = static_cast<int>(
                std::min<qsizetype>(4, cells_.size()) * (150 + f.gap)
            );
            break;
        case readout_variant::list:
            w = 360;
            break;
        }
    return { w, heightForWidth(w) };
}

QSize readout_group::minimumSizeHint() const {
    const frame_metrics f = metrics();
    int w = 160;
    if (!items_.isEmpty() && variant() == readout_variant::strip) {
        w = 0;
        for (const readout_cell* cell : cells_)
            w = std::max(w, cell->minimum_width());
        w += f.left + f.right;
    } else if (!items_.isEmpty() && variant() == readout_variant::tiles) {
        w = profile_ == platform_profile::android ? 140 : 150;
    }
    return { w, heightForWidth(w) };
}

int readout_group::heightForWidth(const int width) const {
    return arrange(width, false);
}

void readout_group::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool stale = freshness_ == readout_freshness::stale;
    const QColor line = shade(tokens_.line);
    const qreal r = tokens_.radius;
    const auto paint_title = [&] {
        if (title_.isEmpty())
            return;
        const frame_metrics f = metrics();
        const int heading = title_height();
        const QRect box(
            f.left, f.top - heading, std::max(1, width() - f.left - f.right),
            heading - 6
        );
        p.setFont(title_font());
        p.setPen(shade(
            presentation_material() == material::system ? tokens_.text
                                                        : tokens_.muted
        ));
        p.drawText(
            QStyle::visualRect(layoutDirection(), rect(), box),
            static_cast<int>(
                QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft)
                    .toInt()
            ) | Qt::AlignVCenter
                | Qt::TextSingleLine,
            QFontMetrics(title_font())
                .elidedText(shown_title(), Qt::ElideRight, box.width())
        );
    };
    if (items_.isEmpty()) {
        const qreal m = type_scale(profile_);
        p.setPen(QPen(line, 1, Qt::DashLine));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
        const frame_metrics f = metrics();
        p.setFont(
            presentation_material() == material::system
                ? font()
                : face(tokens_.font_family, qRound(13 * m))
        );
        p.setPen(shade(tokens_.muted));
        p.drawText(
            rect().adjusted(f.left, f.top, -f.right, -f.bottom),
            Qt::AlignCenter | Qt::TextWordWrap, empty_text_
        );
        paint_title();
        return;
    }
    if (variant() != readout_variant::tiles) {
        p.setPen(QPen(line, 1, stale ? Qt::DashLine : Qt::SolidLine));
        p.setBrush(shade(tokens_.panel));
        p.drawRoundedRect(
            QRectF(rect()).adjusted(0.5, 0.5 + tag_height() / 2.0, -0.5, -0.5),
            r, r
        );
    }
    paint_title();
}

void readout_group::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    const int before = elided_label_count();
    (void)arrange(width(), true);
    if (elided_label_count() != before)
        emit presentation_changed();
}

void readout_group::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    switch (event->type()) {
    case QEvent::FontChange:
    case QEvent::StyleChange:
    case QEvent::PaletteChange:
        tokens_ = tokens_for(material_, profile_, palette(), context_);
        refresh();
        break;
    case QEvent::EnabledChange:
    case QEvent::LayoutDirectionChange:
        refresh();
        break;
    default:
        break;
    }
}
} // namespace shared_ui::qt
