#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/editor_panel.hpp"

#include "material_styles.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/answer_panel.hpp"
#include "shared_ui/qt/appearance_editor.hpp"
#include "shared_ui/qt/micro_controls.hpp"
#include "shared_ui/qt/readout_group.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/status_badge.hpp"
#include "shared_ui/qt/style_sheet.hpp"
#include "shared_ui/qt/touch_kit.hpp"
#include "toolbar_presentation_p.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDynamicPropertyChangeEvent>
#include <QEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSlider>
#include <QSpinBox>
#include <QStyle>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVariant>

#include <stdexcept>

namespace shared_ui::qt {
namespace {
    bool has_style_sheet(const QWidget& widget) {
        for (const QWidget* at = &widget; at; at = at->parentWidget())
            if (!at->styleSheet().isEmpty())
                return true;
        return false;
    }

    void repolish(QWidget& widget) {
        if (!has_style_sheet(widget))
            return; // A private selector property must not repolish Native UI.
        widget.style()->unpolish(&widget);
        widget.style()->polish(&widget);
        // QLabel and other Qt widgets cache size hints. Polishing alone does
        // not invalidate those caches after a dynamic selector changes.
        QEvent change(QEvent::StyleChange);
        QCoreApplication::sendEvent(&widget, &change);
        widget.updateGeometry();
        widget.update();
    }

    presentation_scope* local_scope(const QWidget& widget) {
        return dynamic_cast<presentation_scope*>(
            widget.property("appearance_scope_object")
                .value<QPointer<QObject>>()
                .data()
        );
    }

    // A kit scope on a phone themes the native forms its host keeps; System
    // keeps native inheritance and only the per-control touch geometry.
    QString touch_form_sheet(const material value) {
        const auto t = touch_tokens_for(value, QApplication::palette());
        QList<style_token> tokens {
            { QStringLiteral("accent_soft"), css_rgba(t.accent, 0.14) },
            { QStringLiteral("disabled"), css_rgba(t.text, 0.4) },
            { QStringLiteral("line_strong"),
              mix_colors(t.line, t.text, 0.3).name() },
            { QStringLiteral("on_accent"), t.on_accent.name() },
        };
        for (const auto& [name, color] : QList<QPair<QString, QColor>> {
                 { QStringLiteral("surface"), t.surface },
                 { QStringLiteral("raised"), t.raised },
                 { QStringLiteral("line"), t.line },
                 { QStringLiteral("text"), t.text },
                 { QStringLiteral("muted"), t.muted },
                 { QStringLiteral("label"), t.label },
                 { QStringLiteral("accent"), t.accent } })
            tokens.append({ name, color.name() });
        for (const auto& [name, file] : QList<QPair<QString, QString>> {
                 { QStringLiteral("check_on_accent"),
                   QStringLiteral("kit_check_on_accent.svg") },
                 { QStringLiteral("chevron_down"),
                   QStringLiteral("kit_chevron_down.svg") } })
            tokens.append(
                { name,
                  material_resource_path(QStringLiteral("brand/") + file) }
            );
        return apply_style_tokens(
            QString::fromLatin1(detail::touch_forms), tokens
        );
    }

    QString
    sheet_for(const presentation& value, const presentation_surface surface) {
        if (value.profile == platform_profile::android)
            return value.value == material::system
                ? QString()
                : touch_form_sheet(value.value);
        if (value.value == material::system) {
            const auto& c = value.context;
            if (surface != presentation_surface::overlay
                || !c.overlay_surface.isValid() || !c.overlay_text.isValid()
                || !c.overlay_input.isValid())
                return {};
            return QStringLiteral(
                       "QLabel { color: %1; background: transparent; }"
                       "QCheckBox, QComboBox, QSpinBox, QLineEdit { color: %1; "
                       "}"
                       "QComboBox, QSpinBox, QLineEdit { background: %2; }"
                       "QPushButton, QToolButton { background: %3; color: %1; "
                       "border: 1px solid %1; border-radius: 4px; padding: 2px "
                       "6px; }"
                       "QPushButton:checked, QToolButton:checked { background: "
                       "%1; color: %3; }"
                       "QFrame { background: %3; }"
                       "QFrame[appearance_role=\"panel\"], "
                       "QFrame[appearance_role=\"transparent\"] { border: 1px "
                       "solid %1; border-radius: 6px; }"
            )
                .arg(
                    c.overlay_text.name(), c.overlay_input.name(),
                    c.overlay_surface.name(QColor::HexArgb)
                );
        }
        const auto t = tokens_for(
            value.value, value.profile, QApplication::palette(), value.context
        );
        QString sheet;
        if (value.value == material::slate) {
            sheet = QString::fromLatin1(detail::slate_window);
        } else {
            switch (surface) {
            case presentation_surface::window:
                sheet = QString::fromLatin1(detail::felt_window);
                break;
            case presentation_surface::paper:
                sheet = QString::fromLatin1(detail::felt_paper);
                break;
            case presentation_surface::overlay:
                sheet = QString::fromLatin1(detail::felt_overlay);
                break;
            case presentation_surface::instruments:
                sheet = QString::fromLatin1(detail::felt_hud);
                break;
            }
        }
        QList<style_token> tokens {
            { QStringLiteral("gold_line_soft"), css_rgba(t.accent, 0.28) },
            { QStringLiteral("accent_divider"), css_rgba(t.accent, 0.22) },
            { QStringLiteral("accent_caption"), css_rgba(t.accent, 0.65) },
            { QStringLiteral("accent_stamp"), css_rgba(t.accent, 0.75) },
            { QStringLiteral("accent_selection"), css_rgba(t.accent, 0.12) },
            { QStringLiteral("secondary_edge"), css_rgba(t.card, 0.3) },
            { QStringLiteral("negative_glass"),
              css_rgba(t.negative_fill, 0.94) },
            { QStringLiteral("disabled_ink"), css_rgba(t.text, 0.35) },
            { QStringLiteral("quiet_ink"), css_rgba(t.text, 0.62) },
            { QStringLiteral("gold_line"), css_rgba(t.accent, 0.45) },
            { QStringLiteral("gold_soft"), css_rgba(t.accent, 0.16) },
            { QStringLiteral("gold_light"), t.focus.name() },
            { QStringLiteral("gold"), t.accent.name() },
            { QStringLiteral("ink"), t.window.name() },
            { QStringLiteral("deep_glass"), css_rgba(t.panel, 0.94) },
            { QStringLiteral("deep"), t.panel.name() },
            { QStringLiteral("line_strong"),
              mix_colors(t.separator, t.text, 0.18).name() },
            { QStringLiteral("muted_dim"),
              mix_colors(t.muted, t.window, 0.45).name() },
            { QStringLiteral("dim"), t.quiet.name() },
            { QStringLiteral("table"), t.surface.name() },
            { QStringLiteral("right"), t.success_fill.name() },
            { QStringLiteral("wrong"), t.negative_fill.name() },
            { QStringLiteral("paper"), t.card.name() },
            { QStringLiteral("card_recess"), t.card_recess.name() },
            { QStringLiteral("paper_ink"), t.card_text.name() },
            { QStringLiteral("ui"), t.font_family },
            { QStringLiteral("mono"), t.mono_family },
        };
        for (const auto& [name, color] : QList<QPair<QString, QColor>> {
                 { QStringLiteral("window"), t.window },
                 { QStringLiteral("surface"), t.surface },
                 { QStringLiteral("panel"), t.panel },
                 { QStringLiteral("inset"), t.inset },
                 { QStringLiteral("line"),
                   value.value == material::felt ? t.separator : t.line },
                 { QStringLiteral("text"), t.text },
                 { QStringLiteral("muted"), t.muted },
                 { QStringLiteral("focus"), t.focus },
                 { QStringLiteral("control"), t.control },
                 { QStringLiteral("on_primary"), t.on_primary },
                 { QStringLiteral("canvas"), t.canvas },
                 { QStringLiteral("toolbar"), t.toolbar },
                 { QStringLiteral("separator"), t.separator },
                 { QStringLiteral("raised"), t.raised },
                 { QStringLiteral("selection"), t.selection },
                 { QStringLiteral("disabled_text"), t.disabled_text },
                 { QStringLiteral("success_fill"), t.success_fill } })
            tokens.append({ name, color.name() });
        for (const auto& [name, file] : QList<QPair<QString, QString>> {
                 { QStringLiteral("knob_off"),
                   QStringLiteral("kit_switch_knob_off.svg") },
                 { QStringLiteral("knob_on"),
                   QStringLiteral("kit_switch_knob_on.svg") },
                 { QStringLiteral("chevron"),
                   QStringLiteral("kit_chevron.svg") },
                 { QStringLiteral("plus"), QStringLiteral("kit_plus.svg") },
                 { QStringLiteral("minus"), QStringLiteral("kit_minus.svg") },
                 { QStringLiteral("check"), QStringLiteral("kit_check.svg") } })
            tokens.append(
                { name,
                  material_resource_path(QStringLiteral("brand/") + file) }
            );
        return apply_style_tokens(sheet, tokens);
    }

    // Tag every simple widget selector, before its pseudo/subcontrol suffix.
    // Unlike a root-descendant prefix this cannot leak into an independently
    // scoped Native preview or popup parented under a kit window.
    QString isolate_sheet(const QString& sheet, const QString& id) {
        // ".QLabel" (that class exactly, not a kit subclass) is tagged too.
        const QRegularExpression type(QStringLiteral(
            "(^|[\\s>+~])(\\.?[A-Za-z_][A-Za-z_0-9]*)(?=[#[:\\s>+~]|$)"
        ));
        QString result;
        qsizetype at = 0;
        while (at < sheet.size()) {
            const qsizetype open = sheet.indexOf(u'{', at);
            if (open < 0)
                break;
            const qsizetype close = sheet.indexOf(u'}', open);
            if (close < 0)
                break;
            const auto selectors = sheet.mid(at, open - at).split(u',');
            QStringList scoped;
            for (QString selector : selectors) {
                selector.replace(
                    type,
                    QStringLiteral("\\1\\2[appearance_scope=\"%1\"]").arg(id)
                );
                scoped.append(selector);
            }
            result += scoped.join(u',') + sheet.mid(open, close - open + 1);
            at = close + 1;
        }
        return result;
    }

    constexpr auto original_control_sheet = "appearance_touch_original_sheet";
    constexpr auto applied_control_sheet = "appearance_touch_applied_sheet";
    constexpr auto original_control_palette
        = "appearance_touch_original_palette";
    constexpr auto applied_control_palette = "appearance_touch_applied_palette";

    void restore_control(
        QWidget& widget, const QSize& previous, const QSize& applied
    ) {
        const auto last_palette = widget.property(applied_control_palette);
        QPalette restore_palette = widget.palette();
        if (last_palette.isValid()) {
            const auto last = last_palette.value<QPalette>();
            bool edited = restore_palette.resolveMask() != last.resolveMask();
            for (int group = 0; group < QPalette::NColorGroups && !edited;
                 ++group)
                for (int role = 0; role < QPalette::NColorRoles; ++role) {
                    const auto cg = static_cast<QPalette::ColorGroup>(group);
                    const auto cr = static_cast<QPalette::ColorRole>(role);
                    if (restore_palette.isBrushSet(cg, cr)
                        && restore_palette.brush(cg, cr)
                            != last.brush(cg, cr)) {
                        edited = true;
                        break;
                    }
                }
            // Changes to inherited system colours are not explicit host edits.
            if (!edited)
                restore_palette = widget.property(original_control_palette)
                                      .value<QPalette>();
        }
        if (widget.minimumSize() == applied)
            widget.setMinimumSize(previous);
        const auto sheet = widget.property(applied_control_sheet);
        if (sheet.isValid() && widget.styleSheet() == sheet.toString())
            widget.setStyleSheet(
                widget.property(original_control_sheet).toString()
            );
        // Unpolish can overwrite the palette; preserve host edits before it.
        if (last_palette.isValid())
            widget.setPalette(restore_palette);
        for (const auto* key :
             { original_control_sheet, applied_control_sheet,
               original_control_palette, applied_control_palette,
               detail::toolbar_original_minimum })
            widget.setProperty(key, {});
    }

    void release_controls(auto& states, QWidget& subtree) {
        for (auto it = states.begin(); it != states.end();) {
            if (it->widget
                && (it->widget == &subtree
                    || subtree.isAncestorOf(it->widget))) {
                restore_control(*it->widget, it->previous, it->applied);
                it = states.erase(it);
            } else
                ++it;
        }
    }

    QString
    touch_sheet(const QWidget& widget, const presentation_surface surface) {
        if (qobject_cast<const QToolButton*>(&widget)
            && qobject_cast<QToolBar*>(widget.parentWidget()))
            return {}; // QToolBar's local rules own its Qt-created buttons.
        if (qobject_cast<const QPushButton*>(&widget)
            || qobject_cast<const QToolButton*>(&widget)) {
            QString sheet = qobject_cast<const QToolButton*>(&widget)
                ? QStringLiteral(
                      "QToolButton { padding: 2px; icon-size: 22px; }"
                  )
                : QStringLiteral(
                      "QPushButton { padding: 8px 14px; icon-size: 22px; }"
                  );
            sheet += QStringLiteral(
                "QAbstractButton[appearance_role=\"primary\"] { padding: 10px "
                "18px; "
                "border-radius: 14px; font-weight: 600; }"
                "QAbstractButton[appearance_role=\"secondary\"] { padding: 8px "
                "14px; "
                "border-radius: 12px; font-weight: 600; }"
                "QAbstractButton[appearance_role=\"compact\"] { padding: 8px "
                "10px; "
                "border-radius: 12px; font-weight: 500; }"
                "QAbstractButton[appearance_role=\"inline-info\"] { padding: "
                "6px "
                "10px; "
                "border-radius: 10px; font-weight: 500; }"
            );
            if (surface == presentation_surface::overlay)
                sheet += QStringLiteral(
                    "QAbstractButton[appearance_role=\"primary\"] { padding: "
                    "8px "
                    "14px; "
                    "border-radius: 12px; }"
                );
            return sheet;
        }
        if (qobject_cast<const QSpinBox*>(&widget))
            return QStringLiteral(
                "QSpinBox { padding: 8px 12px; }"
                "QSpinBox::up-button, QSpinBox::down-button { width: 36px; }"
            );
        if (qobject_cast<const QComboBox*>(&widget))
            return QStringLiteral(
                "QComboBox { padding: 8px 12px; }"
                "QComboBox::drop-down { width: 40px; }"
            );
        if (qobject_cast<const QCheckBox*>(&widget))
            return QStringLiteral(
                "QCheckBox { spacing: 12px; padding: 8px 0; }"
                "QCheckBox::indicator { width: 24px; height: 24px; }"
            );
        if (qobject_cast<const QSlider*>(&widget))
            return QStringLiteral(
                "QSlider::groove:horizontal { height: 8px; border-radius: 4px; "
                "}"
                "QSlider::handle:horizontal { width: 28px; margin: -10px 0; }"
            );
        if (qobject_cast<const QToolBar*>(&widget))
            return QStringLiteral(
                "QToolBar { spacing: 2px; padding: 2px; }"
                "QToolButton { padding: 2px; }"
            );
        return {};
    }

    QSize
    touch_minimum(const QWidget& widget, const presentation_surface surface) {
        const bool tool = qobject_cast<const QToolButton*>(&widget) != nullptr;
        if (const auto* button = qobject_cast<const QToolButton*>(&widget);
            button && qobject_cast<QToolBar*>(widget.parentWidget()))
            return detail::toolbar_touch_minimum(*button);
        if (tool || qobject_cast<const QPushButton*>(&widget)) {
            const int width = tool ? 48 : 0;
            const auto role = widget.property("appearance_role").toString();
            if (role == QStringLiteral("primary"))
                return { width,
                         surface == presentation_surface::overlay ? 44 + 16
                                                                  : 48 + 20 };
            if (role == QStringLiteral("secondary"))
                return { width, 44 + 16 };
            if (role == QStringLiteral("compact"))
                return { width, 40 + 16 };
            if (role == QStringLiteral("inline-info"))
                return { width, 38 + 12 };
            return { width, 48 };
        }
        if (qobject_cast<const QToolBar*>(&widget))
            return { 0, 72 };
        if (qobject_cast<const QSpinBox*>(&widget)
            || qobject_cast<const QComboBox*>(&widget)
            || (qobject_cast<const QLineEdit*>(&widget)
                // The editor inside a spin box or combo box is sized by it.
                && !qobject_cast<QAbstractSpinBox*>(widget.parentWidget())
                && !qobject_cast<QComboBox*>(widget.parentWidget()))
            || qobject_cast<const QCheckBox*>(&widget)
            || qobject_cast<const QRadioButton*>(&widget)
            || qobject_cast<const QSlider*>(&widget))
            return { 0, 48 };
        return {};
    }

    bool component(
        QWidget& widget, const presentation& value, const bool paper,
        const bool apply = true
    ) {
        if (qobject_cast<appearance_editor*>(&widget))
            return true; // editor owns its independent preview
        if (auto* actions = qobject_cast<action_group*>(&widget)) {
            if (apply)
                actions->set_presentation(
                    value.value, value.profile, value.context
                );
        } else if (auto* readout = qobject_cast<readout_group*>(&widget)) {
            if (apply)
                readout->set_presentation(
                    value.value, value.profile, value.context
                );
        } else if (auto* section = qobject_cast<settings_section*>(&widget)) {
            if (apply)
                section->set_presentation(
                    value.value, value.profile, value.context
                );
        } else if (auto* badge = qobject_cast<status_badge*>(&widget)) {
            if (apply)
                badge->set_presentation(
                    value.value, value.profile, value.context
                );
        } else if (auto* step = qobject_cast<stepper*>(&widget)) {
            if (apply)
                step->set_presentation(
                    value.value, value.profile, paper, value.context
                );
        } else if (auto* toggle = qobject_cast<toggle_switch*>(&widget)) {
            if (apply)
                toggle->set_presentation(
                    value.value, value.profile, paper, value.context
                );
        } else
            return false;
        return true;
    }

    // The font @p widget's host set on it, or an empty font. A widget that
    // only inherits still reports the application font's attributes as set
    // (a phone kit sets family and size), and recording those would pin the
    // size the scope saw when the reader's text scale changes later.
    QFont host_font(const QWidget& widget) {
        if (widget.testAttribute(Qt::WA_SetFont))
            return widget.font();
        QFont none;
        none.setResolveMask(0);
        return none;
    }

    void restore_components(QWidget& widget, const presentation& value) {
        if (auto* toolbar = qobject_cast<QToolBar*>(&widget))
            detail::refresh_toolbar(*toolbar);
        if (local_scope(widget) != nullptr || component(widget, value, false))
            return;
        for (auto* child : widget.findChildren<QWidget*>(
                 QString(), Qt::FindDirectChildrenOnly
             ))
            restore_components(*child, value);
    }
} // namespace

presentation_scope::presentation_scope(QWidget& root)
    : root_(&root)
    , previous_sheet_(root.styleSheet())
    , previous_palette_(root.palette())
    , previous_font_(host_font(root))
    , selector_(QString::number(reinterpret_cast<quintptr>(this), 16)) {
    if (local_scope(root) != nullptr)
        throw std::invalid_argument(
            "a widget already has a presentation scope"
        );
    if (component(root, current_, false, false))
        throw std::invalid_argument(
            "Appearance components own their presentation; use set_presentation"
        );
    // A new nested scope takes over already decorated controls. Release the
    // ancestor's local overrides before capturing this root's host baseline.
    for (auto* at = root.parentWidget(); at; at = at->parentWidget())
        if (auto* enclosing = local_scope(*at)) {
            if (!enclosing->refreshing_) {
                release_controls(enclosing->touch_geometry_, root);
                enclosing->schedule_refresh();
                previous_sheet_ = root.styleSheet();
                previous_palette_ = root.palette();
                previous_font_ = host_font(root);
            }
            break;
        }
    // QWidget destroys children before QObject clears QPointer. Logical
    // ownership through destroyed avoids restoring a half-destroyed tree.
    root.setProperty(
        "appearance_scope_object", QVariant::fromValue(QPointer<QObject>(this))
    );
    connect(&root, &QObject::destroyed, this, [this] {
        root_.clear();
        delete this;
    });
    root.installEventFilter(this);
}

presentation_scope::~presentation_scope() {
    if (window_)
        window_->removeEventFilter(this);
    if (!root_)
        return;
    refreshing_ = true;
    restore_touch_geometry();
    presentation_scope* enclosing = nullptr;
    for (auto* at = root_->parentWidget(); at; at = at->parentWidget()) {
        if (auto* owner = local_scope(*at)) {
            enclosing = owner;
            break;
        }
        if (component(*at, current_, false, false))
            break;
    }
    root_->setProperty("appearance_scope_object", QVariant());
    if (root_->styleSheet() != previous_sheet_)
        root_->setStyleSheet(previous_sheet_);
    root_->setPalette(previous_palette_);
    root_->setFont(previous_font_);
    restore_components(
        *root_,
        enclosing ? enclosing->current()
                  : presentation { material::system, current_.profile, {} }
    );
    const auto widgets = root_->findChildren<QWidget*>();
    for (auto* widget : widgets)
        if (widget->property("appearance_scope").toString() == selector_)
            widget->setProperty("appearance_scope", QVariant());
    root_->setProperty("appearance_scope", QVariant());
    // A released override rejoins its enclosing container synchronously. The
    // parent must retag/repolish it; clearing our selector alone leaves stale
    // Native size hints and excludes it from the parent's material rules.
    if (enclosing)
        enclosing->refresh();
}

void presentation_scope::apply(
    const presentation& value, const presentation_surface surface
) {
    current_ = value;
    current_.value = resolve_material(value.value, value.profile);
    surface_ = surface;
    refresh();
}

void presentation_scope::decorate(QWidget& widget) {
    if (&widget != root_ && local_scope(widget))
        return;
    widget.installEventFilter(this);
    if (current_.profile == platform_profile::android
        && qobject_cast<QToolButton*>(&widget)
        && qobject_cast<QToolBar*>(widget.parentWidget())
        && !widget.property(detail::toolbar_original_minimum).isValid())
        widget.setProperty(
            detail::toolbar_original_minimum, widget.minimumSize()
        );
    if (auto* toolbar = qobject_cast<QToolBar*>(&widget))
        detail::refresh_toolbar(*toolbar);
    // Containers keep ordinary scope propagation, including profile-only
    // changes that do not emit palette/font events.
    if (auto* editor = qobject_cast<editor_panel*>(&widget))
        editor->restyle();
    if (auto* panel = qobject_cast<answer_panel*>(&widget))
        panel->restyle();
    if (component(widget, current_, surface_ == presentation_surface::paper))
        return;
    // Under a style sheet Qt resolves a widget's font when it is polished and
    // never again when the application font changes, so a reader's new text
    // size reached only windows. Native widgets that merely inherit resolve
    // it again; fonts a host set stay.
    if (&widget != root_ && widget.testAttribute(Qt::WA_StyleSheet)
        && !widget.testAttribute(Qt::WA_SetFont)) {
        QFont inherited;
        inherited.setResolveMask(0);
        widget.setFont(inherited);
    }
    if (current_.profile == platform_profile::android
        && touch_minimum(widget, surface_).isValid())
        touch_controls_.append(&widget);
    const bool changed
        = widget.property("appearance_scope").toString() != selector_;
    widget.setProperty("appearance_scope", selector_);
    if (changed) {
        repolish(widget);
    }
    const auto children
        = widget.findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (auto* child : children)
        decorate(*child);
}

void presentation_scope::restore_touch_geometry() {
    for (const auto& state : touch_geometry_)
        if (state.widget)
            restore_control(*state.widget, state.previous, state.applied);
    touch_geometry_.clear();
    touch_controls_.clear();
}

void presentation_scope::refresh() {
    if (!root_ || refreshing_)
        return;
    refreshing_ = true;
    if (auto* window = root_->window(); window != window_) {
        if (window_)
            window_->removeEventFilter(this);
        window_ = window != root_ ? window : nullptr;
        if (window_)
            window_->installEventFilter(this);
    }
    // Restore before unpolishing CSS, so Qt never caches a touch minimum as
    // a host's original minimum. Explicit host edits win over our last value.
    restore_touch_geometry();
    if (current_.value != material::system)
        register_material_fonts();
    // Native derives from the current system palette/font, preserving only
    // the root's explicit pre-scope overrides (not an ancestor kit's values).
    QPalette palette = previous_palette_.resolve(QApplication::palette());
    QFont font = previous_font_.resolve(QApplication::font());
    // A phone kit scope carries the kit's palette, so its native forms read
    // the same inks wherever it is shown (a phone window, the Studio).
    if (current_.value != material::system
        && current_.profile == platform_profile::android)
        palette = previous_palette_.resolve(touch_palette(
            touch_tokens_for(current_.value, palette, current_.context)
        ));
    if (current_.value != material::system
        && current_.profile != platform_profile::android) {
        const auto t = tokens_for(
            current_.value, current_.profile, palette, current_.context
        );
        const bool paper = surface_ == presentation_surface::paper;
        const QColor ground = paper ? t.card : t.window;
        const QColor ink = paper ? t.card_text : t.text;
        palette.setColor(QPalette::Window, ground);
        palette.setColor(QPalette::WindowText, ink);
        palette.setColor(QPalette::Base, paper ? QColor(Qt::white) : t.panel);
        palette.setColor(QPalette::Text, ink);
        palette.setColor(QPalette::Button, paper ? t.card : t.control);
        palette.setColor(QPalette::ButtonText, ink);
        palette.setColor(QPalette::Highlight, t.primary);
        palette.setColor(QPalette::HighlightedText, t.on_primary);
        palette.setColor(
            QPalette::Disabled, QPalette::WindowText, t.disabled_text
        );
        palette.setColor(QPalette::Disabled, QPalette::Text, t.disabled_text);
        palette.setColor(
            QPalette::Disabled, QPalette::ButtonText, t.disabled_text
        );
        font.setFamily(t.font_family);
    }
    if (surface_ == presentation_surface::overlay
        && current_.value == material::system
        && current_.context.overlay_surface.isValid()
        && current_.context.overlay_text.isValid()
        && current_.context.overlay_input.isValid()) {
        palette.setColor(QPalette::Window, current_.context.overlay_surface);
        palette.setColor(QPalette::WindowText, current_.context.overlay_text);
        palette.setColor(QPalette::ButtonText, current_.context.overlay_text);
        palette.setColor(QPalette::Text, current_.context.overlay_text);
        palette.setColor(QPalette::Button, current_.context.overlay_surface);
        palette.setColor(QPalette::Base, current_.context.overlay_input);
        // The overlay context supplies enabled ink, not a disabled-state
        // colour policy. Retain native Android ink unless the host explicitly
        // supplied a disabled brush on this root.
        if (current_.profile == platform_profile::android)
            for (const auto role :
                 { QPalette::WindowText, QPalette::Text, QPalette::ButtonText })
                palette.setBrush(
                    QPalette::Disabled, role,
                    previous_palette_.isBrushSet(QPalette::Disabled, role)
                        ? previous_palette_.brush(QPalette::Disabled, role)
                        : QApplication::palette().brush(
                              QPalette::Disabled, role
                          )
                );
    }
    root_->setPalette(palette);
    root_->setFont(font);
    decorate(*root_);
    applied_sheet_ = previous_sheet_
        + isolate_sheet(sheet_for(current_, surface_), selector_);
    if (root_->styleSheet() != applied_sheet_)
        root_->setStyleSheet(applied_sheet_);
    // Qt stylesheet unpolish can reset inherited palette/font values. Apply
    // the resolved host overrides after that transition, not before it.
    root_->setPalette(palette);
    root_->setFont(font);
    for (const auto& control : touch_controls_) {
        if (!control)
            continue;
        const auto native_minimum
            = control->property(detail::toolbar_original_minimum);
        const auto previous = native_minimum.isValid() ? native_minimum.toSize()
                                                       : control->minimumSize();
        const auto previous_palette = control->palette();
        const auto previous_sheet = control->styleSheet();
        const auto sheet = previous_sheet
            + isolate_sheet(touch_sheet(*control, surface_), selector_);
        control->setProperty(original_control_sheet, previous_sheet);
        control->setProperty(applied_control_sheet, sheet);
        if (control->styleSheet() != sheet)
            control->setStyleSheet(sheet);
        // A local stylesheet can otherwise replace inherited overlay colours
        // with QApplication's palette. Preserve all native colour groups,
        // including disabled ink, and restore the original resolve mask later.
        QPalette control_palette = previous_palette;
        for (const auto group :
             { QPalette::Active, QPalette::Inactive, QPalette::Disabled })
            for (const auto role :
                 { QPalette::Window, QPalette::WindowText, QPalette::Base,
                   QPalette::Text, QPalette::Button, QPalette::ButtonText })
                control_palette.setBrush(
                    group, role, previous_palette.brush(group, role)
                );
        control->setProperty(original_control_palette, previous_palette);
        control->setProperty(applied_control_palette, control_palette);
        control->setPalette(control_palette);
        if (control == root_)
            applied_sheet_ = sheet;
        const auto applied
            = previous.expandedTo(touch_minimum(*control, surface_))
                  .boundedTo(control->maximumSize());
        touch_geometry_.append({ control, previous, applied });
        control->setMinimumSize(applied);
    }
    root_->updateGeometry();
    root_->update();
    refreshing_ = false;
}

void presentation_scope::schedule_refresh() {
    if (queued_ || refreshing_)
        return;
    queued_ = true;
    QTimer::singleShot(0, this, [this] {
        queued_ = false;
        refresh();
    });
}

bool presentation_scope::eventFilter(QObject* object, QEvent* event) {
    if (object == window_ && object != root_) {
        if (event->type() == QEvent::ApplicationFontChange
            || event->type() == QEvent::ApplicationPaletteChange)
            schedule_refresh();
        return QObject::eventFilter(object, event);
    }
    if (event->type() == QEvent::ParentChange && !refreshing_ && root_)
        if (auto* widget = qobject_cast<QWidget*>(object);
            widget && widget != root_ && !root_->isAncestorOf(widget)) {
            // Only retire controls we actually decorated. A whole-tree refresh
            // here can polish a QToolBar while its constructor creates QMenu.
            release_controls(touch_geometry_, *widget);
        }
    if (object == root_ && !refreshing_) {
        // Host changes made during a scope remain host-owned. Do not restore
        // a construction-time snapshot over a later explicit preference.
        if (event->type() == QEvent::StyleChange
            && root_->styleSheet() != applied_sheet_) {
            previous_sheet_ = root_->styleSheet();
            schedule_refresh();
        } else if (event->type() == QEvent::PaletteChange) {
            previous_palette_ = root_->palette();
            schedule_refresh();
        } else if (event->type() == QEvent::FontChange) {
            previous_font_ = host_font(*root_);
            schedule_refresh();
        }
    }
    if (event->type() == QEvent::ChildAdded) {
        auto* parent_widget = qobject_cast<QWidget*>(object);
        if (!parent_widget
            || !component(*parent_widget, current_, false, false))
            if (const auto* child_event = dynamic_cast<QChildEvent*>(event))
                if (auto* child = child_event->child())
                    child->installEventFilter(this);
    }
    if (event->type() == QEvent::Polish && !refreshing_) {
        if (auto* widget = qobject_cast<QWidget*>(object)) {
            auto* owner = widget;
            while (owner && local_scope(*owner) == nullptr) {
                if (owner != widget
                    && component(*owner, current_, false, false)) {
                    owner = nullptr; // Never enter a component's private tree.
                    break;
                }
                owner = owner->parentWidget();
            }
            if (owner && local_scope(*owner) == this) {
                // Resolve selectors before the first layout measures a new
                // widget, not during a later unrelated appearance edit.
                refreshing_ = true;
                decorate(*widget);
                refreshing_ = false;
            }
        }
    }
    switch (event->type()) {
    case QEvent::ChildAdded:
    case QEvent::ChildRemoved:
        // Only widgets are decorated. Helper objects (style animations,
        // timers, layouts) come and go while a refresh restyles the tree;
        // following them made every refresh schedule the next one.
        if (const auto* child_event = dynamic_cast<QChildEvent*>(event);
            child_event && child_event->child()
            && child_event->child()->isWidgetType())
            schedule_refresh();
        break;
    case QEvent::ParentChange:
    case QEvent::ApplicationPaletteChange:
    case QEvent::ApplicationFontChange:
        schedule_refresh();
        break;
    case QEvent::DynamicPropertyChange:
        if (const auto* change
            = dynamic_cast<QDynamicPropertyChangeEvent*>(event);
            change != nullptr && change->propertyName() == "appearance_role")
            schedule_refresh();
        break;
    default:
        break;
    }
    return QObject::eventFilter(object, event);
}

void apply_presentation(
    QWidget& root, const presentation& value, const presentation_surface surface
) {
    auto* scope = local_scope(root);
    if (!scope)
        scope = new presentation_scope(root);
    scope->apply(value, surface);
}

presentation presentation_for(const QWidget& widget) {
    for (const QWidget* at = &widget; at; at = at->parentWidget())
        if (const auto* scope = local_scope(*at))
            return scope->current();
#ifdef Q_OS_ANDROID
    return { material::system, platform_profile::android, {} };
#else
    return {};
#endif
}

material_tokens material_for(const QWidget& widget) {
    return material_for(widget, presentation_for(widget).value);
}

material_tokens material_for(const QWidget& widget, const material value) {
    if (value != material::system)
        register_material_fonts();
    const auto scope = presentation_for(widget);
    return tokens_for(value, scope.profile, widget.palette(), scope.context);
}

void set_presentation_role(QWidget& widget, const QString& role) {
    if (widget.property("appearance_role").toString() == role)
        return;
    widget.setProperty("appearance_role", role);
    repolish(widget);
}

void decorate_step_button(
    QWidget& widget, const int direction, const bool emphasised
) {
    const auto value = presentation_for(widget);
    if (value.profile == platform_profile::android)
        return;
    if (value.value != material::felt) {
        widget.setStyleSheet(QStringLiteral(
            "QPushButton { border-radius: 18px; min-width: 36px; min-height: "
            "36px; padding: 0px; font-weight: 600; }"
        ));
        return;
    }
    const auto t = material_for(widget);
    const QColor fill = direction < 0
        ? (emphasised ? t.negative_fill : QColor(0x8d, 0x42, 0x34))
        : (emphasised ? t.success_fill : QColor(0x2a, 0x7a, 0x66));
    widget.setStyleSheet(
        QStringLiteral(
            "QPushButton { border-radius: 22px; min-width: 38px; max-width: "
            "38px; min-height: 38px; max-height: 38px; padding: 0px; "
            "font-family: \"%1\"; font-size: 14px; color: white; background: "
            "%2; border: 3px dashed %3; }"
            "QPushButton:hover { border-style: solid; } QPushButton:focus { "
            "border: 3px solid %4; }"
            "QPushButton:disabled { background: transparent; color: %5; "
            "border-color: %6; }"
        )
            .arg(
                t.mono_family, fill.name(),
                css_rgba(t.card, emphasised ? 0.55 : 0.45), t.accent.name(),
                t.disabled_text.name(), t.separator.name()
            )
    );
}

void decorate_numeric_figure(
    QWidget& widget, const int extent, const bool circular
) {
    if (presentation_for(widget).profile == platform_profile::android)
        return;
    QString sheet;
    if (presentation_for(widget).value == material::felt) {
        if (circular) {
            const auto t = material_for(widget);
            sheet = QStringLiteral(
                        "background: %1; color: %2; font-size: %3px; border: "
                        "2px solid %2; border-radius: %4px; min-width: %5px; "
                        "max-width: %5px; min-height: %5px; max-height: %5px; "
                        "padding: 0px;"
            )
                        .arg(t.panel.name(), t.accent.name())
                        .arg(extent * 34 / 88)
                        .arg(extent / 2)
                        .arg(extent - 4);
        } else {
            sheet = QStringLiteral(
                        "font-size: %1px; min-width: %2px; max-width: %3px;"
            )
                        .arg(extent)
                        .arg(extent * 2)
                        .arg(extent * 3);
        }
    }
    if (widget.styleSheet() != sheet)
        widget.setStyleSheet(sheet);
}

} // namespace shared_ui::qt
