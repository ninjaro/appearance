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

// One dark kit for every phone host. Felt (Night Felt), Slate and Graphite
// differ only in ground, play surface and accent; System derives the tokens
// from the platform palette.
struct touch_tokens {
    QColor ground; // page and bar background
    QColor surface; // cards, sheets and panels
    QColor raised; // inputs, keys, the chosen segment
    QColor line; // hairlines and outlines
    QColor table; // play area behind decks, boards and streams
    QColor text;
    QColor muted; // secondary text
    QColor label; // small captions
    QColor accent; // the one primary action, focus and "your turn"
    QColor on_accent;
    QColor positive;
    QColor negative;
    QColor on_status; // text on positive and negative fills
    QColor danger; // destructive commands
    QString sans; // interface text
    QString display; // titles and headings
    QString mono; // figures, captions and notation
};

[[nodiscard]] touch_tokens touch_tokens_for(
    material value, const QPalette& palette,
    const material_context& context = {}
);
// The tokens of @p widget's presentation scope.
[[nodiscard]] touch_tokens touch_tokens_for(const QWidget& widget);

// Prepares a phone application for the kit in @p value before its widgets
// are built: native controls use Fusion (Qt's Android style paints the
// platform's light assets), the application palette carries the kit's
// colours, and the platform is asked for bar icons that read on the ground.
// Idempotent; call again when @p value changes.
void prepare_touch_application(material value);

// Fills the phone window, including the area under the status and
// navigation bars, with the ground of @p value; prepares the application as
// above. Content stays inside the safe area. The window's own scope may stay
// System; native dialogs still follow the kit through the palette.
void prepare_touch_window(QWidget& window, material value);

// A complete palette from @p tokens, so native controls (forms, menus,
// dialogs) inside a phone window match the kit.
[[nodiscard]] QPalette touch_palette(const touch_tokens& tokens);

// @p color with alpha @p alpha (0..1).
[[nodiscard]] QColor touch_alpha(const QColor& color, qreal alpha);

enum class touch_face { sans, display, mono };

// The reader's text size preference; Android's system font scale, otherwise
// 1. prepare_touch_application follows the system setting while the
// application runs.
[[nodiscard]] qreal touch_text_scale();
// Sets the text scale (clamped to 0.85..2) and restyles every kit widget.
void set_touch_text_scale(qreal scale);

// Kit typography: pixel size, weight, face and tracking in em. The size
// follows touch_text_scale(); like Android's non-linear font scaling, text
// above 18 px grows only by what 18 px would gain, so titles stay in their
// bars.
[[nodiscard]] QFont touch_font(
    const touch_tokens& tokens, qreal pixels, int weight = QFont::Normal,
    touch_face face = touch_face::sans, qreal tracking = 0.0
);
// @p font, made smaller until @p text fits @p width but never below
// @p floor_pixels (the unscaled size): a label grown by the text scale steps
// back before the caller elides it.
[[nodiscard]] QFont
fit_touch_font(QFont font, const QString& text, qreal width, qreal floor_pixels);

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
    settings, // sliders: preferences
    more, // three dots: overflow menu
    sound_on,
    sound_off,
    undo,
    redo,
    hint, // bulb
    flip, // opposing arrows
    save,
    folder,
    monitor, // display: a live view
    grid, // tiles: a collection of sources
    list, // lines of text: a log or a list
    lines, // a polyline over a frame: drawn geometry
};

// Draws @p icon on a 24-unit grid scaled into @p box.
void paint_touch_icon(
    QPainter& painter, touch_icon icon, const QRectF& box, const QColor& color
);

// Small uppercase tags and rounded chips.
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
    friend void set_touch_text_scale(qreal scale);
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
    // Right-aligned secondary text (tiles), e.g. a count.
    void set_trailing(const QString& text);
    // 0 keeps the style's height.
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

// Icon over a short label: game toolbars and bottom navigation. A checked
// button (the current page, a toggled mode) wears an accent tint.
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

enum class touch_choice_style {
    segmented, // segments in a sunken track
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
        touch_choice_style style = touch_choice_style::segmented,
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

    [[nodiscard]] QSize sizeHint() const override { return { 52, 44 }; }

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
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
    std::function<QString(double)> format_;
};

enum class touch_surface {
    ground, // page background
    table, // the host's play area
    bar, // header or HUD bar with a hairline
    footer, // command footer with a soft upward shadow
    card, // rounded surface card
    card_selected, // card with an accent edge
    sheet, // bottom sheet
    side, // side panel (landscape sheets)
    banner_alert, // danger-tinted status banner
    tile, // outlined small tile
    note_accent, // accent-tinted note
    inset, // sunken tray for locked values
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
    explicit touch_divider(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

// Unicode minus for negative numbers, "+" only when @p plus is set.
[[nodiscard]] QString touch_signed(qint64 value, bool plus = false);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_KIT_HPP
