#ifndef SHARED_UI_QT_TOUCH_PLAY_HPP
#define SHARED_UI_QT_TOUCH_PLAY_HPP

#include "shared_ui/qt/touch_kit.hpp"

#include <QList>
#include <QPointer>

class QGridLayout;
class QHBoxLayout;

namespace shared_ui::qt {
// Live-play pieces of the touch kit. Values are already formatted by the host;
// nothing here counts, scores or times anything.

/// One HUD readout. Marks draw @p marks_on filled and @p marks_off hollow
/// symbols before the value (lives as hearts in the kit).
struct touch_hud_field {
    QString caption;
    QString value;
    int marks_on = 0;
    int marks_off = 0;
    QString accessible;
    friend bool operator==(const touch_hud_field&, const touch_hud_field&)
        = default;
};

/// plain: running time (a pill with a positive dot at the start of the bar;
/// caption over value in the compact bar); stopped: the same time while
/// paused (accent dot); countdown: gold timer box at the end; held: a held
/// countdown, dashed box with a pause mark.
enum class touch_clock_mode { plain, countdown, held, stopped };

struct touch_hud_clock {
    QString caption;
    QString value;
    touch_clock_mode mode = touch_clock_mode::plain;
    QString accessible;
    friend bool operator==(const touch_hud_clock&, const touch_hud_clock&)
        = default;
};

/// The table's status bar. Portrait: the running-time pill, then readouts as
/// "CAPTION value" (a field with marks shows only its marks), a countdown box
/// at the end. Compact (landscape): captions beside values, the clock at the
/// end and an inline title between them.
class touch_hud final : public QWidget {
    Q_OBJECT
public:
    explicit touch_hud(QWidget* parent = nullptr);
    void set_fields(const QList<touch_hud_field>& fields);
    void set_clock(const touch_hud_clock& clock);
    void set_title(const QString& title);
    /// Compact: one 44 px line, captions beside values.
    void set_compact(bool compact);
    /// Filled and hollow mark glyphs (default ♥ and ♡).
    void set_marks(const QString& filled, const QString& hollow);
    /// Places the bar's hairline at the top (footers) instead of the bottom.
    void set_top_edge(bool top);

    [[nodiscard]] const QList<touch_hud_field>& fields() const {
        return fields_;
    }

    [[nodiscard]] const touch_hud_clock& clock() const { return clock_; }

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void refresh_accessibility();
    void paint_portrait(QPainter& painter);
    QList<touch_hud_field> fields_;
    touch_hud_clock clock_;
    QString title_;
    QString filled_ = QStringLiteral("♥");
    QString hollow_ = QStringLiteral("♡");
    bool compact_ = false;
    bool top_edge_ = false;
};

/// Digits, sign change and delete in the kit's 4 × 3 grid. Emits key presses
/// only; the host edits and validates its own value.
class touch_keypad final : public QWidget {
    Q_OBJECT
public:
    explicit touch_keypad(QWidget* parent = nullptr);
    void set_key_height(int height);
    void set_spacing(int spacing);

signals:
    void digit_pressed(int digit);
    void sign_pressed();
    void delete_pressed();

private:
    QGridLayout* grid_;
    QList<touch_button*> keys_;
};

/// One open question in a frozen batch.
enum class touch_target_state { open, current, done };

struct touch_target {
    QString index; // e.g. "1"
    QString title; // e.g. "Deck 1"
    QString detail; // e.g. "HI-LO · TRAINING"
    QString value; // current input, already formatted
    touch_target_state state = touch_target_state::open;
    QString accessible;
    friend bool operator==(const touch_target&, const touch_target&) = default;
};

/// The batch's question chips. Tapping one emits activated(index). Wide lists
/// scroll sideways; compact chips stack the caption over the value.
class touch_target_strip final : public QWidget {
    Q_OBJECT
public:
    explicit touch_target_strip(QWidget* parent = nullptr);
    void set_targets(const QList<touch_target>& targets);
    void set_compact(bool compact);

    [[nodiscard]] const QList<touch_target>& targets() const {
        return targets_;
    }

    [[nodiscard]] QSize sizeHint() const override;

signals:
    void activated(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    [[nodiscard]] QList<QRectF> chips() const;
    void reveal_current();
    void scroll_to(qreal offset);
    QList<touch_target> targets_;
    bool compact_ = false;
    qreal offset_ = 0;
    QPointF press_;
    qreal press_offset_ = 0;
    int pressed_ = -1;
    bool dragging_ = false;
};

/// The current answer, large: caption and note at the start, the value with a
/// gold underline at the end.
class touch_entry final : public QWidget {
    Q_OBJECT
public:
    explicit touch_entry(QWidget* parent = nullptr);
    void set_entry(
        const QString& caption, const QString& note, const QString& value
    );
    void set_locked(bool locked);

    [[nodiscard]] QString value() const { return value_; }

    [[nodiscard]] QSize sizeHint() const override { return { 300, 72 }; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString caption_;
    QString note_;
    QString value_;
    bool locked_ = false;
};

/// −2 −1 [value] +1 +2 around the current answer. The value box is a button:
/// it can open a keypad. Steps emit nudged(delta).
class touch_nudge_row final : public QWidget {
    Q_OBJECT
public:
    explicit touch_nudge_row(QWidget* parent = nullptr);
    void set_value(const QString& value);
    void set_steps(const QList<int>& steps);
    void set_step_enabled(int delta, bool enabled);

signals:
    void nudged(int delta);
    void value_clicked();

private:
    QHBoxLayout* row_;
    QList<touch_button*> steps_;
    touch_button* value_;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_PLAY_HPP
