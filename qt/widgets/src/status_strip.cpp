#include "shared_ui/qt/status_strip.hpp"
#include "shared_ui/qt/presentation.hpp"

#include <QEvent>
#include <QFontMetricsF>
#include <QLabel>
#include <QLayout>
#include <QPainter>
#include <QProgressBar>
#include <QSlider>
#include <QStyle>
#include <QStyleOptionSlider>

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

namespace shared_ui::qt {
namespace status_strip_detail {
    // Structured figures over a host-provided plain-text/accessibility label.
    class instrument_label final : public QLabel {
    public:
        explicit instrument_label(bool headline, QWidget* parent)
            : QLabel(parent)
            , headline_(headline) { }

        void set_fields(const QList<status_field>& fields) {
            if (fields_ == fields)
                return;
            fields_ = fields;
            updateGeometry();
            update();
        }

        [[nodiscard]] const QList<status_field>& fields() const {
            return fields_;
        }

        void set_instruments(bool enabled) {
            instruments_ = enabled;
            setProperty("instrument_paint", enabled);
            updateGeometry();
            update();
        }

        [[nodiscard]] QSize sizeHint() const override {
            return painting()
                ? QSize(qCeil(natural_width(tight_gap)) + 2, row_height)
                : QLabel::sizeHint();
        }

        [[nodiscard]] QSize minimumSizeHint() const override {
            return painting()
                ? QSize(std::min(sizeHint().width(), 96), row_height)
                : QLabel::minimumSizeHint();
        }

        [[nodiscard]] bool hasHeightForWidth() const override {
            return painting() || QLabel::hasHeightForWidth();
        }

        [[nodiscard]] int heightForWidth(int width) const override {
            return painting() ? arrange(std::max(1, width), nullptr)
                              : QLabel::heightForWidth(width);
        }

    protected:
        void paintEvent(QPaintEvent* event) override {
            if (!painting()) {
                QLabel::paintEvent(event);
                return;
            }
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing, true);
            (void)arrange(std::max(1, width()), &painter);
        }

        void changeEvent(QEvent* event) override {
            QLabel::changeEvent(event);
            if (event->type() == QEvent::FontChange
                || event->type() == QEvent::StyleChange
                || event->type() == QEvent::PaletteChange
                || event->type() == QEvent::LayoutDirectionChange) {
                updateGeometry();
                update();
            }
        }

    private:
        bool headline_;
        bool instruments_ = false;
        QList<status_field> fields_;
        static constexpr int row_height = 30;
        static constexpr qreal natural_gap = 31.0;
        static constexpr qreal tight_gap = 17.0;

        [[nodiscard]] bool painting() const {
            return instruments_ && !fields_.isEmpty();
        }

        struct faces {
            QFont caption;
            QFont value;
            QFont state;
        };

        [[nodiscard]] faces fonts() const {
            const auto m = material_for(*this);
            QFont caption(m.mono_family);
            caption.setPixelSize(10);
            caption.setLetterSpacing(QFont::AbsoluteSpacing, 1.7);
            QFont value = headline_ ? QFont(m.mono_family) : caption;
            if (headline_)
                value.setPixelSize(17);
            QFont state(m.mono_family);
            state.setPixelSize(11);
            state.setLetterSpacing(QFont::AbsoluteSpacing, 1.8);
            return { caption, value, state };
        }

        [[nodiscard]] static qreal
        field_width(const status_field& field, const faces& f) {
            if (field.indicator)
                return QFontMetricsF(f.state).horizontalAdvance(
                           field.value.toUpper()
                       )
                    + 15.0;
            return QFontMetricsF(f.caption).horizontalAdvance(
                       field.caption.toUpper()
                   )
                + 7.0
                + QFontMetricsF(f.value).horizontalAdvance(
                    field.value + field.secondary
                );
        }

        [[nodiscard]] qreal natural_width(qreal gap) const {
            const auto f = fonts();
            qreal result = 0;
            for (qsizetype i = 0; i < fields_.size(); ++i)
                result += field_width(fields_.at(i), f)
                    + (i > 0 && headline_ ? gap : 0);
            return result;
        }

        void draw_field(
            QPainter& painter, const status_field& field, const faces& f,
            const material_tokens& m, int line_height
        ) const {
            const qreal baseline
                = line_height / 2.0 + QFontMetricsF(f.value).capHeight() / 2.0;
            if (field.indicator) {
                QColor ink = status_colors_for(*field.indicator, m).edge;
                if (*field.indicator == status_kind::positive
                    || *field.indicator == status_kind::live)
                    ink = m.success_fill;
                QColor glow = ink;
                glow.setAlphaF(0.35f);
                painter.setPen(Qt::NoPen);
                painter.setBrush(glow);
                painter.drawEllipse(QPointF(3.5, line_height / 2.0), 6.0, 6.0);
                painter.setBrush(ink);
                painter.drawEllipse(QPointF(3.5, line_height / 2.0), 3.5, 3.5);
                painter.setFont(f.state);
                painter.setPen(m.text);
                painter.drawText(
                    QPointF(
                        15.0,
                        line_height / 2.0
                            + QFontMetricsF(f.state).capHeight() / 2.0
                    ),
                    field.value.toUpper()
                );
                return;
            }
            painter.setFont(f.caption);
            painter.setPen(m.quiet);
            const auto caption = field.caption.toUpper();
            painter.drawText(QPointF(0, baseline), caption);
            qreal x = QFontMetricsF(f.caption).horizontalAdvance(caption) + 7.0;
            painter.setFont(f.value);
            painter.setPen(headline_ ? m.card : m.quiet);
            painter.drawText(QPointF(x, baseline), field.value);
            x += QFontMetricsF(f.value).horizontalAdvance(field.value);
            painter.setPen(m.quiet);
            painter.drawText(QPointF(x, baseline), field.secondary);
        }

        // Oversized translated fields wrap without elision. Ordinary fields
        // keep the original caption/value baselines and tighten separators
        // before wrapping.
        [[nodiscard]] int arrange(int width, QPainter* painter) const {
            const auto f = fonts();
            const auto m = material_for(*this);
            const qreal dividers
                = headline_ ? static_cast<qreal>(fields_.size() - 1) : 0;
            const qreal gap = dividers > 0
                ? std::clamp(
                      natural_gap
                          - (natural_width(natural_gap) - width) / dividers,
                      tight_gap, natural_gap
                  )
                : 0;
            const int line_height = natural_width(tight_gap) <= width
                ? this->height()
                : row_height;
            qreal x = 0;
            int y = 0, height = row_height;
            for (const auto& field : fields_) {
                const qreal needed = field_width(field, f);
                qreal separator = x > 0 && headline_ ? gap : 0;
                if (x > 0 && x + separator + needed > width) {
                    y += height;
                    x = 0;
                    height = row_height;
                    separator = 0;
                }
                const int available = std::min(width, qCeil(needed));
                const bool wrap = needed > width;
                const QString text = field.indicator ? field.value.toUpper()
                                                     : field.caption.toUpper()
                        + u' ' + field.value + field.secondary;
                const QFont font = field.indicator ? f.state : f.value;
                const int flags = Qt::TextWordWrap | Qt::TextWrapAnywhere;
                const int field_height = wrap
                    ? std::max(
                          row_height,
                          QFontMetrics(font)
                                  .boundingRect(
                                      QRect(0, 0, available, 0), flags, text
                                  )
                                  .height()
                              + 6
                      )
                    : row_height;
                height = std::max(height, field_height);
                if (painter) {
                    if (separator > 0) {
                        QColor divider = m.accent;
                        divider.setAlphaF(0.22f);
                        const qreal center = x + (separator - 1) / 2;
                        const qreal left = layoutDirection() == Qt::RightToLeft
                            ? width - center - 1
                            : center;
                        painter->fillRect(
                            QRectF(
                                left, y + line_height / 2.0 - 10.0, 1.0, 20.0
                            ),
                            divider
                        );
                    }
                    const qreal logical_x = x + separator;
                    const qreal visual_x = layoutDirection() == Qt::RightToLeft
                        ? width - logical_x - available
                        : logical_x;
                    painter->save();
                    painter->translate(visual_x, y);
                    if (wrap) {
                        painter->setFont(font);
                        painter->setPen(m.text);
                        painter->drawText(
                            QRect(0, 3, available, field_height - 6), flags,
                            text
                        );
                    } else {
                        draw_field(*painter, field, f, m, line_height);
                    }
                    painter->restore();
                }
                x += separator + needed;
            }
            return y + height;
        }
    };

    // D-HUD-1's ticked speed tape: the same slider, painted as a bar row.
    class tape_slider final : public QSlider {
    public:
        explicit tape_slider(QWidget* parent)
            : QSlider(Qt::Horizontal, parent) { }

        void set_tape(bool enabled) {
            tape = enabled;
            updateGeometry();
            update();
        }

        [[nodiscard]] QSize sizeHint() const override {
            return tape ? QSize(96, 26) : QSlider::sizeHint();
        }

        [[nodiscard]] QSize minimumSizeHint() const override {
            return tape ? QSize(minimumWidth(), 26)
                        : QSlider::minimumSizeHint();
        }

    protected:
        void paintEvent(QPaintEvent* event) override {
            if (!tape) {
                QSlider::paintEvent(event);
                return;
            }
            const shared_ui::qt::material_tokens m = material_for(*this);
            QPainter painter(this);
            constexpr int bars = 10;
            constexpr qreal gap = 3.0;
            const QRectF area = QRectF(rect()).adjusted(1.0, 2.0, -1.0, -2.0);
            const qreal bar_width = (area.width() - gap * (bars - 1)) / bars;
            const qreal span
                = std::max(1.0, static_cast<qreal>(maximum()) - minimum());
            const qreal fraction
                = (static_cast<qreal>(value()) - minimum()) / span;
            const int lit = static_cast<int>(std::round(fraction * (bars - 1)));
            QColor unlit = m.card;
            unlit.setAlphaF(isEnabled() ? 0.14f : 0.07f);
            QColor trail = m.accent;
            trail.setAlphaF(isEnabled() ? 0.75f : 0.3f);
            static constexpr std::array<qreal, 4> heights { 6.0, 9.0, 6.0,
                                                            12.0 };
            QStyleOptionSlider option;
            initStyleOption(&option);
            for (int i = 0; i < bars; ++i) {
                const qreal h = heights.at(static_cast<std::size_t>(i % 4))
                    * area.height() / 14.0;
                QRectF bar(
                    area.left() + i * (bar_width + gap), area.bottom() - h,
                    bar_width, h
                );
                if (option.upsideDown)
                    bar.moveLeft(width() - bar.right());
                painter.fillRect(
                    bar,
                    i == lit ? (isEnabled() ? m.accent : trail)
                             : (i < lit ? trail : unlit)
                );
            }
            if (hasFocus()) {
                painter.setPen(QPen(m.accent, 1.0, Qt::DashLine));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
            }
        }

    private:
        bool tape = false;
    };

    // Measure and place using the same width, including before the native
    // status bar assigns geometry. Changing a box/grid direction in resizeEvent
    // is too late: its old height-for-width can already have enlarged the main
    // window.
    class status_layout final : public QLayout {
    public:
        explicit status_layout(QWidget* parent)
            : QLayout(parent) {
            setContentsMargins(0, 0, 0, 0);
            setSpacing(8);
        }

        ~status_layout() override {
            while (auto* item = takeAt(0))
                delete item;
        }

        void addItem(QLayoutItem* item) override { fields.append(item); }

        [[nodiscard]] int count() const override {
            return static_cast<int>(fields.size());
        }

        [[nodiscard]] QLayoutItem* itemAt(int index) const override {
            return fields.value(index);
        }

        QLayoutItem* takeAt(int index) override {
            return index >= 0 && index < count() ? fields.takeAt(index)
                                                 : nullptr;
        }

        [[nodiscard]] Qt::Orientations expandingDirections() const override {
            return Qt::Horizontal;
        }

        [[nodiscard]] bool hasHeightForWidth() const override { return true; }

        [[nodiscard]] int heightForWidth(int width) const override {
            return arrange(QRect(0, 0, width, 0), false);
        }

        [[nodiscard]] QSize sizeHint() const override {
            int width = 0;
            for (int i = 0; i < count(); ++i)
                if (visible(i))
                    width += preferred_width(i) + (width ? spacing() : 0);
            width += contentsMargins().left() + contentsMargins().right();
            return { width, heightForWidth(width) };
        }

        [[nodiscard]] QSize minimumSize() const override {
            // Narrow composition: status, control readout + slider, progress +
            // clock.
            const auto minimum_width = [this](int i) {
                return visible(i) ? itemAt(i)->minimumSize().width() : 0;
            };
            const auto pair_width = [&](int first, int second) {
                return minimum_width(first) + minimum_width(second)
                    + (visible(first) && visible(second) ? spacing() : 0);
            };
            int height = 0;
            for (const auto* item : fields)
                if (!item->isEmpty())
                    height = std::max(height, item->minimumSize().height());
            const auto margins = contentsMargins();
            return QSize(
                std::max(
                    { minimum_width(0), pair_width(2, 3), pair_width(1, 4) }
                ) + margins.left()
                    + margins.right(),
                height + margins.top() + margins.bottom()
            );
        }

        void setGeometry(const QRect& rect) override {
            QLayout::setGeometry(rect);
            (void)arrange(rect, true);
        }

    private:
        // Field order: status, progress, control readout, slider, trailing
        // label.
        QList<QLayoutItem*> fields;

        [[nodiscard]] bool visible(int index) const {
            return itemAt(index) && !itemAt(index)->isEmpty();
        }

        [[nodiscard]] int preferred_width(int index) const {
            auto* item = itemAt(index);
            int width = item->sizeHint().width();
            // Fractional advances (e.g. styled monospace) must not wrap a label
            // that was measured as fitting.
            if (auto* label = qobject_cast<QLabel*>(item->widget());
                label && !label->property("instrument_paint").toBool())
                width = static_cast<int>(
                            std::ceil(QFontMetricsF(label->font())
                                          .horizontalAdvance(label->text()))
                        )
                    + 2;
            return std::clamp(
                width, item->minimumSize().width(), item->maximumSize().width()
            );
        }

        [[nodiscard]] int arrange(const QRect& bounds, bool place) const {
            const auto margins = contentsMargins();
            const auto rect = bounds.marginsRemoved(margins);
            const int width = std::max(0, rect.width());
            int controls_width = 0;
            for (int i = 1; i < count(); ++i)
                if (visible(i))
                    controls_width += preferred_width(i)
                        + (controls_width ? spacing() : 0);
            const bool separate_status = visible(0)
                && preferred_width(0) + controls_width + spacing() > width;
            const bool wrap_controls = controls_width > width;
            int y = rect.y();
            // The expanding field takes remaining space; all other fields
            // retain their preferred width. A long readout wraps alongside the
            // slider.
            const auto put_row = [&](std::initializer_list<int> indexes,
                                     int expanding) {
                QList<int> row;
                int fixed_width = 0;
                for (const int i : indexes) {
                    if (!visible(i))
                        continue;
                    row.append(i);
                    if (i != expanding)
                        fixed_width += preferred_width(i);
                }
                if (row.isEmpty())
                    return;
                fixed_width += (static_cast<int>(row.size()) - 1) * spacing();
                int row_height = 0;
                for (const int i : row) {
                    auto* item = itemAt(i);
                    const int item_width = i == expanding
                        ? std::max(0, width - fixed_width)
                        : preferred_width(i);
                    const int height = item->hasHeightForWidth()
                        ? item->heightForWidth(item_width)
                        : item->sizeHint().height();
                    row_height = std::max(
                        row_height,
                        std::max(item->minimumSize().height(), height)
                    );
                }
                if (place) {
                    int x = rect.x();
                    for (const int i : row) {
                        const int item_width = i == expanding
                            ? std::max(0, width - fixed_width)
                            : preferred_width(i);
                        itemAt(i)->setGeometry(
                            QStyle::visualRect(
                                parentWidget()->layoutDirection(), rect,
                                QRect(x, y, item_width, row_height)
                            )
                        );
                        x += item_width + spacing();
                    }
                }
                y += row_height + spacing();
            };
            if (!separate_status && !wrap_controls) {
                put_row({ 0, 1, 2, 3, 4 }, 0);
            } else {
                put_row({ 0 }, 0);
                if (wrap_controls) {
                    put_row({ 2, 3 }, 2);
                    put_row({ 1, 4 }, -1);
                } else {
                    put_row({ 1, 2, 3, 4 }, -1);
                }
            }
            return std::max(0, y - rect.y() - spacing()) + margins.top()
                + margins.bottom();
        }
    };

} // namespace status_strip_detail

using namespace status_strip_detail;

status_strip::status_strip(QWidget* parent)
    : QFrame(parent)
    , status_(new instrument_label(true, this))
    , readout_(new instrument_label(false, this))
    , trailing_(new QLabel(this))
    , slider_(new tape_slider(this))
    , progress_(new QProgressBar(this)) {
    set_presentation_role(*this, QStringLiteral("instrument-panel"));
    auto* row = new status_layout(this);
    status_->setTextFormat(Qt::PlainText);
    status_->setWordWrap(true);
    readout_->setTextFormat(Qt::PlainText);
    readout_->setWordWrap(true);
    progress_->setTextVisible(false);
    progress_->setMinimumWidth(40);
    progress_->setMaximumWidth(120);
    progress_->hide();
    slider_->setMinimumWidth(96);
    readout_->setBuddy(slider_);
    set_presentation_role(*readout_, QStringLiteral("muted-value"));
    set_presentation_role(*trailing_, QStringLiteral("clock"));
    row->addWidget(status_);
    row->addWidget(progress_);
    row->addWidget(readout_);
    row->addWidget(slider_);
    row->addWidget(trailing_);
}

void status_strip::set_variant(const status_strip_variant variant) {
    variant_ = variant;
    const bool enabled = variant == status_strip_variant::instruments;
    setFrameShape(enabled ? QFrame::StyledPanel : QFrame::NoFrame);
    setFrameShadow(QFrame::Plain);
    auto label_font = font();
    if (enabled)
        label_font.setBold(true);
    status_->setFont(label_font);
    status_->set_instruments(enabled);
    readout_->set_instruments(enabled);
    slider_->set_tape(enabled);
    slider_->setTickPosition(enabled ? QSlider::TicksBelow : QSlider::NoTicks);
    layout()->setContentsMargins(
        enabled ? 14 : 0, enabled ? 7 : 0, enabled ? 14 : 0, enabled ? 7 : 0
    );
    layout()->setSpacing(enabled ? 10 : 8);
    layout()->invalidate();
    updateGeometry();
}

void status_strip::set_status(
    const QString& text, const QList<status_field>& fields
) {
    status_->setText(text);
    status_->set_fields(fields);
}

void status_strip::set_readout(
    const QString& text, const QList<status_field>& fields
) {
    readout_->setText(text);
    readout_->set_fields(fields);
}

const QList<status_field>& status_strip::status_fields() const {
    return status_->fields();
}

const QList<status_field>& status_strip::readout_fields() const {
    return readout_->fields();
}

QLabel* status_strip::status_label() const { return status_; }

QLabel* status_strip::readout_label() const { return readout_; }

QLabel* status_strip::trailing_label() const { return trailing_; }

QSlider* status_strip::control_slider() const { return slider_; }

QProgressBar* status_strip::progress_bar() const { return progress_; }
} // namespace shared_ui::qt
