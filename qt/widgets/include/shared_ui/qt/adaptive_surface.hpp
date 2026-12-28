#ifndef SHARED_UI_QT_ADAPTIVE_SURFACE_HPP
#define SHARED_UI_QT_ADAPTIVE_SURFACE_HPP

#include <QObject>
#include <QPointer>
#include <QRect>
#include <functional>

class QDialog;
class QToolButton;
class QWidget;

namespace shared_ui::qt {
enum class surface_overflow { compact_trigger, window };

/// Hosts one existing widget, never a copy or a draft model. The home owns this
/// attachment. Content temporarily belongs to the window while it is open.
/// Permissions, active child widgets and preferred input remain host decisions.
class adaptive_surface final : public QObject {
    Q_OBJECT
public:
    adaptive_surface(
        QWidget& home, QWidget& content,
        surface_overflow overflow = surface_overflow::compact_trigger
    );
    ~adaptive_surface() override;
    /// Owned by this attachment. If home is smaller than the required touch
    /// target, the trigger is placed in the nearest containing ancestor.
    [[nodiscard]] QToolButton* trigger() const;
    [[nodiscard]] QDialog* window() const;
    void set_description(const QString& text, const QString& description);
    void set_window_title(const QString& title);
    void set_preferred_focus(QWidget* widget);
    /// Revalidate host permission at activation, even if display state has not
    /// refreshed yet. No operation/phase policy belongs to this component.
    void set_open_permission(std::function<bool()> permission);
    /// Empty alignment fills the inline area; otherwise uses measured extent.
    /// An open window remains open through resizing until explicitly closed.
    void place_in(
        const QRect& available, bool visible = true, bool may_open = true,
        Qt::Alignment alignment = {}
    );
    void open();
    void dismiss();

signals:
    void opened(QDialog* window);
    void closed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refresh();
    void restore(QDialog* window);
    void schedule();
    QPointer<QWidget> home_;
    QPointer<QWidget> content_;
    QPointer<QWidget> preferred_;
    QPointer<QWidget> previous_focus_;
    QPointer<QToolButton> trigger_;
    QPointer<QDialog> window_;
    QString title_;
    std::function<bool()> permission_;
    QRect available_;
    Qt::Alignment alignment_;
    surface_overflow overflow_;
    bool visible_ = false;
    bool allowed_ = false;
    bool refreshing_ = false;
    bool queued_ = false;
    bool window_active_ = false;
};
} // namespace shared_ui::qt
#endif
