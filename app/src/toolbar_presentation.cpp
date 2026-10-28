#include "shared_ui/qt/toolbar_presentation.hpp"
#include "shared_ui/qt/icons.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "toolbar_presentation_p.hpp"

#include <QAction>
#include <QActionEvent>
#include <QDynamicPropertyChangeEvent>
#include <QFocusEvent>
#include <QHash>
#include <QPointer>
#include <QStyleOptionToolButton>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QToolTip>
#include <QVariant>
#include <QWidgetAction>

#include <algorithm>

namespace shared_ui::qt {
namespace {
    constexpr auto attachment_key = "appearance_toolbar_attachment";
    constexpr auto icon_key = "appearance_toolbar_icon";

    class toolbar_decoration final : public QObject {
    public:
        explicit toolbar_decoration(QToolBar& toolbar)
            : QObject(&toolbar)
            , bar_(&toolbar)
            , native_icon_size_(toolbar.iconSize()) {
            toolbar.setProperty(
                attachment_key, QVariant::fromValue(QPointer<QObject>(this))
            );
            toolbar.installEventFilter(this);
            connect(&toolbar, &QObject::destroyed, this, [this] {
                bar_.clear();
            });
            connect(
                &toolbar, &QToolBar::iconSizeChanged, this,
                [this](const QSize& size) {
                    if (refreshing_ || !bar_)
                        return;
                    if (presentation_for(*bar_).value == material::system)
                        native_icon_size_ = size;
                    refresh();
                }
            );
        }

        void apply(toolbar_variant variant, QAction* primary) {
            variant_ = variant;
            primary_ = primary;
            if (variant != toolbar_variant::compact)
                hide_tooltip();
            refresh();
        }

        void refresh() {
            if (!bar_ || refreshing_)
                return;
            refreshing_ = true;
            const auto actions = bar_->actions();
            for (auto it = observed_.begin(); it != observed_.end();) {
                if (!actions.contains(it.key())) {
                    disconnect(it->changed);
                    disconnect(it->destroyed);
                    it.key()->removeEventFilter(this);
                    it = observed_.erase(it);
                } else
                    ++it;
            }
            for (auto* action : actions)
                observe(action);
            const auto p = presentation_for(*bar_);
            const bool desktop = p.profile != platform_profile::android;
            const bool felt = desktop && p.value == material::felt;
            const bool kit = desktop && p.value != material::system;
            const auto tokens = material_for(*bar_);
            bar_->setToolButtonStyle(
                variant_ == toolbar_variant::compact
                    ? Qt::ToolButtonIconOnly
                    : Qt::ToolButtonTextBesideIcon
            );
            bar_->setIconSize(
                felt ? (variant_ == toolbar_variant::compact ? QSize(20, 20)
                                                             : QSize(12, 12))
                    : desktop ? native_icon_size_
                              : QSize(28, 28)
            );
            auto* primary_button = primary_
                ? qobject_cast<QToolButton*>(bar_->widgetForAction(primary_))
                : nullptr;
            if (marked_ != primary_button) {
                if (marked_)
                    marked_->setProperty("appearance_role", previous_role_);
                marked_ = primary_button;
                previous_role_ = marked_ ? marked_->property("appearance_role")
                                         : QVariant();
            }
            if (marked_)
                set_presentation_role(*marked_, QStringLiteral("primary"));
            for (auto* action : actions) {
                if (qobject_cast<QWidgetAction*>(action))
                    continue;
                auto* button
                    = qobject_cast<QToolButton*>(bar_->widgetForAction(action));
                if (!button)
                    continue; // QWidgetActions (brand/spacers) belong to the
                              // host.
                const bool primary = action == primary_;
                const bool compact = variant_ == toolbar_variant::compact
                    && !primary && !action->icon().isNull();
                button->setToolButtonStyle(
                    compact                ? Qt::ToolButtonIconOnly
                        : felt && !primary ? Qt::ToolButtonTextOnly
                                           : Qt::ToolButtonTextBesideIcon
                );
                QIcon icon = action->icon();
                const auto hint = static_cast<toolbar_icon>(
                    action->property(icon_key).toInt()
                );
                const bool transport = kit && primary
                    && (hint == toolbar_icon::play
                        || hint == toolbar_icon::pause);
                const bool tint = kit && !icon.isNull()
                    && (compact || p.value != material::felt || primary);
                if (transport || tint) {
                    auto& cache = observed_[action];
                    const auto ink = primary
                        ? (felt ? tokens.panel : tokens.on_primary)
                        : tokens.text;
                    const auto shape = transport ? hint : toolbar_icon::action;
                    if (cache.source != icon.cacheKey() || cache.ink != ink
                        || cache.shape != shape) {
                        cache.source = icon.cacheKey();
                        cache.ink = ink;
                        cache.shape = shape;
                        cache.rendered = transport
                            ? transport_icon(hint == toolbar_icon::pause, ink)
                            : tinted_icon(icon, ink);
                    }
                    icon = cache.rendered;
                }
                if (button->icon().cacheKey() != icon.cacheKey())
                    button->setIcon(icon);
                constexpr auto key = "appearance_toolbar_native_min_size";
                auto native = button->property(key);
                if (!desktop) {
                    if (!native.isValid()) {
                        native = button->property(
                            detail::toolbar_original_minimum
                        );
                        if (!native.isValid())
                            native = button->minimumSize();
                        button->setProperty(key, native);
                    }
                    button->setMinimumSize(native.toSize().expandedTo(
                        detail::toolbar_touch_minimum(*button)
                    ));
                } else if (native.isValid()) {
                    button->setMinimumSize(native.toSize());
                    button->setProperty(key, QVariant());
                }
                button->setFocusPolicy(Qt::StrongFocus);
                button->installEventFilter(this);
                button->updateGeometry();
            }
            bar_->updateGeometry();
            if (tooltip_ && QToolTip::isVisible()
                && QToolTip::text() == tooltip_text_
                && tooltip_->toolTip() != tooltip_text_)
                show_tooltip(*tooltip_);
            refreshing_ = false;
        }

    protected:
        bool eventFilter(QObject* object, QEvent* event) override {
            if (object == bar_) {
                if (event->type() == QEvent::ActionAdded
                    || event->type() == QEvent::ActionRemoved
                    || event->type() == QEvent::ActionChanged)
                    schedule(); // QToolBar creates/removes its buttons after
                                // filtering.
                if (!refreshing_
                    && (event->type() == QEvent::StyleChange
                        || event->type() == QEvent::ThemeChange)) {
                    for (auto& item : observed_)
                        item.source = -1;
                    schedule();
                }
            }
            if (event->type() == QEvent::DynamicPropertyChange) {
                const auto* change
                    = dynamic_cast<QDynamicPropertyChangeEvent*>(event);
                if (change && change->propertyName() == icon_key)
                    refresh();
            }
            if (auto* button = qobject_cast<QToolButton*>(object)) {
                const auto* focus = dynamic_cast<QFocusEvent*>(event);
                if (event->type() == QEvent::FocusIn && focus
                    && variant_ == toolbar_variant::compact
                    && presentation_for(*button).profile
                        != platform_profile::android
                    && (focus->reason() == Qt::TabFocusReason
                        || focus->reason() == Qt::BacktabFocusReason
                        || focus->reason() == Qt::ShortcutFocusReason)
                    && !button->toolTip().isEmpty()) {
                    show_tooltip(*button);
                } else if (
                    (event->type() == QEvent::FocusOut
                     || event->type() == QEvent::Hide)
                    && tooltip_ == button
                ) {
                    hide_tooltip();
                }
            }
            return QObject::eventFilter(object, event);
        }

    private:
        struct observation {
            QMetaObject::Connection changed;
            QMetaObject::Connection destroyed;
            qint64 source = -1;
            QColor ink;
            toolbar_icon shape = toolbar_icon::action;
            QIcon rendered;
        };

        void observe(QAction* action) {
            if (observed_.contains(action))
                return;
            observation item;
            item.changed = connect(action, &QAction::changed, this, [this] {
                refresh();
            });
            item.destroyed
                = connect(action, &QObject::destroyed, this, [this, action] {
                      observed_.remove(action);
                      schedule();
                  });
            action->installEventFilter(this);
            observed_.insert(action, item);
        }

        void schedule() {
            if (queued_)
                return;
            queued_ = true;
            QTimer::singleShot(0, this, [this] {
                queued_ = false;
                refresh();
            });
        }

        void show_tooltip(QToolButton& button) {
            tooltip_ = &button;
            tooltip_text_ = button.toolTip();
            QToolTip::showText(
                button.mapToGlobal(QPoint(0, button.height())), tooltip_text_,
                &button
            );
        }

        void hide_tooltip() {
            if (tooltip_) {
                QToolTip::hideText();
                tooltip_.clear();
                tooltip_text_.clear();
            }
        }

        QPointer<QToolBar> bar_;
        QPointer<QAction> primary_;
        QPointer<QToolButton> marked_;
        QPointer<QToolButton> tooltip_;
        QString tooltip_text_;
        QVariant previous_role_;
        QSize native_icon_size_;
        QHash<QAction*, observation> observed_;
        toolbar_variant variant_ = toolbar_variant::labelled;
        bool refreshing_ = false;
        bool queued_ = false;
    };

    toolbar_decoration* attachment(QToolBar& bar) {
        return dynamic_cast<toolbar_decoration*>(
            bar.property(attachment_key).value<QPointer<QObject>>().data()
        );
    }
} // namespace

void set_toolbar_presentation(
    QToolBar& toolbar, toolbar_variant variant, QAction* primary
) {
    auto* decoration = attachment(toolbar);
    if (!decoration)
        decoration = new toolbar_decoration(toolbar);
    decoration->apply(variant, primary);
}

void set_toolbar_icon(QAction& action, toolbar_icon icon) {
    action.setProperty(icon_key, static_cast<int>(icon));
}

QSize detail::toolbar_touch_minimum(const QToolButton& button) {
    QStyleOptionToolButton option;
    option.initFrom(&button);
    option.iconSize = button.iconSize();
    option.toolButtonStyle = button.toolButtonStyle();
    const auto content = button.style()->sizeFromContents(
        QStyle::CT_ToolButton, &option, QSize(0, 62), &button
    );
    return { 48, std::max(48, content.height()) };
}

void detail::refresh_toolbar(QToolBar& toolbar) {
    if (auto* decoration = attachment(toolbar))
        decoration->refresh();
}
} // namespace shared_ui::qt
