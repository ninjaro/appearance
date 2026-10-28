#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/icons.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/toolbar_presentation.hpp"
#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QFocusEvent>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QSignalSpy>
#include <QToolBar>
#include <QToolButton>
#include <QToolTip>
#include <QtTest>

using namespace shared_ui::qt;

namespace {
QToolButton* button_for(QToolBar& bar, QAction& action) {
    return qobject_cast<QToolButton*>(bar.widgetForAction(&action));
}

QIcon sample_icon(QWidget& widget) {
    return widget.style()->standardIcon(QStyle::SP_DialogOpenButton);
}
}

void shared_ui_tests::native_toolbar_keeps_native_ownership() {
    QMainWindow window;
    auto* bar = new QToolBar(&window);
    window.addToolBar(bar);
    auto* first = bar->addAction(sample_icon(window), QStringLiteral("Open"));
    auto* primary = bar->addAction(sample_icon(window), QStringLiteral("Run"));
    primary->setShortcuts({ QKeySequence(Qt::CTRL | Qt::Key_R) });
    auto* brand = new QLabel(QStringLiteral("Host brand"));
    auto* content = bar->addWidget(brand);
    auto* custom = new QToolButton;
    custom->setText(QStringLiteral("Host widget"));
    custom->setToolButtonStyle(Qt::ToolButtonTextOnly);
    auto* custom_action = bar->addWidget(custom);
    QMenu menu;
    menu.addAction(primary);
    const auto actions = bar->actions();
    auto* original = button_for(*bar, *primary);
    const auto shortcuts = primary->shortcuts();
    QSignalSpy triggered(primary, &QAction::triggered);
    apply_presentation(
        window, { material::system, platform_profile::desktop_qt, {} }
    );
    set_toolbar_presentation(*bar, toolbar_variant::compact, primary);
    window.resize(600, 300);
    window.show();
    QCoreApplication::processEvents();
    QCOMPARE(bar->actions(), actions);
    QCOMPARE(bar->widgetForAction(content), brand);
    QCOMPARE(bar->widgetForAction(custom_action), custom);
    QCOMPARE(custom->toolButtonStyle(), Qt::ToolButtonTextOnly);
    QCOMPARE(button_for(*bar, *primary), original);
    QCOMPARE(primary->shortcuts(), shortcuts);
    QCOMPARE(menu.actions().first(), primary);
    QCOMPARE(
        button_for(*bar, *first)->toolButtonStyle(), Qt::ToolButtonIconOnly
    );
    QCOMPARE(original->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
    auto* accessible = QAccessible::queryAccessibleInterface(bar);
    QVERIFY(accessible && accessible->role() == QAccessible::ToolBar);
    window.addToolBar(Qt::LeftToolBarArea, bar);
    QCOMPARE(window.toolBarArea(bar), Qt::LeftToolBarArea);
    QCOMPARE(bar->orientation(), Qt::Vertical);
    set_toolbar_presentation(*bar, toolbar_variant::labelled, primary);
    QCOMPARE(primary->shortcuts(), shortcuts);
    QCOMPARE(bar->actions(), actions);
    QCOMPARE(triggered.size(), 0);
    original->click();
    QCOMPARE(triggered.size(), 1);
}

void shared_ui_tests::native_toolbar_tracks_action_changes() {
    QMainWindow window;
    auto* bar = new QToolBar(&window);
    window.addToolBar(bar);
    auto* action = bar->addAction(sample_icon(window), QStringLiteral("Open"));
    action->setToolTip(QStringLiteral("Open an item"));
    set_toolbar_presentation(*bar, toolbar_variant::compact);
    window.resize(700, 300);
    window.show();
    window.activateWindow();
    QCoreApplication::processEvents();
    auto* button = button_for(*bar, *action);
    QVERIFY(button);
    const auto size = button->size();
    action->setText(QStringLiteral("A much longer translated description"));
    action->setPriority(QAction::HighPriority);
    QCoreApplication::processEvents();
    QCOMPARE(button_for(*bar, *action), button);
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonIconOnly);
    QCOMPARE(button->size(), size);
    action->setIcon({});
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
    QCOMPARE(button->text(), action->iconText());
    action->setEnabled(false);
    QVERIFY(!button->isEnabled());
    action->setEnabled(true);
    action->setCheckable(true);
    action->setChecked(true);
    QVERIFY(button->isChecked());
    action->setVisible(false);
    QTRY_VERIFY(button->isHidden());
    action->setVisible(true);
    action->setIcon(sample_icon(window));
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonIconOnly);
    QTRY_VERIFY(button->isVisible());
    // Native visibility is deferred; dispatch keyboard focus after layout,
    // independently of the offscreen window manager's activation policy.
    QFocusEvent focus(QEvent::FocusIn, Qt::TabFocusReason);
    QApplication::sendEvent(button, &focus);
    QCOMPARE(QToolTip::text(), button->toolTip());
    action->setToolTip(QStringLiteral("Updated keyboard description"));
    QCOMPARE(QToolTip::text(), button->toolTip());
    set_toolbar_presentation(*bar, toolbar_variant::labelled);
    QTRY_VERIFY(!QToolTip::isVisible());
    auto* late = bar->addAction(sample_icon(window), QStringLiteral("Late"));
    set_toolbar_presentation(*bar, toolbar_variant::compact);
    QTRY_VERIFY(button_for(*bar, *late)->focusPolicy() == Qt::StrongFocus);
    QCOMPARE(
        button_for(*bar, *late)->toolButtonStyle(), Qt::ToolButtonIconOnly
    );
}

void shared_ui_tests::native_toolbar_restores_system_and_glyphs() {
    QMainWindow window;
    auto* bar = new QToolBar(&window);
    window.addToolBar(bar);
    bar->setIconSize({ 28, 28 });
    auto* primary = bar->addAction(
        sample_icon(window), QStringLiteral("Unrelated localized text")
    );
    auto* other = bar->addAction(sample_icon(window), QStringLiteral("Other"));
    auto* button = button_for(*bar, *primary);
    button->setProperty("appearance_role", QStringLiteral("quiet-command"));
    const auto key = primary->icon().cacheKey();
    set_toolbar_icon(*primary, toolbar_icon::pause);
    set_toolbar_presentation(*bar, toolbar_variant::labelled, primary);
    apply_presentation(
        window, { material::felt, platform_profile::desktop_qt, {} }
    );
    window.show();
    QCoreApplication::processEvents();
    QCOMPARE(bar->iconSize(), QSize(12, 12));
    QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
    QCOMPARE(
        button_for(*bar, *other)->toolButtonStyle(), Qt::ToolButtonTextOnly
    );
    const auto ink = material_for(*bar).panel;
    QCOMPARE(
        button->icon().pixmap(16, 16).toImage(),
        transport_icon(true, ink).pixmap(16, 16).toImage()
    );
    primary->setText(QStringLiteral("Pause"));
    set_toolbar_icon(*primary, toolbar_icon::play);
    QCOMPARE(
        button->icon().pixmap(16, 16).toImage(),
        transport_icon(false, ink).pixmap(16, 16).toImage()
    );
    QCOMPARE(
        primary->icon().cacheKey(), key
    ); // native menus keep the source icon
    apply_presentation(
        window, { material::system, platform_profile::desktop_qt, {} }
    );
    QCOMPARE(bar->iconSize(), QSize(28, 28));
    QCOMPARE(button->icon().cacheKey(), key);
    bar->setIconSize({ 30, 30 }); // an actual native toolbar preference
    apply_presentation(
        window, { material::felt, platform_profile::desktop_qt, {} }
    );
    set_toolbar_presentation(*bar, toolbar_variant::compact, primary);
    QCOMPARE(bar->iconSize(), QSize(20, 20));
    apply_presentation(
        window, { material::system, platform_profile::desktop_qt, {} }
    );
    QCOMPARE(bar->iconSize(), QSize(30, 30));
    set_toolbar_presentation(*bar, toolbar_variant::labelled, other);
    QCOMPARE(
        button->property("appearance_role").toString(),
        QStringLiteral("quiet-command")
    );
    apply_presentation(
        window, { material::felt, platform_profile::desktop_qt, {} }
    );
    auto scope
        = window.property("appearance_scope_object").value<QPointer<QObject>>();
    delete scope.data();
    QCOMPARE(button->icon().cacheKey(), key);
    QCOMPARE(bar->iconSize(), QSize(30, 30));
}

void shared_ui_tests::native_toolbar_lifetimes_are_bounded() {
    QMainWindow window;
    auto* untouched = new QToolBar(&window);
    window.addToolBar(untouched);
    apply_presentation(
        window, { material::felt, platform_profile::desktop_qt, {} }
    );
    QVERIFY(!untouched->property("appearance_toolbar_attachment").isValid());
    auto* bar = new QToolBar(&window);
    window.addToolBar(bar);
    auto* retained
        = new QAction(sample_icon(window), QStringLiteral("Retained"), &window);
    bar->addAction(retained);
    set_toolbar_presentation(*bar, toolbar_variant::compact, retained);
    auto attachment = bar->property("appearance_toolbar_attachment")
                          .value<QPointer<QObject>>();
    QVERIFY(attachment);
    for (int i = 0; i < 12; ++i) {
        auto* transient
            = bar->addAction(sample_icon(window), QString::number(i));
        QCoreApplication::processEvents();
        transient->setText(QStringLiteral("Changed"));
        delete transient;
        QCoreApplication::processEvents();
        set_toolbar_presentation(*bar, toolbar_variant::labelled, retained);
        QCOMPARE(bar->actions(), QList<QAction*> { retained });
        QCOMPARE(
            bar->property("appearance_toolbar_attachment")
                .value<QPointer<QObject>>(),
            attachment
        );
    }
    QPointer<QToolButton> button = button_for(*bar, *retained);
    delete bar;
    QVERIFY(!button && !attachment);
    QSignalSpy triggered(retained, &QAction::triggered);
    retained->trigger();
    QCOMPARE(triggered.size(), 1);
}

void shared_ui_tests::toolbar_touch_targets_restore_native_size() {
    QMainWindow window;
    auto* bar = new QToolBar(&window);
    window.addToolBar(bar);
    for (int index = 0; index < 5; ++index)
        bar->addAction(
            window.style()->standardIcon(QStyle::SP_MediaPlay),
            QStringLiteral("Long translated command %1").arg(index)
        );
    set_toolbar_presentation(*bar, toolbar_variant::compact);
    window.resize(420, 240);
    window.show();
    auto* first = button_for(*bar, *bar->actions().first());
    const auto native = first->minimumSize();
    const auto native_icon_size = bar->iconSize();
    apply_presentation(
        window, { material::system, platform_profile::android, {} }
    );
    QCoreApplication::processEvents();
    QCOMPARE(bar->iconSize(), QSize(28, 28));
    QToolTip::hideText();
    QFocusEvent touch_focus(QEvent::FocusIn, Qt::MouseFocusReason);
    QCoreApplication::sendEvent(first, &touch_focus);
    QVERIFY(!QToolTip::isVisible());
    QFocusEvent keyboard_focus(QEvent::FocusIn, Qt::TabFocusReason);
    QCoreApplication::sendEvent(first, &keyboard_focus);
    QVERIFY(!QToolTip::isVisible());
    for (auto* action : bar->actions()) {
        auto* button = button_for(*bar, *action);
        QVERIFY(button && button->isVisible());
        QVERIFY(button->width() >= 48 && button->height() >= 48);
        QCOMPARE(button->toolButtonStyle(), Qt::ToolButtonIconOnly);
        const auto* accessible = QAccessible::queryAccessibleInterface(button);
        QVERIFY(accessible);
        QCOMPARE(accessible->text(QAccessible::Name), action->text());
    }
    window.resize(320, 240);
    QCoreApplication::processEvents();
    for (int repeat = 0; repeat < 3; ++repeat) {
        for (auto* action : bar->actions()) {
            action->setEnabled(false);
            action->setEnabled(true);
        }
        QCoreApplication::processEvents();
        QRect previous;
        for (auto* action : bar->actions()) {
            auto* button = button_for(*bar, *action);
            QVERIFY(button->isVisible());
            QVERIFY(!previous.intersects(button->geometry()));
            previous = button->geometry();
        }
    }
    apply_presentation(
        window, { material::system, platform_profile::desktop_qt, {} }
    );
    QTRY_COMPARE(first->minimumSize(), native);
    QCOMPARE(bar->iconSize(), native_icon_size);
}
