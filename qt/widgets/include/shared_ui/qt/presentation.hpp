#ifndef SHARED_UI_QT_PRESENTATION_HPP
#define SHARED_UI_QT_PRESENTATION_HPP

#include "shared_ui/qt/material.hpp"

#include <QFont>
#include <QObject>
#include <QPointer>
#include <QWidget>

namespace shared_ui::qt {
/// These are presentation surfaces, not host screens or layout policies.
enum class presentation_surface { window, paper, overlay, instruments };

struct presentation {
    material value = material::system;
    platform_profile profile = platform_profile::desktop_qt;
    material_context context;
};

/// GUI-thread scoped decoration. Owns no application state or persistence.
/// Nested scopes are isolated, including a Native preview within a kit window.
/// The root owns this object; deleting it restores the previous local styling.
class presentation_scope final : public QObject {
public:
    explicit presentation_scope(QWidget& root);
    ~presentation_scope() override;
    void apply(
        const presentation& value,
        presentation_surface surface = presentation_surface::window
    );

    [[nodiscard]] const presentation& current() const { return current_; }

    void refresh();

protected:
    bool eventFilter(QObject* object, QEvent* event) override;

private:
    void decorate(QWidget& widget);
    void schedule_refresh();
    void restore_touch_geometry();

    struct touch_geometry {
        QPointer<QWidget> widget;
        QSize previous;
        QSize applied;
    };

    QList<touch_geometry> touch_geometry_;
    QList<QPointer<QWidget>> touch_controls_;
    QPointer<QWidget> root_;
    /// QApplication announces font and palette changes to windows only.
    QPointer<QWidget> window_;
    presentation current_;
    presentation_surface surface_ = presentation_surface::window;
    QString previous_sheet_;
    QString applied_sheet_;
    QPalette previous_palette_;
    QFont previous_font_;
    QString selector_;
    bool refreshing_ = false;
    bool queued_ = false;
};

/// Reuses the root's scope. It never changes QApplication's palette or style.
void apply_presentation(
    QWidget& root, const presentation& value,
    presentation_surface surface = presentation_surface::window
);
[[nodiscard]] presentation presentation_for(const QWidget& widget);
[[nodiscard]] material_tokens material_for(const QWidget& widget);
/// Explicit decorative variants can use a kit even inside a Native window.
[[nodiscard]] material_tokens
material_for(const QWidget& widget, material value);

/// Role names describe reusable presentation (e.g. "primary", "caption",
/// "segmented", "heading"). Android also offers "compact" and "inline-info"
/// action emphasis; ordinary controls acquire touch geometry from their scope.
/// Object names, native colours and host behavior remain untouched.
void set_presentation_role(QWidget& widget, const QString& role);

/// Existing signed-step and numeric-input treatments. The host supplies the
/// sign/emphasis and available extent; Appearance owns their decoration.
void decorate_step_button(QWidget& widget, int direction, bool emphasised);
void decorate_numeric_figure(QWidget& widget, int extent, bool circular);
} // namespace shared_ui::qt

#endif
