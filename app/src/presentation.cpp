#include "shared_ui/qt/presentation.hpp"

#include "material_styles.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/answer_panel.hpp"
#include "shared_ui/qt/appearance_editor.hpp"
#include "shared_ui/qt/micro_controls.hpp"
#include "shared_ui/qt/readout_group.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/status_badge.hpp"
#include "shared_ui/qt/style_sheet.hpp"
#include "toolbar_presentation_p.hpp"

#include <QApplication>
#include <QDynamicPropertyChangeEvent>
#include <QEvent>
#include <QRegularExpression>
#include <QStyle>
#include <QTimer>
#include <QToolBar>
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

    QString
    sheet_for(const presentation& value, const presentation_surface surface) {
        if (value.profile == platform_profile::android)
            return {};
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
        const QRegularExpression type(QStringLiteral(
            "(^|[\\s>+~])([A-Za-z_][A-Za-z_0-9]*)(?=[#[:\\s>+~]|$)"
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
    , previous_font_(root.font())
    , selector_(QString::number(reinterpret_cast<quintptr>(this), 16)) {
    if (local_scope(root) != nullptr)
        throw std::invalid_argument(
            "a widget already has a presentation scope"
        );
    if (component(root, current_, false, false))
        throw std::invalid_argument(
            "Appearance components own their presentation; use set_presentation"
        );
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
    if (!root_)
        return;
    refreshing_ = true;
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
    if (auto* toolbar = qobject_cast<QToolBar*>(&widget))
        detail::refresh_toolbar(*toolbar);
    // Containers keep ordinary scope propagation, including profile-only
    // changes that do not emit palette/font events.
    if (auto* panel = qobject_cast<answer_panel*>(&widget))
        panel->restyle();
    if (component(widget, current_, surface_ == presentation_surface::paper))
        return;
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

void presentation_scope::refresh() {
    if (!root_ || refreshing_)
        return;
    refreshing_ = true;
    if (current_.value != material::system)
        register_material_fonts();
    // Native derives from the current system palette/font, preserving only
    // the root's explicit pre-scope overrides (not an ancestor kit's values).
    QPalette palette = previous_palette_.resolve(QApplication::palette());
    QFont font = previous_font_.resolve(QApplication::font());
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
    }
    root_->setPalette(palette);
    root_->setFont(font);
    decorate(*root_);
    const QString sheet = previous_sheet_
        + isolate_sheet(sheet_for(current_, surface_), selector_);
    if (root_->styleSheet() != sheet)
        root_->setStyleSheet(sheet);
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
