#ifndef SHARED_UI_QT_TOUCH_BUTTONS_HPP
#define SHARED_UI_QT_TOUCH_BUTTONS_HPP

#include "shared_ui/qt/touch_icon.hpp"

#include <QAbstractButton>

namespace shared_ui::qt {

struct touch_tokens;

enum class touch_button_style {
    primary, // accent fill, one per screen
    secondary, // raised fill with a hairline
    outline, // hairline only
    accent_outline, // accent edge and text
    danger, // danger edge and text
    ghost, // text only
    tile, // raised tile with icon, text and trailing figure
    icon, // square outlined icon button
    bare_icon, // borderless icon (top bars)
    key, // keypad digit
    key_alt, // keypad sign/delete
    nudge, // ±1/±2 step
    nudge_value, // the answer between the steps (gold)
    alert, // danger fill (banner commands)
};

class touch_button final : public QAbstractButton {
    Q_OBJECT
public:
    explicit touch_button(
        const QString& text = {},
        touch_button_style style = touch_button_style::outline,
        QWidget* parent = nullptr
    );
    void set_style(touch_button_style style);
    void set_icon(touch_icon icon);
    /// Right-aligned secondary text (tiles), e.g. a count.
    void set_trailing(const QString& text);
    /// 0 keeps the style's height.
    void set_height(int height);
    void set_text_size(qreal pixels);

    [[nodiscard]] touch_button_style style() const { return style_; }

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    [[nodiscard]] int natural_height() const;
    [[nodiscard]] QFont label_font(const touch_tokens& tokens) const;
    touch_button_style style_;
    touch_icon icon_ = touch_icon::none;
    QString trailing_;
    int height_ = 0;
    qreal text_size_ = 0;
};

/// Icon over a short label: game toolbars and bottom navigation. A checked
/// button (the current page, a toggled mode) wears an accent tint.
class touch_tool_button final : public QAbstractButton {
    Q_OBJECT
public:
    explicit touch_tool_button(
        touch_icon icon, const QString& text, QWidget* parent = nullptr
    );
    void set_icon(touch_icon icon);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    static constexpr qreal label_pixels = 12;
    touch_icon icon_;
};

} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_BUTTONS_HPP
