#ifndef SHARED_UI_QT_MICRO_CONTROLS_HPP
#define SHARED_UI_QT_MICRO_CONTROLS_HPP

#include "shared_ui/qt/material.hpp"

#include <QAbstractButton>
#include <QWidget>

namespace shared_ui::qt {
/// Desktop controls are 26 px; touch controls are separate 48 dp targets, not
/// a scaled desktop control.
[[nodiscard]] int control_extent(platform_profile profile);

/// − value + around a number the host bounds and validates. One tab stop:
/// arrows step, Page keys step ten times, Home and End jump to the bounds.
/// The accessible role is a spin box whose value is the shown figure.
class stepper final : public QWidget {
    Q_OBJECT
public:
    explicit stepper(QWidget* parent = nullptr);

    void set_range(double minimum, double maximum);
    void set_step(double step);
    void set_decimals(int decimals);
    void set_value(double value);

    [[nodiscard]] double value() const { return value_; }

    [[nodiscard]] double minimum() const { return minimum_; }

    [[nodiscard]] double maximum() const { return maximum_; }

    [[nodiscard]] QString text() const;

    /// @p on_card draws on Felt's paper card instead of the panel.
    void set_presentation(
        material value, platform_profile profile, bool on_card = false,
        const material_context& context = {}
    );

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

signals:
    void value_changed(double value);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    [[nodiscard]] QRect decrease_rect() const;
    [[nodiscard]] QRect increase_rect() const;
    [[nodiscard]] QFont value_font() const;
    [[nodiscard]] bool touch() const;
    void step_by(int steps);

    double minimum_ = 0;
    double maximum_ = 99;
    double step_ = 1;
    double value_ = 0;
    int decimals_ = 0;
    material material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    bool on_card_ = false;
    material_tokens tokens_;
    material_context context_;
};

/// An on/off control. System draws the platform's own check box; Felt and
/// Slate draw a track and knob. Accessible as a check box either way.
class toggle_switch final : public QAbstractButton {
    Q_OBJECT
public:
    explicit toggle_switch(QWidget* parent = nullptr);
    explicit toggle_switch(const QString& text, QWidget* parent = nullptr);

    void set_presentation(
        material value, platform_profile profile, bool on_card = false,
        const material_context& context = {}
    );

    [[nodiscard]] QSize sizeHint() const override;

    [[nodiscard]] QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    [[nodiscard]] QSize track() const;
    [[nodiscard]] bool native() const;

    material material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    bool on_card_ = false;
    material_tokens tokens_;
    material_context context_;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_MICRO_CONTROLS_HPP
