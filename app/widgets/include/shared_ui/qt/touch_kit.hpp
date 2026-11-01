#ifndef SHARED_UI_QT_TOUCH_KIT_HPP
#define SHARED_UI_QT_TOUCH_KIT_HPP

#include "shared_ui/qt/material.hpp"

#include <QAbstractButton>
#include <QFrame>
#include <QLabel>
#include <QStringList>

#include <functional>
#include <optional>

class QPainter;

namespace shared_ui::qt {
// Phone-first (Android/iOS) components. They paint themselves from
// touch_tokens and never rely on style sheets, so a presentation scope's
// touch rules for native controls do not reach them. Sizes are logical
// (device-independent) pixels; every interactive target is at least 44 px.
// The host supplies localized text and owns every value and command.

// Felt draws the kit's own colours; System derives them from the palette.
struct touch_tokens {
    QColor ground; // page and bar background
    QColor table; // felt behind decks (the host's table colour)
    QColor paper;
    QColor paper_ink;
    QColor paper_muted;
    QColor paper_caption;
    QColor text;
    QColor text_soft;
    QColor muted;
    QColor accent;
    QColor on_accent;
    QColor positive;
    QColor negative;
    QColor on_negative;
    QColor highlight; // emphasised figure on a dark band
    QColor danger;
    QColor danger_fill;
    QColor tile; // white action tile on paper
    QString sans;
    QString mono;
};

[[nodiscard]] touch_tokens touch_tokens_for(
    material value, const QPalette& palette,
    const material_context& context = {}
);
// The tokens of @p widget's presentation scope.
[[nodiscard]] touch_tokens touch_tokens_for(const QWidget& widget);

// @p color with alpha @p alpha (0..1).
[[nodiscard]] QColor touch_alpha(const QColor& color, qreal alpha);

// Kit typography: pixel size, weight and tracking in em.
[[nodiscard]] QFont touch_font(
    const touch_tokens& tokens, qreal pixels, int weight = QFont::Normal,
    bool mono = false, qreal tracking = 0.0
);

enum class touch_icon {
    none,
    back,
    chevron,
    close,
    plus,
    minus,
    pause,
    play,
    sun,
    chart,
    book,
    search,
    swap,
    details,
    corrections,
    appearance,
    lock,
    timer,
    keypad,
    info,
    backspace,
    check,
};

// Draws @p icon on a 24-unit grid scaled into @p box.
void paint_touch_icon(
    QPainter& painter, touch_icon icon, const QRectF& box, const QColor& color
);

// Small uppercase tags and rounded chips.
enum class touch_tag_style {
    ink, // dark tag on paper (TRAINING)
    ink_outline, // outlined on paper (SHOWS COUNT, BALANCED)
    paper, // paper tag on dark (TRAINING on the table)
    outline, // outlined on dark (LEVEL 1, FINISHED BY YOU)
    accent, // gold (YOUR ANSWER)
    positive, // mint (RIGHT)
    negative, // salmon (WRONG)
    chip_paper, // rounded chip on paper (Lives 2 of 3)
    chip, // rounded chip on dark (2 decks)
};

[[nodiscard]] QSizeF touch_tag_size(
    const touch_tokens& tokens, const QString& text, touch_tag_style style,
    qreal scale = 1.0
);
// Paints the tag with its top-left at @p origin; returns its rectangle.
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
    display, // 24 bold (sheet titles)
    heading, // 22 bold
    title, // 19 semibold (top bars)
    lead, // 20 semibold (card headlines)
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
    soft,
    muted,
    accent,
    positive,
    negative,
    paper_ink,
    paper_muted,
    paper_caption,
    danger,
};

[[nodiscard]] QFont
touch_type_font(const touch_tokens& tokens, touch_type type);
[[nodiscard]] QColor touch_ink_color(const touch_tokens& tokens, touch_ink ink);

// Text in the kit's typography; wraps when asked. Colour and font follow the
// scope's material on every polish.
class touch_label final : public QLabel {
    Q_OBJECT
public:
    explicit touch_label(
        const QString& text = {}, touch_type type = touch_type::body,
        touch_ink ink = touch_ink::text, QWidget* parent = nullptr
    );
    void set_type(touch_type type, touch_ink ink);
    // A face outside the type scale (e.g. a wordmark); kept across restyles.
    void set_custom_font(const QFont& font);
    // Unavailable rows fade their text (45 %).
    void set_dimmed(bool dimmed);

protected:
    bool event(QEvent* event) override;

private:
    void restyle();
    touch_type type_;
    touch_ink ink_;
    std::optional<QFont> custom_;
    bool dimmed_ = false;
    bool restyling_ = false;
};

// Focus rings are drawn only after keyboard navigation, not after a tap.
[[nodiscard]] bool touch_keyboard_focus(const QWidget& widget);

enum class touch_button_style {
    primary, // gold fill
    dark, // ink fill on paper
    paper, // paper fill on dark
    outline, // light edge on dark
    outline_accent, // gold edge and text
    outline_ink, // ink edge on paper
    danger, // red edge and text on paper
    link, // underlined text on paper
    tile, // white tile with icon, text and trailing figure on paper
    icon, // square outline icon button on dark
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
    // Right-aligned secondary text (tiles), e.g. a count.
    void set_trailing(const QString& text);
    // 0 keeps the style's height.
    void set_height(int height);
    void set_text_size(qreal pixels);
    // Bare icons drawn on paper use the paper's ink.
    void set_on_paper(bool paper);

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
    bool paper_ = false;
};

enum class touch_choice_style {
    dark, // segmented control on dark
    paper, // segmented control on paper
    steps, // numbered wizard steps
    filters, // rounded filter chips (single selection)
};

// One-of-N selection drawn as a segmented control, steps or chips. Arrow
// keys move the selection; the accessible role is a page tab list.
class touch_choice final : public QWidget {
    Q_OBJECT
public:
    explicit touch_choice(
        const QStringList& options = {},
        touch_choice_style style = touch_choice_style::dark,
        QWidget* parent = nullptr
    );
    void set_options(const QStringList& options);
    void set_current(int index);
    // Fill the width with equal segments instead of natural sizes.
    void set_stretch(bool stretch);

    [[nodiscard]] int current() const { return current_; }

    [[nodiscard]] QStringList options() const { return options_; }

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void current_changed(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    [[nodiscard]] QList<QRectF> segments() const;
    [[nodiscard]] QFont option_font(const touch_tokens& tokens, bool on) const;
    [[nodiscard]] int segment_height() const;
    [[nodiscard]] qreal natural_width(int index) const;
    QStringList options_;
    touch_choice_style style_;
    int current_ = 0;
    bool stretch_ = false;
};

// 52 × 32 switch. A disabled switch that is on stays fully drawn: it reads as
// locked by another rule rather than unavailable.
class touch_switch final : public QAbstractButton {
    Q_OBJECT
public:
    explicit touch_switch(QWidget* parent = nullptr);
    void set_on_paper(bool paper);

    [[nodiscard]] QSize sizeHint() const override { return { 52, 44 }; }

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool paper_ = false;
};

// − value + with separate 44 px buttons. The host bounds and validates; the
// stepper only proposes value ± step inside the range.
class touch_stepper final : public QWidget {
    Q_OBJECT
public:
    explicit touch_stepper(QWidget* parent = nullptr);
    void set_range(double minimum, double maximum);
    void set_step(double step);
    void set_value(double value);
    void set_formatter(std::function<QString(double)> format);
    void set_on_paper(bool paper);
    void set_value_width(int width);
    void set_accessible_names(const QString& less, const QString& more);

    [[nodiscard]] double value() const { return value_; }

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void value_changed(double value);

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void step_by(int steps);
    void refresh();
    [[nodiscard]] QString text() const;
    touch_button* less_;
    touch_button* more_;
    double minimum_ = 0;
    double maximum_ = 99;
    double step_ = 1;
    double value_ = 0;
    int value_width_ = 56;
    bool paper_ = false;
    std::function<QString(double)> format_;
};

enum class touch_surface {
    ground, // page background
    table, // the host's felt
    bar, // HUD / header bar with a gold hairline
    footer, // command footer with a soft upward shadow
    section, // translucent settings card on dark
    paper, // raised paper card
    paper_selected, // paper card with a gold edge
    sheet_paper, // bottom sheet, paper
    sheet_dark, // bottom sheet, dark
    side_dark, // side panel, dark (landscape sheets)
    banner, // paper status banner
    banner_alert, // pale red status banner
    tile, // outlined small tile on dark
    note_accent, // gold-tinted note on paper
    locked, // locked value tray on paper
    transparent,
};

// A container that paints one kit surface behind its layout.
class touch_panel : public QFrame {
    Q_OBJECT
public:
    explicit touch_panel(
        touch_surface surface = touch_surface::ground, QWidget* parent = nullptr
    );
    void set_surface(touch_surface surface);

    [[nodiscard]] touch_surface surface() const { return surface_; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    touch_surface surface_;
};

// The kit's 1 px divider between rows.
class touch_divider final : public QWidget {
    Q_OBJECT
public:
    explicit touch_divider(bool paper = false, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool paper_;
};

// Unicode minus for negative numbers, "+" only when @p plus is set.
[[nodiscard]] QString touch_signed(qint64 value, bool plus = false);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_KIT_HPP
