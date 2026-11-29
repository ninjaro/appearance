#ifndef SHARED_UI_QT_TOUCH_LAYOUTS_HPP
#define SHARED_UI_QT_TOUCH_LAYOUTS_HPP

#include "shared_ui/qt/touch_kit.hpp"

#include <QPointer>
#include <QScrollArea>

class QBoxLayout;
class QHBoxLayout;
class QVBoxLayout;

namespace shared_ui::qt {
// Screen furniture for the touch kit. Composites own only their children's
// presentation; every command is a signal and every value comes from the
// host.

// 56 px page header: optional back, title and one trailing command. The
// header of a home screen holds a wordmark instead (set_wordmark).
class touch_top_bar final : public touch_panel {
    Q_OBJECT
public:
    explicit touch_top_bar(
        const QString& title = {}, QWidget* parent = nullptr
    );
    void set_title(const QString& title);
    // Two-tone brand: @p accent_part is drawn in the accent colour.
    void set_wordmark(
        const QString& lead, const QString& accent_part, const QString& tail
    );
    void set_back_visible(bool visible, touch_icon icon = touch_icon::back);
    // Ownership passes to the bar; nullptr removes the trailing command.
    void set_trailing(QWidget* widget);

    [[nodiscard]] touch_button* back_button() const { return back_; }

signals:
    void back_requested();

private:
    QHBoxLayout* row_;
    touch_button* back_;
    touch_label* title_;
    QPointer<QWidget> trailing_;
};

// One setting: label (and optional note) with a trailing control. Clickable
// rows (set_clickable) emit clicked from anywhere on the row.
class touch_setting_row final : public QWidget {
    Q_OBJECT
public:
    explicit touch_setting_row(
        const QString& title, QWidget* control = nullptr,
        QWidget* parent = nullptr
    );
    void set_note(const QString& text, touch_ink ink = touch_ink::muted);
    void set_note_mono(bool mono);
    void set_on_paper(bool paper);
    void set_clickable(bool clickable);
    void set_dimmed(bool dimmed);

    [[nodiscard]] touch_label* title() const { return title_; }

    [[nodiscard]] touch_label* note() const { return note_; }

signals:
    void clicked();

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    touch_label* title_;
    touch_label* note_;
    bool paper_ = false;
    bool clickable_ = false;
    bool dimmed_ = false;
    bool mono_note_ = false;
    touch_ink note_ink_ = touch_ink::muted;
};

// Uppercase caption, a translucent card of rows separated by dividers, and an
// optional explanatory hint inside the card.
class touch_section final : public QWidget {
    Q_OBJECT
public:
    explicit touch_section(const QString& caption, QWidget* parent = nullptr);
    void add_row(QWidget* row);
    // Explanatory text inside the card, below the rows.
    touch_label* add_hint(const QString& text);
    // A caption-row trailing text, e.g. "Tap a deck to change it".
    void set_caption_trailing(const QString& text);

    [[nodiscard]] touch_panel* card() const { return card_; }

private:
    QVBoxLayout* rows_;
    touch_panel* card_;
    touch_label* caption_;
    touch_label* trailing_;
    int count_ = 0;
};

// A tappable list row: optional icon tile, title, mono subtitle and either a
// trailing accent command text or a chevron.
class touch_list_row final : public QAbstractButton {
    Q_OBJECT
public:
    explicit touch_list_row(const QString& title, QWidget* parent = nullptr);
    void set_subtitle(const QString& text);
    void set_icon(touch_icon icon);
    void set_trailing_text(const QString& text);
    void set_chevron(bool chevron);
    // Tags drawn at the trailing end (strategy levels, result reasons).
    void set_tags(const QStringList& tags, touch_tag_style style);
    void set_title_type(touch_type type);
    void set_divider(bool divider);

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString subtitle_;
    QString trailing_;
    QStringList tags_;
    touch_tag_style tag_style_ = touch_tag_style::outline;
    touch_icon icon_ = touch_icon::none;
    touch_type title_type_ = touch_type::strong;
    bool chevron_ = false;
    bool divider_ = true;
};

// Exclusive radio rows with an optional mono hint and an optional extra
// control under the selected row (e.g. how many decks per step).
class touch_radio_list final : public QWidget {
    Q_OBJECT
public:
    explicit touch_radio_list(QWidget* parent = nullptr);
    void add_option(const QString& text, const QString& hint = {});
    // Shown under option @p index while it is selected.
    void set_detail(int index, QWidget* widget);
    void set_current(int index);

    [[nodiscard]] int current() const { return current_; }

signals:
    void current_changed(int index);

private:
    void refresh();
    QVBoxLayout* layout_;
    QList<QAbstractButton*> rows_;
    QList<QPointer<QWidget>> details_;
    int current_ = 0;
};

// Paper deck card for setup lists: index plate, name, tags and a summary.
class touch_deck_card final : public QAbstractButton {
    Q_OBJECT
public:
    explicit touch_deck_card(QWidget* parent = nullptr);
    void set_deck(
        const QString& index, const QString& name, const QString& summary,
        const QStringList& solid_tags, const QStringList& outline_tags
    );

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] bool hasHeightForWidth() const override { return true; }

    [[nodiscard]] int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString index_;
    QString name_;
    QString summary_;
    QStringList solid_;
    QStringList outline_;
};

// Bottom sheet (or, in landscape, a side panel) over a dimmed host page.
// The sheet reparents itself to cover @p host and follows its geometry.
class touch_sheet final : public QWidget {
    Q_OBJECT
public:
    explicit touch_sheet(
        QWidget& host, touch_surface surface = touch_surface::sheet_paper
    );
    // Content is owned by the sheet.
    void set_content(QWidget* content);
    void set_handle(bool visible);
    void set_scrim(bool dim);
    // Taps on the scrim emit dismissed.
    void set_dismissible(bool dismissible);
    // Dock at the inline end with @p width instead of the bottom.
    void set_side(bool side, int width = 300);
    void open();
    void close_sheet();

    [[nodiscard]] touch_panel* panel() const { return panel_; }

    [[nodiscard]] bool is_open() const { return isVisible(); }

signals:
    void dismissed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void place();
    QWidget& host_;
    touch_panel* panel_;
    QVBoxLayout* panel_layout_;
    QWidget* handle_;
    QPointer<QWidget> content_;
    bool scrim_ = true;
    bool dismissible_ = false;
    bool side_ = false;
    int side_width_ = 300;
};

// A session event: bold title, explanation and an optional command.
class touch_banner final : public touch_panel {
    Q_OBJECT
public:
    explicit touch_banner(QWidget* parent = nullptr);
    void set_message(
        const QString& title, const QString& text, const QString& action = {},
        bool alert = false
    );

    [[nodiscard]] touch_button* action() const { return action_; }

signals:
    void action_requested();

private:
    touch_label* title_;
    touch_label* text_;
    touch_button* action_;
};

// Result figures: a big paper tile or a small outlined one.
class touch_stat_tile final : public touch_panel {
    Q_OBJECT
public:
    explicit touch_stat_tile(bool big = false, QWidget* parent = nullptr);
    void set_values(
        const QString& caption, const QString& value, const QString& note = {}
    );

private:
    bool big_;
    touch_label* caption_;
    touch_label* value_;
    touch_label* note_;
};

// A flow of tags or chips that wraps onto further lines.
class touch_tag_flow final : public QWidget {
    Q_OBJECT
public:
    explicit touch_tag_flow(QWidget* parent = nullptr);
    void set_tags(const QStringList& tags, touch_tag_style style);

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] bool hasHeightForWidth() const override { return true; }

    [[nodiscard]] int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    [[nodiscard]] QList<QRectF> place(qreal width) const;
    QStringList tags_;
    touch_tag_style style_ = touch_tag_style::chip;
};

// One cell of a value grid: a key over a value; tone colours the value
// (1 positive, -1 negative, 0 neutral); quiet cells have no tile.
struct touch_grid_cell {
    QString key;
    QString value;
    int tone = 0;
    bool quiet = false;
};

// Compact key/value tiles on paper (e.g. a counting system's weights).
class touch_value_grid final : public QWidget {
    Q_OBJECT
public:
    explicit touch_value_grid(QWidget* parent = nullptr);
    void set_cells(const QList<touch_grid_cell>& cells, int columns);

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] bool hasHeightForWidth() const override { return true; }

    [[nodiscard]] int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QList<touch_grid_cell> cells_;
    int columns_ = 7;
};

// A record: bold title with a trailing tag, a mono figure line and a detail
// line. Used for history entries and per-item result rows on dark.
class touch_record_row final : public QAbstractButton {
    Q_OBJECT
public:
    explicit touch_record_row(QWidget* parent = nullptr);
    void set_record(
        const QString& title, const QString& tag, touch_tag_style tag_style,
        const QString& figures, const QString& detail, bool mono_detail = true
    );
    void set_divider(bool divider);
    void set_inset(int inset);

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString tag_;
    touch_tag_style tag_style_ = touch_tag_style::outline;
    QString figures_;
    QString detail_;
    bool mono_detail_ = true;
    bool divider_ = true;
    int inset_ = 16;
};

// A page body or horizontal item strip with single-axis kinetic scrolling.
class touch_scroll final : public QScrollArea {
    Q_OBJECT
public:
    explicit touch_scroll(
        QWidget* content, QWidget* parent = nullptr,
        Qt::Orientation axis = Qt::Vertical
    );
};

// Lays @p widgets out in a row with @p spacing; stretch factors in order.
[[nodiscard]] QHBoxLayout*
touch_row_layout(std::initializer_list<QWidget*> widgets, int spacing = 10);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_LAYOUTS_HPP
