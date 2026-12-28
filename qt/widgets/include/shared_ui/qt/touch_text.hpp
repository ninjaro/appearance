#ifndef SHARED_UI_QT_TOUCH_TEXT_HPP
#define SHARED_UI_QT_TOUCH_TEXT_HPP

#include <QLabel>

#include <optional>

class QPainter;

namespace shared_ui::qt {

struct touch_tokens;

/// Small uppercase tags and rounded chips.
enum class touch_tag_style {
    solid, // light fill (TRAINING)
    outline, // outlined (LEVEL 1, SHOWS COUNT)
    accent, // accent fill (YOUR ANSWER)
    positive, // RIGHT
    negative, // WRONG
    chip, // rounded chip (2 decks, Lives 2 of 3)
};

[[nodiscard]] QSizeF touch_tag_size(
    const touch_tokens& tokens, const QString& text, touch_tag_style style,
    qreal scale = 1.0
);
/// Paints the tag with its top-left at @p origin; returns its rectangle.
QRectF paint_touch_tag(
    QPainter& painter, const touch_tokens& tokens, const QPointF& origin,
    const QString& text, touch_tag_style style, qreal scale = 1.0
);

class touch_tag final : public QWidget {
    Q_OBJECT
public:
    explicit touch_tag(
        const QString& text = {},
        touch_tag_style style = touch_tag_style::outline,
        QWidget* parent = nullptr
    );
    void set_text(const QString& text);
    void set_style(touch_tag_style style);

    [[nodiscard]] QString text() const { return text_; }

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString text_;
    touch_tag_style style_;
};

enum class touch_type {
    display, // 24 bold display face (sheet titles)
    heading, // 22 bold display face
    title, // 19 semibold display face (top bars)
    lead, // 20 semibold display face (card headlines)
    item, // 17 semibold (deck names)
    item_plain, // 16 regular (navigation rows)
    strong, // 16 semibold
    body, // 15 regular (setting labels)
    small, // 13 regular
    note, // 12 regular
    caption, // mono 11, tracked, uppercase
    caption_small, // mono 10, tracked, uppercase
    mono, // mono 12
    mono_body, // mono 13
    value, // mono 16
    figure, // mono 44 semibold
};

enum class touch_ink {
    text,
    muted,
    label,
    accent,
    positive,
    negative,
    danger,
    on_accent, // text on an accent fill
};

[[nodiscard]] QFont
touch_type_font(const touch_tokens& tokens, touch_type type);
[[nodiscard]] QColor touch_ink_color(const touch_tokens& tokens, touch_ink ink);

/// Text in the kit's typography; wraps when asked. Colour and font follow the
/// scope's material on every polish.
class touch_label final : public QLabel {
    friend class presentation_scope;
    Q_OBJECT
public:
    explicit touch_label(
        const QString& text = {}, touch_type type = touch_type::body,
        touch_ink ink = touch_ink::text, QWidget* parent = nullptr
    );
    void set_type(touch_type type, touch_ink ink);
    /// A face outside the type scale (e.g. a wordmark); kept across restyles.
    void set_custom_font(const QFont& font);
    /// Unavailable rows fade their text (45 %).
    void set_dimmed(bool dimmed);

protected:
    bool event(QEvent* event) override;

private:
    friend void set_touch_text_scale(qreal scale);
    void restyle();
    touch_type type_;
    touch_ink ink_;
    std::optional<QFont> custom_;
    bool dimmed_ = false;
    bool restyling_ = false;
};

/// Unicode minus for negative numbers, "+" only when @p plus is set.
[[nodiscard]] QString touch_signed(qint64 value, bool plus = false);

} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_TEXT_HPP
