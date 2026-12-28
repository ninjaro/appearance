#ifndef SHARED_UI_QT_ACTION_GROUP_HPP
#define SHARED_UI_QT_ACTION_GROUP_HPP

#include "shared_ui/qt/material.hpp"

#include <QHash>
#include <QList>
#include <QPointer>
#include <QWidget>

class QAction;
class QMenu;
class QToolButton;

namespace shared_ui::qt {
/// Labelled buttons, Felt/Slate pills, or compact icon buttons.
enum class action_variant { labelled, pills, compact };

/// Where actions that do not fit go. Menu moves them to "More actions"; host
/// shows every visible action and reports the full extent as the minimum, so a
/// host with its own fallback (e.g. a separate window) decides instead.
enum class action_overflow { menu, host };

/// Pills are a kit form: System keeps native labelled buttons instead.
[[nodiscard]] presentation_support
action_variant_support(action_variant variant);

[[nodiscard]] bool
action_variant_available(action_variant variant, material value);
[[nodiscard]] action_variant
resolve_action_variant(action_variant requested, material value);

/// A row or column of host-owned commands. The host keeps the actions, their
/// text, enablement, checked state and shortcuts (register those on a window,
/// not here); the group only presents them, and each button follows its action
/// and is named by its text. Actions that do not fit, and in the compact form
/// icon-less actions of QAction::LowPriority, move to a "More actions" menu,
/// so every action stays reachable. Compact shows the rest icon-only when they
/// have an icon, else as short text, and shows each button's tooltip on
/// keyboard focus too. Checked actions are drawn selected: Felt's paper for
/// labelled buttons and gold for pills and compact buttons, Slate's accent,
/// System's platform button.
class action_group final : public QWidget {
    Q_OBJECT
public:
    explicit action_group(QWidget* parent = nullptr);
    ~action_group() override;

    /// A button whose action has an object name is named `<name>_button`.
    void set_actions(const QList<QAction*>& actions);
    [[nodiscard]] QList<QAction*> actions_shown() const;
    [[nodiscard]] QToolButton* button_for(const QAction* action) const;
    /// The one command drawn with emphasis (a kit's gold Start/Pause, Felt's
    /// paper pill).
    void set_primary(QAction* action);

    void set_variant(action_variant variant);

    /// Flat native toolbar controls: 32px desktop / 48px Android targets,
    /// 20px icons and click/keyboard focus. Material decoration stays scoped.
    void set_toolbar_style(bool enabled);

    /// Horizontal rows or a vertical column (an edge rail).
    void set_orientation(Qt::Orientation orientation);

    [[nodiscard]] Qt::Orientation orientation() const { return orientation_; }

    void set_overflow(action_overflow overflow);

    [[nodiscard]] action_overflow overflow() const { return overflow_policy_; }

    /// Labelled buttons show their action's icon beside the text. Pills stay
    /// text-only, as the kits draw them; compact is icon-only regardless.
    void set_icons_visible(bool visible);

    /// Short text kept beside @p action's icon in the compact form, where the
    /// icon alone is ambiguous (e.g. "All" for a copy-to-all command whose
    /// platform icon equals plain copy). Empty removes it.
    void set_compact_text(QAction* action, const QString& text);

    [[nodiscard]] action_variant requested_variant() const {
        return requested_;
    }

    [[nodiscard]] action_variant variant() const;

    void set_presentation(
        material value, platform_profile profile,
        const material_context& context = {}
    );
    [[nodiscard]] material presentation_material() const;

    /// Actions reachable only through the overflow menu right now.
    [[nodiscard]] QList<QAction*> overflow_actions() const;

    [[nodiscard]] QToolButton* overflow_button() const { return more_; }

    [[nodiscard]] QList<QToolButton*> buttons() const { return buttons_; }

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

signals:
    /// Actions moved into or out of the overflow menu.
    void overflow_changed();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void rebuild();
    void restyle();
    void relayout();
    /// Text, accessible name and (in the kits) the recoloured icon of each
    /// button, after its action changed.
    void sync_buttons();
    [[nodiscard]] QMargins frame() const;
    [[nodiscard]] int spacing() const;
    [[nodiscard]] static bool fits_icon_only(const QAction* action);
    [[nodiscard]] bool compact_overflow(const QAction* action) const;
    [[nodiscard]] bool icon_only(const QAction* action) const;
    [[nodiscard]] Qt::ToolButtonStyle button_style(const QAction* action) const;
    /// Extent of @p button along the group's direction, and across it.
    [[nodiscard]] int along(const QToolButton* button) const;
    [[nodiscard]] int across(const QToolButton* button) const;

    QList<QPointer<QAction>> actions_;
    QPointer<QAction> primary_;
    QList<QToolButton*> buttons_;
    QToolButton* more_ = nullptr;
    QMenu* menu_ = nullptr;
    QList<QAction*> overflow_;
    QList<QAction*> previous_overflow_;
    QHash<const QAction*, QString> compact_text_;
    action_variant requested_ = action_variant::labelled;
    action_overflow overflow_policy_ = action_overflow::menu;
    Qt::Orientation orientation_ = Qt::Horizontal;
    material material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    bool icons_visible_ = false;
    bool toolbar_style_ = false;
    bool restyling_ = false;
    material_tokens tokens_;
    material_context context_;
    bool relaying_ = false;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_ACTION_GROUP_HPP
