#ifndef SHARED_UI_QT_TOUCH_KIT_HPP
#define SHARED_UI_QT_TOUCH_KIT_HPP

#include "shared_ui/qt/material.hpp"
#include "shared_ui/qt/touch_buttons.hpp"
#include "shared_ui/qt/touch_icon.hpp"
#include "shared_ui/qt/touch_inputs.hpp"
#include "shared_ui/qt/touch_text.hpp"

#include <QFrame>

namespace shared_ui::qt {
// Phone-first (Android/iOS) components. They paint themselves from
// touch_tokens and never rely on style sheets, so a presentation scope's
// touch rules for native controls do not reach them. Sizes are logical
// (device-independent) pixels; every interactive target is at least 44 px.
// The host supplies localized text and owns every value and command.

/// One dark kit for every phone host. Felt (Night Felt), Slate and Graphite
/// differ only in ground, play surface and accent; System derives the tokens
/// from the platform palette.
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
/// The tokens of @p widget's presentation scope.
[[nodiscard]] touch_tokens touch_tokens_for(const QWidget& widget);

/// Prepares a phone application for the kit in @p value before its widgets
/// are built: native controls use Fusion (Qt's Android style paints the
/// platform's light assets), the application palette carries the kit's
/// colours, and the platform is asked for bar icons that read on the ground.
/// Idempotent; call again when @p value changes.
void prepare_touch_application(material value);

/// Fills the phone window, including the area under the status and
/// navigation bars, with the ground of @p value; prepares the application as
/// above. Content stays inside the safe area. The window's own scope may stay
/// System; native dialogs still follow the kit through the palette.
void prepare_touch_window(QWidget& window, material value);

/// A complete palette from @p tokens, so native controls (forms, menus,
/// dialogs) inside a phone window match the kit.
[[nodiscard]] QPalette touch_palette(const touch_tokens& tokens);

/// @p color with alpha @p alpha (0..1).
[[nodiscard]] QColor touch_alpha(const QColor& color, qreal alpha);

enum class touch_face { sans, display, mono };

/// The reader's text size preference; Android's system font scale, otherwise
/// 1. prepare_touch_application follows the system setting while the
/// application runs.
[[nodiscard]] qreal touch_text_scale();
/// Sets the text scale (clamped to 0.85..2) and restyles every kit widget.
void set_touch_text_scale(qreal scale);

/// Kit typography: pixel size, weight, face and tracking in em. The size
/// follows touch_text_scale(); like Android's non-linear font scaling, text
/// above 18 px grows only by what 18 px would gain, so titles stay in their
/// bars.
[[nodiscard]] QFont touch_font(
    const touch_tokens& tokens, qreal pixels, int weight = QFont::Normal,
    touch_face face = touch_face::sans, qreal tracking = 0.0
);
/// @p font, made smaller until @p text fits @p width but never below
/// @p floor_pixels (the unscaled size): a label grown by the text scale steps
/// back before the caller elides it.
[[nodiscard]] QFont fit_touch_font(
    QFont font, const QString& text, qreal width, qreal floor_pixels
);

/// Focus rings are drawn only after keyboard navigation, not after a tap.
[[nodiscard]] bool touch_keyboard_focus(const QWidget& widget);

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

/// A container that paints one kit surface behind its layout.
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

/// The kit's 1 px divider between rows.
class touch_divider final : public QWidget {
    Q_OBJECT
public:
    explicit touch_divider(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_KIT_HPP
