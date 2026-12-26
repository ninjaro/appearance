#include "shared_ui/qt/action_group.hpp"

#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/icons.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QAction>
#include <QEvent>
#include <QFocusEvent>
#include <QMenu>
#include <QPainter>
#include <QScopedValueRollback>
#include <QStyle>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QToolButton>
#include <QToolTip>

#include <algorithm>
#include <utility>

namespace shared_ui::qt {
presentation_support action_variant_support(const action_variant variant) {
    return variant == action_variant::pills
        ? presentation_support { {}, { material::felt, material::slate } }
        : presentation_support {};
}

bool action_variant_available(
    const action_variant variant, const material value
) {
    return action_variant_support(variant).allows(
        value, platform_profile::desktop_qt
    );
}

action_variant
resolve_action_variant(const action_variant requested, const material value) {
    return action_variant_available(requested, value)
        ? requested
        : action_variant::labelled;
}

namespace {
    QAccessibleInterface* group_factory(const QString& key, QObject* object) {
        if (key == QLatin1String("shared_ui::qt::action_group"))
            if (auto* widget = qobject_cast<QWidget*>(object))
                return new QAccessibleWidget(widget, QAccessible::ToolBar);
        return nullptr;
    }

    // Fill and ink of a checked button. Felt selects its pills and rail in
    // gold and its labelled buttons in paper (the kit's D-BAR forms); Slate
    // selects with its accent.
    std::pair<QColor, QColor> selected_colors(
        const material_tokens& t, const material shown,
        const action_variant form
    ) {
        if (shown != material::felt)
            return { t.focus, t.on_primary };
        if (form == action_variant::labelled)
            return { t.card, t.card_text };
        return { t.accent, t.on_primary };
    }

    QString plain(const QString& text) {
        QString result = text;
        result.replace(QLatin1String("&&"), QStringLiteral("\x01"));
        result.remove(u'&');
        result.replace(QChar(1), u'&');
        return result;
    }

    // Kit buttons; System installs none of this and keeps the platform's
    // buttons.
    constexpr char kit_sheet[] = R"(
QToolButton {
    border: 1px solid $edge$; border-radius: $radius$px;
    background: $face$; color: $text$;
    padding: $pad$; font-family: "$font$"; font-size: $size$px;
}
QToolButton:hover { background: $hover$; }
QToolButton:pressed { background: $press$; border-color: $focus$; }
QToolButton:checked { background: $checked$; color: $on_checked$; border-color: $checked$; }
QToolButton:disabled { color: $disabled$; }
QToolButton:focus { border: 1px dashed $focus$; }
QToolButton[primary="true"] {
    background: $primary$; color: $on_primary$; border-color: $primary$;
    font-weight: 600;
}
QToolButton[primary="true"]:checked { background: $primary_checked$; border-color: $primary_checked$; }
QToolButton[primary="true"]:focus { border: 1px dashed $on_primary$; }
QToolButton[primary="true"]:disabled { background: $primary_dim$; }
QToolButton::menu-indicator { image: none; width: 0; }
QToolButton#shared_ui_more { padding: 0px; }
)";
} // namespace

action_group::action_group(QWidget* parent)
    : QWidget(parent) {
    static const bool factory_installed
        = (QAccessible::installFactory(group_factory), true);
    Q_UNUSED(factory_installed);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    more_ = new QToolButton(this);
    more_->setObjectName(QStringLiteral("shared_ui_more"));
    more_->setPopupMode(QToolButton::InstantPopup);
    more_->setToolButtonStyle(Qt::ToolButtonIconOnly);
    more_->setAccessibleName(tr("More actions"));
    more_->setToolTip(tr("More actions"));
    menu_ = new QMenu(this);
    more_->setMenu(menu_);
    more_->hide();
    restyle();
}

action_group::~action_group() {
    // Actions parented to this group die in ~QWidget; they must not call back
    // into a group that is already being torn down.
    for (const QPointer<QAction>& action : actions_)
        if (action)
            disconnect(action, nullptr, this, nullptr);
}

void action_group::set_actions(const QList<QAction*>& actions) {
    for (const QPointer<QAction>& old : actions_)
        if (old)
            disconnect(old, nullptr, this, nullptr);
    actions_.clear();
    for (QAction* action : actions) {
        actions_.append(action);
        // Text, icon or visibility changes alter what fits. The button has
        // already copied the action's state when this runs.
        connect(action, &QAction::changed, this, [this] { restyle(); });
        connect(action, &QObject::destroyed, this, [this, action] {
            compact_text_.remove(action);
            rebuild();
        });
    }
    rebuild();
}

QList<QAction*> action_group::actions_shown() const {
    QList<QAction*> shown;
    for (const QToolButton* button : buttons_)
        if (!button->isHidden() && button->defaultAction())
            shown.append(button->defaultAction());
    return shown;
}

QToolButton* action_group::button_for(const QAction* action) const {
    for (QToolButton* button : buttons_)
        if (action && button->defaultAction() == action)
            return button;
    return nullptr;
}

void action_group::set_primary(QAction* action) {
    primary_ = action;
    restyle();
}

void action_group::set_variant(const action_variant variant) {
    requested_ = variant;
    restyle();
}

void action_group::set_toolbar_style(const bool enabled) {
    toolbar_style_ = enabled;
    restyle();
}

void action_group::set_orientation(const Qt::Orientation orientation) {
    orientation_ = orientation;
    setSizePolicy(
        orientation == Qt::Horizontal ? QSizePolicy::Preferred
                                      : QSizePolicy::Fixed,
        orientation == Qt::Horizontal ? QSizePolicy::Fixed
                                      : QSizePolicy::Preferred
    );
    restyle();
}

void action_group::set_overflow(const action_overflow overflow) {
    overflow_policy_ = overflow;
    restyle();
}

void action_group::set_icons_visible(const bool visible) {
    icons_visible_ = visible;
    restyle();
}

void action_group::set_compact_text(QAction* action, const QString& text) {
    if (text.isEmpty())
        compact_text_.remove(action);
    else
        compact_text_.insert(action, text);
    restyle();
}

action_variant action_group::variant() const {
    return resolve_action_variant(requested_, presentation_material());
}

void action_group::set_presentation(
    const material value, const platform_profile profile,
    const material_context& context
) {
    material_ = value;
    profile_ = profile;
    context_ = context;
    tokens_ = tokens_for(material_, profile_, palette(), context_);
    restyle();
}

material action_group::presentation_material() const {
    return resolve_material(material_, profile_);
}

QList<QAction*> action_group::overflow_actions() const { return overflow_; }

void action_group::rebuild() {
    qDeleteAll(buttons_);
    buttons_.clear();
    for (const QPointer<QAction>& action : actions_) {
        if (!action)
            continue;
        auto* button = new QToolButton(this);
        button->setDefaultAction(action);
        button->setFocusPolicy(Qt::TabFocus);
        if (!action->objectName().isEmpty())
            button->setObjectName(action->objectName() + u"_button");
        button->installEventFilter(this);
        buttons_.append(button);
    }
    restyle();
}

bool action_group::fits_icon_only(const QAction* action) {
    return !action->icon().isNull();
}

bool action_group::compact_overflow(const QAction* action) const {
    // Qt's toolbar convention: low-priority commands give way first.
    return overflow_policy_ == action_overflow::menu
        && variant() == action_variant::compact && action->icon().isNull()
        && action->priority() == QAction::LowPriority;
}

bool action_group::icon_only(const QAction* action) const {
    return variant() == action_variant::compact && fits_icon_only(action)
        && !compact_text_.contains(action);
}

Qt::ToolButtonStyle action_group::button_style(const QAction* action) const {
    const action_variant form = variant();
    const bool has_icon = !action->icon().isNull();
    if (form == action_variant::compact)
        return !has_icon                     ? Qt::ToolButtonTextOnly
            : compact_text_.contains(action) ? Qt::ToolButtonTextBesideIcon
                                             : Qt::ToolButtonIconOnly;
    if (!has_icon || form == action_variant::pills)
        return Qt::ToolButtonTextOnly;
    // Only Felt's bar shows the primary's icon (its gold Pause) unless the
    // host asks for icons on every labelled button.
    const bool felt_primary = action == primary_.data()
        && presentation_material() == material::felt;
    return icons_visible_ || felt_primary ? Qt::ToolButtonTextBesideIcon
                                          : Qt::ToolButtonTextOnly;
}

void action_group::sync_buttons() {
    const material shown = presentation_material();
    for (QToolButton* button : buttons_) {
        const QAction* action = button->defaultAction();
        if (!action)
            continue;
        const QString name = plain(action->text());
        if (button->accessibleName() != name)
            button->setAccessibleName(name);
        const auto help = action->whatsThis();
        button->setAccessibleDescription(
            Qt::mightBeRichText(help)
                ? QTextDocumentFragment::fromHtml(help).toPlainText()
                : help
        );
        const auto compact = compact_text_.constFind(action);
        button->setText(
            variant() == action_variant::compact
                    && compact != compact_text_.cend()
                ? *compact
                : action->iconText()
        );
        // Platform glyphs are drawn for the platform's ground; the kits'
        // surfaces are dark, so their icons take the material's text colour,
        // and the selected colour's ink when the action is checked.
        QIcon icon = action->icon();
        if (shown != material::system && !action->icon().isNull()) {
            icon = tinted_icon(
                action->icon(),
                action == primary_.data() ? tokens_.on_primary : tokens_.text
            );
            const QIcon on = tinted_icon(
                action->icon(),
                selected_colors(tokens_, shown, variant()).second
            );
            for (const QSize& size : on.availableSizes())
                icon.addPixmap(on.pixmap(size), QIcon::Normal, QIcon::On);
        }
        button->setIcon(icon);
    }
}

QMargins action_group::frame() const {
    if (presentation_material() == material::felt
        && variant() == action_variant::labelled)
        return { 6, 6, 6, 6 };
    return {};
}

int action_group::spacing() const {
    return variant() == action_variant::compact ? 4 : 6;
}

int action_group::along(const QToolButton* button) const {
    return orientation_ == Qt::Horizontal
        ? std::max(button->sizeHint().width(), button->minimumWidth())
        : std::max(button->sizeHint().height(), button->minimumHeight());
}

int action_group::across(const QToolButton* button) const {
    return orientation_ == Qt::Horizontal
        ? std::max(button->sizeHint().height(), button->minimumHeight())
        : std::max(button->sizeHint().width(), button->minimumWidth());
}

void action_group::restyle() {
    if (restyling_)
        return;
    const QScopedValueRollback guard(restyling_, true);
    const material shown = presentation_material();
    const action_variant form = variant();
    const bool touch = profile_ == platform_profile::android;
    const qreal m = type_scale(profile_);
    if (shown == material::system) {
        setStyleSheet({});
    } else {
        const material_tokens& t = tokens_;
        const QColor ground = flatten(t.panel, t.surface);
        const bool felt = shown == material::felt;
        const bool pills = form == action_variant::pills;
        // Felt's bar buttons sit flat on the strip; its pills and all Slate
        // buttons have edges.
        const bool flat = felt && form == action_variant::labelled;
        // On the felt (D-BAR-1/2): compact buttons sit on the deep panel,
        // pills are translucent paper with a paper outline, so both stay
        // legible over a card.
        const QString face = !felt            ? t.control.name()
            : pills                           ? css_rgba(t.card, 0.12)
            : form == action_variant::compact ? t.panel.name()
                                              : QStringLiteral("transparent");
        const QString edge = flat ? QStringLiteral("transparent")
            : felt && pills ? css_rgba(t.card, 0.35)
                            : css_rgba(flatten(t.control_line, ground), 1);
        const QColor hover = mix_colors(felt ? ground : t.control, t.text, 0.1);
        const QColor press = mix_colors(ground, t.focus, 0.2);
        const QColor primary = felt && pills ? t.card : t.primary;
        const auto [checked, on_checked] = selected_colors(t, shown, form);
        const QColor primary_checked
            = felt ? t.accent : mix_colors(t.primary, t.text, 0.25);
        QString pad = form == action_variant::compact
            ? QStringLiteral("%1px").arg(qRound(4 * m))
            : (pills ? QStringLiteral("%1px %2px")
                           .arg(qRound(5 * m))
                           .arg(qRound(14 * m))
                     : QStringLiteral("%1px %2px")
                           .arg(qRound(6 * m))
                           .arg(qRound(12 * m)));
        const int radius = pills ? qRound(14 * m) : (felt ? 6 : t.radius);
        setStyleSheet(apply_style_tokens(
            QString::fromLatin1(kit_sheet),
            {
                { QStringLiteral("edge"), edge },
                { QStringLiteral("radius"), QString::number(radius) },
                { QStringLiteral("face"), face },
                { QStringLiteral("text"), t.text.name() },
                { QStringLiteral("pad"), pad },
                { QStringLiteral("font"), t.font_family },
                { QStringLiteral("size"), QString::number(qRound(13 * m)) },
                { QStringLiteral("hover"), hover.name() },
                { QStringLiteral("press"), press.name() },
                { QStringLiteral("checked"), checked.name() },
                { QStringLiteral("on_checked"), on_checked.name() },
                { QStringLiteral("disabled"), t.disabled_text.name() },
                { QStringLiteral("focus"), t.focus.name() },
                { QStringLiteral("primary"), primary.name() },
                { QStringLiteral("on_primary"), t.on_primary.name() },
                { QStringLiteral("primary_checked"), primary_checked.name() },
                { QStringLiteral("primary_dim"),
                  mix_colors(primary, ground, 0.6).name() },
            }
        ));
    }

    const QColor ink = shown == material::system
        ? palette().color(QPalette::ButtonText)
        : tokens_.text;
    more_->setIcon(glyph_icon(glyph::more, ink, 14));
    const int extent = touch
        ? 48
        : (toolbar_style_ ? 32 : (form == action_variant::compact ? 30 : 28));
    for (QToolButton* button : buttons_) {
        QAction* action = button->defaultAction();
        if (!action)
            continue;
        // Restore what an earlier form changed before applying this one.
        button->setDefaultAction(action);
        const bool alone = icon_only(action);
        const bool is_primary = action == primary_.data();
        button->setToolButtonStyle(button_style(action));
        button->setIconSize(
            toolbar_style_ ? QSize(20, 20) : QSize(16, 16) * (touch ? 1.4 : 1.0)
        );
        button->setAutoRaise(toolbar_style_ && shown == material::system);
        button->setFocusPolicy(toolbar_style_ ? Qt::StrongFocus : Qt::TabFocus);
        button->setProperty("primary", is_primary);
        button->style()->unpolish(button);
        button->style()->polish(button);
        // Square icon buttons, but never narrower than the platform style
        // draws the button without clipping.
        button->setMinimumSize(0, 0);
        button->setMaximumWidth(QWIDGETSIZE_MAX);
        const int square = std::max(extent, button->minimumSizeHint().width());
        button->setMinimumSize(
            alone ? square : (toolbar_style_ ? extent : 0), extent
        );
        if (alone)
            button->setFixedWidth(square);
    }
    sync_buttons();
    more_->setAutoRaise(toolbar_style_ && shown == material::system);
    more_->setFocusPolicy(toolbar_style_ ? Qt::StrongFocus : Qt::TabFocus);
    more_->setFixedSize(extent, extent);
    updateGeometry();
    relayout();
    update();
}

void action_group::relayout() {
    if (relaying_)
        return;
    relaying_ = true;
    const bool row = orientation_ == Qt::Horizontal;
    const QMargins f = frame();
    const int gap = spacing();
    const int avail = row ? width() - f.left() - f.right()
                          : height() - f.top() - f.bottom();
    QList<QToolButton*> candidates;
    overflow_.clear();
    for (QToolButton* button : buttons_) {
        QAction* action = button->defaultAction();
        if (!action || !action->isVisible()) {
            button->hide();
            continue;
        }
        if (compact_overflow(action)) {
            button->hide();
            overflow_.append(action);
            continue;
        }
        candidates.append(button);
    }
    int total = 0;
    for (const QToolButton* button : candidates)
        total += along(button) + (total ? gap : 0);
    const int more_extent = (row ? more_->width() : more_->height()) + gap;
    qsizetype fit = candidates.size();
    if (overflow_policy_ == action_overflow::menu
        && (total > avail || !overflow_.isEmpty())) {
        const int room = avail - more_extent;
        int used = 0;
        fit = 0;
        while (fit < candidates.size()
               && used + along(candidates[fit]) + (used ? gap : 0) <= room) {
            used += along(candidates[fit]) + (used ? gap : 0);
            ++fit;
        }
        if (total <= avail && overflow_.isEmpty())
            fit = candidates.size();
    }
    QList<QAction*> trailing;
    for (qsizetype i = fit; i < candidates.size(); ++i)
        trailing.append(candidates[i]->defaultAction());
    const QList<QAction*> before = previous_overflow_;
    overflow_ = trailing + overflow_;
    previous_overflow_ = overflow_;

    // Rows share the tallest button's height; a column shares the widest.
    int thickness = row ? more_->height() : more_->width();
    for (const QToolButton* button : candidates)
        thickness = std::max(thickness, across(button));
    int offset = row ? f.left() : f.top();
    const QRect area = rect();
    for (qsizetype i = 0; i < candidates.size(); ++i) {
        QToolButton* button = candidates[i];
        if (i >= fit) {
            button->hide();
            continue;
        }
        const int length = along(button);
        const QRect logical = row
            ? QRect(
                  offset, f.top() + (thickness - across(button)) / 2, length,
                  across(button)
              )
            : QRect(f.left(), offset, thickness, length);
        button->setGeometry(
            QStyle::visualRect(layoutDirection(), area, logical)
        );
        button->show();
        offset += length + gap;
    }
    menu_->clear();
    for (QAction* action : overflow_)
        menu_->addAction(action);
    if (overflow_.isEmpty()) {
        more_->hide();
    } else {
        QStringList names;
        for (const QAction* action : overflow_)
            names.append(plain(action->text()));
        more_->setToolTip(
            tr("More actions: %1").arg(names.join(QStringLiteral(", ")))
        );
        const QRect logical = row
            ? QRect(
                  offset, f.top() + (thickness - more_->height()) / 2,
                  more_->width(), more_->height()
              )
            : QRect(
                  f.left() + (thickness - more_->width()) / 2, offset,
                  more_->width(), more_->height()
              );
        more_->setGeometry(
            QStyle::visualRect(layoutDirection(), area, logical)
        );
        more_->show();
    }
    // Tab order follows the visual order.
    QWidget* previous = nullptr;
    for (QToolButton* button : buttons_)
        if (!button->isHidden()) {
            if (previous)
                setTabOrder(previous, button);
            previous = button;
        }
    if (previous && !more_->isHidden())
        setTabOrder(previous, more_);
    relaying_ = false;
    if (overflow_ != before)
        emit overflow_changed();
}

QSize action_group::sizeHint() const {
    const QMargins f = frame();
    int length = 0;
    int thickness
        = orientation_ == Qt::Horizontal ? more_->height() : more_->width();
    bool needs_more = false;
    for (const QToolButton* button : buttons_) {
        const QAction* action = button->defaultAction();
        if (!action || !action->isVisible())
            continue;
        if (compact_overflow(action)) {
            needs_more = true;
            continue;
        }
        length += along(button) + (length ? spacing() : 0);
        thickness = std::max(thickness, across(button));
    }
    if (needs_more)
        length += (orientation_ == Qt::Horizontal ? more_->width()
                                                  : more_->height())
            + (length ? spacing() : 0);
    return orientation_ == Qt::Horizontal
        ? QSize(length + f.left() + f.right(), thickness + f.top() + f.bottom())
        : QSize(
              thickness + f.left() + f.right(), length + f.top() + f.bottom()
          );
}

QSize action_group::minimumSizeHint() const {
    // A host that handles overflow itself needs every action's room.
    if (overflow_policy_ == action_overflow::host)
        return sizeHint();
    const QMargins f = frame();
    const bool row = orientation_ == Qt::Horizontal;
    int first = 0;
    int thickness = row ? more_->height() : more_->width();
    for (const QToolButton* button : buttons_)
        if (button->defaultAction() && button->defaultAction()->isVisible()) {
            first = along(button);
            thickness = std::max(thickness, across(button));
            break;
        }
    const int length
        = first + spacing() + (row ? more_->width() : more_->height());
    return row
        ? QSize(f.left() + f.right() + length, thickness + f.top() + f.bottom())
        : QSize(
              thickness + f.left() + f.right(), f.top() + f.bottom() + length
          );
}

void action_group::paintEvent(QPaintEvent*) {
    if (frame().isNull())
        return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(tokens_.panel);
    p.drawRoundedRect(rect(), 6, 6);
}

void action_group::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    relayout();
}

void action_group::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    switch (event->type()) {
    case QEvent::FontChange:
    case QEvent::StyleChange:
    case QEvent::PaletteChange:
        tokens_ = tokens_for(material_, profile_, palette(), context_);
        restyle();
        break;
    case QEvent::LayoutDirectionChange:
        relayout();
        break;
    default:
        break;
    }
}

bool action_group::eventFilter(QObject* watched, QEvent* event) {
    // Compact buttons (an icon, or an icon and a short scope) explain
    // themselves on keyboard focus as well as on hover. The tooltip floats
    // outside the group, so learning a command never changes what fits.
    auto* button = qobject_cast<QToolButton*>(watched);
    if (button && buttons_.contains(button) && button->defaultAction()
        && variant() == action_variant::compact) {
        if (event->type() == QEvent::FocusIn) {
            const auto* focus = dynamic_cast<QFocusEvent*>(event);
            if (focus && focus->reason() != Qt::MouseFocusReason
                && !button->toolTip().isEmpty())
                QToolTip::showText(
                    button->mapToGlobal(
                        QPoint(button->isRightToLeft() ? 0 : button->width(), 0)
                    ),
                    button->toolTip(), button
                );
        } else if (
            event->type() == QEvent::FocusOut || event->type() == QEvent::Hide
        ) {
            QToolTip::hideText();
        }
    }
    return QWidget::eventFilter(watched, event);
}
} // namespace shared_ui::qt
