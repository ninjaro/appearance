#ifndef SHARED_UI_QT_DESK_KIT_HPP
#define SHARED_UI_QT_DESK_KIT_HPP

#include "shared_ui/qt/touch_kit.hpp"

#include <QAbstractButton>
#include <QFrame>
#include <QList>
#include <QStringList>

#include <functional>

class QHBoxLayout;
class QVBoxLayout;

namespace shared_ui::qt {
// Desktop companion of the touch kit: the same dark materials (Night Felt,
// Graphite, Slate) at desktop density — 34–48 px targets, 13–15 px text and
// pointer hover. Widgets paint themselves from desk_tokens and never rely on
// style sheets. The host supplies localized text and owns every value.

/// touch_tokens plus the in-between tones a desktop page needs.
struct desk_tokens : touch_tokens {
    QColor hairline; // card edges and row separators
    QColor recess; // nested groups inside a card
    QColor hover; // row hover
    QColor segment_on; // the chosen segment
    QColor accent_hover;
    QColor accent_disabled; // fill of a disabled primary command
    QColor on_accent_disabled;
    QColor faint; // disabled glyphs and off radio rings
    QColor positive_soft; // fill behind positive tags
    QColor positive_text; // text of positive tags
};

[[nodiscard]] desk_tokens desk_tokens_for(const QWidget& widget);
[[nodiscard]] desk_tokens desk_tokens_for(
    material value, const QPalette& palette,
    const material_context& context = {}
);

/// Kit typography at desktop size (no touch text scale).
[[nodiscard]] QFont desk_font(
    const desk_tokens& tokens, qreal pixels, int weight = QFont::Normal,
    touch_face face = touch_face::sans, qreal tracking = 0.0
);

/// A label in an explicit face; @p ink picks the token colour.
[[nodiscard]] touch_label* desk_text(
    const QString& text, qreal pixels, int weight, touch_face face,
    touch_ink ink, QWidget* parent = nullptr, qreal tracking = 0.0
);
/// Mono, uppercase, tracked: the kit's 11 px eyebrow.
[[nodiscard]] touch_label*
desk_eyebrow(const QString& text, QWidget* parent = nullptr, qreal pixels = 11);

enum class desk_button_style {
    primary, // gold fill, one per screen
    outline, // hairline edge
    quiet, // text only, hover fill
    link, // accent text, underlined
    plain, // muted text that brightens on hover (back links)
};

enum class desk_button_size {
    large, // 48 px: page commands
    medium, // 44 px: drawer and slot commands
    small, // 40 px: session bar
    compact, // 36 px: list commands
    mini, // 34 px: floating slot actions
};

class desk_button final : public QAbstractButton {
    Q_OBJECT
public:
    explicit desk_button(
        const QString& text = {},
        desk_button_style style = desk_button_style::outline,
        desk_button_size size = desk_button_size::large,
        QWidget* parent = nullptr
    );
    void set_style(desk_button_style style);
    void set_size(desk_button_size size);
    void set_icon(touch_icon icon);
    /// Icon-only square button; the text becomes the accessible name.
    void set_icon_only(bool icon_only);
    /// A translucent fill behind outline buttons laid over the table.
    void set_backdrop(const QColor& fill);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    [[nodiscard]] QFont label_font(const desk_tokens& tokens) const;
    [[nodiscard]] int height_px() const;
    [[nodiscard]] int padding_px() const;
    [[nodiscard]] int radius_px() const;
    desk_button_style style_;
    desk_button_size size_;
    touch_icon icon_ = touch_icon::none;
    bool icon_only_ = false;
    bool hovered_ = false;
    QColor backdrop_ = Qt::transparent;
};

/// One of a few options in a sunken track: 34 px segments, 3 px inset.
class desk_segmented final : public QWidget {
    Q_OBJECT
public:
    explicit desk_segmented(
        const QStringList& options = {}, QWidget* parent = nullptr
    );
    void set_options(const QStringList& options);
    /// Optional per-option glyph colour (e.g. red and black suits).
    void set_option_inks(const QList<touch_ink>& inks);
    void set_current(int index);

    [[nodiscard]] int current() const { return current_; }

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void current_changed(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    [[nodiscard]] QList<QRectF> segments() const;
    QStringList options_;
    QList<touch_ink> inks_;
    int current_ = 0;
};

/// 44 × 26 switch. Disabled and on reads as locked by another rule.
class desk_switch final : public QAbstractButton {
    Q_OBJECT
public:
    explicit desk_switch(QWidget* parent = nullptr);

    [[nodiscard]] QSize sizeHint() const override { return { 44, 26 }; }

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
};

/// − value + in one sunken track (34 px buttons). The host validates.
class desk_stepper final : public QWidget {
    Q_OBJECT
public:
    explicit desk_stepper(QWidget* parent = nullptr);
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
    class step_button;
    step_button* less_;
    step_button* more_;
    double minimum_ = 0;
    double maximum_ = 99;
    double step_ = 1;
    double value_ = 0;
    int value_width_ = 44;
    std::function<QString(double)> format_;
};

/// A rounded surface; children are laid out on it.
class desk_panel : public QFrame {
    Q_OBJECT
public:
    explicit desk_panel(QWidget* parent = nullptr);
    void set_fill(const QColor& fill);
    void set_edge(const QColor& edge);
    void set_radius(int radius);
    /// Use the recessed tone (a group nested in a drawer or card).
    void set_recessed(bool recessed);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QColor fill_;
    QColor edge_;
    int radius_ = 18;
    bool recessed_ = false;
};

/// One setting: title, optional hint and a trailing control. Rows after the
/// first draw a hairline above themselves.
class desk_row final : public QWidget {
    Q_OBJECT
public:
    explicit desk_row(
        const QString& title, const QString& hint = {},
        QWidget* control = nullptr, QWidget* parent = nullptr
    );
    void set_hint(const QString& hint, touch_ink ink = touch_ink::label);
    void set_separator(bool separator);
    void set_dimmed(bool dimmed);
    void set_padding(int vertical, int horizontal);

    [[nodiscard]] touch_label* title_label() const { return title_; }

    [[nodiscard]] touch_label* hint_label() const { return hint_; }

    [[nodiscard]] QHBoxLayout* row_layout() const { return row_; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    touch_label* title_;
    touch_label* hint_;
    QHBoxLayout* row_;
    bool separator_ = true;
};

/// A panel of rows, the desktop setting group.
class desk_list final : public desk_panel {
    Q_OBJECT
public:
    explicit desk_list(QWidget* parent = nullptr);
    desk_row* add_row(
        const QString& title, const QString& hint = {},
        QWidget* control = nullptr
    );
    /// Any widget as the next row (radio rows, link rows).
    void add_widget(QWidget* widget);

    [[nodiscard]] QVBoxLayout* rows() const { return rows_; }

private:
    QVBoxLayout* rows_;
};

/// A whole row that is one button: hover fill and a hairline above. Its
/// children are laid out on it and ignore the mouse.
class desk_row_button : public QAbstractButton {
    Q_OBJECT
public:
    explicit desk_row_button(QWidget* parent = nullptr);
    void set_separator(bool separator);
    void set_radius(int radius);
    /// Paint as a stand-alone card (fill and edge) instead of a list row.
    void set_card(bool card);
    /// Children added later stop taking mouse events.
    void adopt_children();

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    bool separator_ = true;
    bool hovered_ = false;
    bool card_ = false;
    int radius_ = 0;
};

/// One option of an exclusive list: a radio ring, title, hint and code.
class desk_radio_row final : public desk_row_button {
    Q_OBJECT
public:
    explicit desk_radio_row(
        const QString& title, const QString& hint = {},
        const QString& code = {}, QWidget* parent = nullptr
    );

protected:
    void paintEvent(QPaintEvent* event) override;
};

enum class desk_tag_style {
    outline, // TRAINING
    chip, // soft rounded chip (Multi, Sequential 1/M)
    chip_outline, // outlined rounded chip
    accent, // gold fill (NOW · 1 OF 3)
    positive, // COMPLETED
    neutral, // FAILED
    count, // COUNT +4 on a training deck
};

class desk_tag final : public QWidget {
    Q_OBJECT
public:
    explicit desk_tag(
        const QString& text = {}, desk_tag_style style = desk_tag_style::chip,
        QWidget* parent = nullptr
    );
    void set_text(const QString& text);
    void set_style(desk_tag_style style);
    void set_height(int height);

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    [[nodiscard]] QFont tag_font(const desk_tokens& tokens) const;
    QString text_;
    desk_tag_style style_;
    int height_ = 0;
};

/// Paints a focus ring (2 px accent plus a soft halo) around @p box.
void paint_desk_focus(
    QPainter& painter, const desk_tokens& tokens, const QRectF& box,
    qreal radius
);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_DESK_KIT_HPP
