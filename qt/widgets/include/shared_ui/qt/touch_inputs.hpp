#ifndef SHARED_UI_QT_TOUCH_INPUTS_HPP
#define SHARED_UI_QT_TOUCH_INPUTS_HPP

#include <QAbstractButton>
#include <QStringList>

#include <functional>

namespace shared_ui::qt {

class touch_button;
struct touch_tokens;

enum class touch_choice_style {
    segmented, // segments in a sunken track
    steps, // numbered wizard steps
    filters, // rounded filter chips (single selection)
};

/// One-of-N selection drawn as a segmented control, steps or chips. Arrow
/// keys move the selection; the accessible role is a page tab list.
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
    /// Fill the width equally where the translated labels fit.
    void set_stretch(bool stretch);

    [[nodiscard]] int current() const { return current_; }

    [[nodiscard]] QStringList options() const { return options_; }

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override;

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

/// 52 × 32 switch. A disabled switch that is on stays fully drawn: it reads as
/// locked by another rule rather than unavailable.
class touch_switch final : public QAbstractButton {
    Q_OBJECT
public:
    explicit touch_switch(QWidget* parent = nullptr);

    [[nodiscard]] QSize sizeHint() const override { return { 52, 44 }; }

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
};

/// − value + with separate 44 px buttons. The host bounds and validates; the
/// stepper only proposes value ± step inside the range.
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

} // namespace shared_ui::qt

#endif // SHARED_UI_QT_TOUCH_INPUTS_HPP
