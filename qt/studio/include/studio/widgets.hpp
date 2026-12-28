#ifndef STUDIO_WIDGETS_HPP
#define STUDIO_WIDGETS_HPP

#include "shared_ui/qt/material.hpp"

#include <QButtonGroup>
#include <QCoreApplication>
#include <QLabel>
#include <QList>
#include <QWidget>

#include <functional>

class QGridLayout;
class QHBoxLayout;
class QVBoxLayout;

/// Shared translation context for Studio pages without QObject metadata.
class studio_text {
    Q_DECLARE_TR_FUNCTIONS(studio_text)
};

namespace studio {
/// Studio chrome helpers. The chrome itself stays native; only the stage shows
/// materials.
[[nodiscard]] QColor muted_of(const QPalette& palette);
void tint(QWidget* widget, const QColor& color);
[[nodiscard]] QFont scaled(const QFont& base, qreal factor, int weight = -1);
[[nodiscard]] QFont mono(qreal pixels);
[[nodiscard]] QLabel* muted_label(const QString& text, QWidget* parent);
[[nodiscard]] QLabel* heading(const QString& text, QWidget* parent);
/// Centres @p widget with stretches rather than an alignment flag: aligned
/// items get their height for the full row width, which clips wrapped text.
[[nodiscard]] QHBoxLayout* centred(QWidget* widget);
[[nodiscard]] bool running_kde();
[[nodiscard]] QString material_name(
    shared_ui::qt::material value, shared_ui::qt::platform_profile profile
);
/// A palette that makes plain host fields (line edits, combo boxes) sit on a
/// kit's ground the way a host's own style would.
[[nodiscard]] QPalette field_palette(
    const shared_ui::qt::material_tokens& tokens, bool on_card,
    const QPalette& base
);

enum class chip_kind { ok, warn, info };

struct check {
    QString text;
    chip_kind kind = chip_kind::ok;
};

/// A rounded status pill. Fixed light colours: it belongs to the Studio's
/// grey canvas, not to the material under test.
class check_chip final : public QLabel {
public:
    check_chip(const QString& text, chip_kind kind, QWidget* parent);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QColor fill_;
    QColor edge_;
};

/// A row (or grid) of exclusive toggle buttons.
class segmented final : public QWidget {
public:
    explicit segmented(QWidget* parent, int columns = 0, bool tabs = false);

    void add(int id, const QString& text);
    /// Removes every button.
    void reset();
    void set_text(int id, const QString& text);
    void set_available(int id, bool available, const QString& reason);
    void set_current(int id);
    void on_pick(std::function<void(int)> pick);

private:
    QGridLayout* layout_;
    QButtonGroup group_;
    std::function<void(int)> pick_;
    int columns_;
    bool tabs_;
};

/// The grey, gridded canvas the preview sits on.
class preview_canvas final : public QWidget {
public:
    using QWidget::QWidget;

protected:
    void paintEvent(QPaintEvent* event) override;
};

/// The synthetic host surface: the material's own background, a caption and
/// one component, at the scenario's available width.
class host_surface final : public QWidget {
public:
    explicit host_surface(QWidget* parent);

    /// Shows @p content (reparented) instead of the previous one, which is
    /// hidden and kept by its owner.
    void set_content(QWidget* content);
    void set_look(
        const shared_ui::qt::material_tokens& tokens, qreal scale, bool android,
        int width, const QString& caption
    );

    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVBoxLayout* layout_;
    QLabel* caption_;
    QWidget* content_ = nullptr;
    shared_ui::qt::material_tokens tokens_;
    int width_ = 760;
    bool android_ = false;
};

/// The phone bezel drawn around the surface for the Android simulation.
class device_frame final : public QWidget {
public:
    explicit device_frame(QWidget* parent);
    void set_android(bool android);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool android_ = false;
};
} // namespace studio

#endif // STUDIO_WIDGETS_HPP
