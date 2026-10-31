#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/adaptive_surface.hpp"
#include "shared_ui/qt/editor_panel.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include <QAccessible>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtTest>
#include <utility>

using namespace shared_ui::qt;

void shared_ui_tests::adaptive_surface_preserves_content_and_permissions() {
    QWidget viewport;
    viewport.resize(640, 480);
    viewport.show();
    QWidget home(&viewport);
    auto* content = new QWidget(&home);
    auto* column = new QVBoxLayout(content);
    auto* input = new QLineEdit(QStringLiteral("unsaved draft"), content);
    input->setMinimumWidth(220);
    column->addWidget(input);
    auto* command = new QPushButton(QStringLiteral("Host command"), content);
    column->addWidget(command);
    QSignalSpy clicks(command, &QPushButton::clicked);
    adaptive_surface surface(home, *content);
    surface.set_description(
        QStringLiteral("…"), QStringLiteral("Show controls")
    );
    surface.set_preferred_focus(input);
    home.resize(600, 400);
    home.show();
    surface.place_in(home.rect());
    QVERIFY(content->isVisible());
    QVERIFY(!surface.trigger()->isVisible());
    input->setFocus();
    home.resize(90, 60);
    surface.place_in(home.rect(), true, false);
    QVERIFY(surface.trigger()->isVisible());
    QVERIFY(!surface.trigger()->isEnabled());
    surface.open();
    QVERIFY(!surface.window());
    surface.place_in(home.rect());
    bool permitted = false;
    surface.set_open_permission([&permitted] { return permitted; });
    surface.trigger()->click();
    QVERIFY(!surface.window()); // live permission, not cached display state
    permitted = true;
    surface.open();
    auto* window = surface.window();
    QVERIFY(window && window->isVisible());
    QCOMPARE(content->parentWidget(), window);
    QCOMPARE(input->text(), QStringLiteral("unsaved draft"));
    QCOMPARE(
        surface.trigger()->accessibleName(), QStringLiteral("Show controls")
    );
    QVERIFY(QAccessible::queryAccessibleInterface(surface.trigger()));
    command->click();
    QCOMPARE(clicks.size(), 1);
    home.resize(600, 400);
    surface.place_in(home.rect());
    QCOMPARE(surface.window(), window); // resize never steals the live draft
    window->reject();
    QVERIFY(!surface.window());
    QCOMPARE(content->parentWidget(), &home);
    QVERIFY(content->isVisible());
    QCOMPARE(input->text(), QStringLiteral("unsaved draft"));
    QCOMPARE(clicks.size(), 1);

    QWidget owner(&viewport);
    auto* direct = new QLineEdit(&owner);
    owner.resize(300, 100);
    direct->setMinimumWidth(owner.width() + 1);
    adaptive_surface single(owner, *direct);
    single.set_preferred_focus(direct);
    owner.show();
    single.place_in(owner.rect());
    QVERIFY(single.trigger()->isVisible());
    single.open();
    QVERIFY(single.window());
    single.window()->activateWindow();
    QTRY_VERIFY(direct->hasFocus());
}

void shared_ui_tests::adaptive_surface_repeated_layout_and_scopes() {
    QWidget home;
    auto* content = new QWidget(&home);
    auto* column = new QVBoxLayout(content);
    auto* input = new QLineEdit(content);
    input->setMinimumWidth(180);
    column->addWidget(input);
    adaptive_surface surface(home, *content);
    home.show();
    for (auto value : { material::system, material::felt, material::slate }) {
        home.setLayoutDirection(Qt::RightToLeft);
        apply_presentation(home, { value, platform_profile::desktop_qt, {} });
        for (int i = 0; i < 4; ++i) {
            home.resize(90, 60);
            surface.place_in(home.rect());
            surface.open();
            QVERIFY(surface.window());
            QCOMPARE(presentation_for(*input).value, value);
            const auto changed
                = value == material::slate ? material::felt : material::slate;
            apply_presentation(
                home, { changed, platform_profile::desktop_qt, {} }
            );
            QTRY_COMPARE(presentation_for(*input).value, changed);
            apply_presentation(
                home, { value, platform_profile::desktop_qt, {} }
            );
            QTRY_COMPARE(presentation_for(*input).value, value);
            surface.window()->reject();
            home.resize(600, 400);
            surface.place_in(home.rect());
            QCOMPARE(presentation_for(*input).value, value);
            QVERIFY(content->isVisible());
            QVERIFY(!surface.trigger()->isVisible());
        }
    }
    surface.place_in(home.rect(), false, false);
    QVERIFY(!content->isVisible() && !surface.trigger()->isVisible());
}

void shared_ui_tests::adaptive_surface_teardown_is_safe() {
    auto* home = new QWidget;
    auto* content = new QLineEdit(home);
    content->setMinimumWidth(200);
    auto* surface = new adaptive_surface(*home, *content);
    home->resize(80, 60);
    home->show();
    surface->place_in(home->rect());
    surface->open();
    QPointer<QWidget> retained(content);
    QPointer<QDialog> window(surface->window());
    QVERIFY(window);
    delete home;
    QVERIFY(!retained && !window);

    QWidget other;
    auto* value = new QLineEdit(&other);
    value->setMinimumWidth(200);
    auto* attachment = new adaptive_surface(other, *value);
    other.resize(80, 60);
    attachment->place_in(other.rect());
    attachment->open();
    QPointer<QDialog> detached(attachment->window());
    delete value;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!detached);
    delete attachment;

    auto* retired_home = new QWidget;
    auto* retired_content = new QLineEdit(retired_home);
    retired_content->setMinimumWidth(200);
    auto* retiring = new adaptive_surface(*retired_home, *retired_content);
    QPointer<adaptive_surface> retired(retiring);
    retired_home->resize(80, 60);
    retired_home->show();
    retiring->place_in(retired_home->rect());
    connect(retiring, &adaptive_surface::opened, retiring, [retired_home] {
        delete retired_home;
    });
    retiring->open();
    QVERIFY(!retired);

    auto* owner = new QWidget;
    QPointer<editor_panel> panel = new editor_panel(owner);
    panel->set_content(new QLineEdit(QStringLiteral("owned draft")));
    panel->place_in(QRect(0, 0, 1, 1));
    QPointer<QDialog> editor_window(panel->detached_window());
    QVERIFY(editor_window);
    delete owner; // the attachment and window have different child order
    QVERIFY(!panel && !editor_window);

    auto* self = new QLineEdit;
    self->setMinimumWidth(200);
    auto* self_host
        = new adaptive_surface(*self, *self, surface_overflow::window);
    self_host->place_in(QRect(0, 0, 1, 1));
    QPointer<QDialog> unparented(self_host->window());
    QVERIFY(unparented);
    delete self;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!unparented);
}

void shared_ui_tests::settings_compound_rows_follow_profile() {
    settings_section section(QStringLiteral("Long translated section"));
    auto* control = section.add_control<QLineEdit>(
        QStringLiteral("Value"), QStringLiteral("host_value"),
        QStringLiteral("Host guidance")
    );
    QCOMPARE(control->objectName(), QStringLiteral("host_value"));
    QCOMPARE(control->accessibleDescription(), QStringLiteral("Host guidance"));
    section.set_row_error(0, QStringLiteral("Invalid value"));
    section.set_row_error(0, {});
    QCOMPARE(control->accessibleDescription(), QStringLiteral("Host guidance"));
    auto* first = new QRadioButton(QStringLiteral("First choice"));
    auto* second = new QRadioButton(QStringLiteral("Second choice"));
    first->setMinimumHeight(25);
    const int row
        = section.add_inline_row(QStringLiteral("Choice"), { first, second });
    QCOMPARE(section.field(row)->focusProxy(), first);
    auto* note = section.add_message(QStringLiteral("<plain guidance>"));
    QCOMPARE(note->textFormat(), Qt::PlainText);
    section.setLayoutDirection(Qt::RightToLeft);
    for (auto value : { material::system, material::felt, material::slate }) {
        section.set_presentation(value, platform_profile::android);
        section.show();
        QCoreApplication::processEvents();
        QVERIFY(first->height() >= 48);
        QVERIFY(second->height() >= 48);
        QTRY_VERIFY(section.field(row)->rect().contains(first->geometry()));
        QTRY_VERIFY(section.field(row)->rect().contains(second->geometry()));
        QVERIFY(first->minimumHeight() >= 48);
        QVERIFY(second->geometry().top() >= first->geometry().bottom());
        section.set_row_error(row, QStringLiteral("Host validation failed"));
        QVERIFY(!section.error_label(row)->isHidden());
        section.set_field_visible(section.field(row), false);
        QVERIFY(section.error_label(row)->isHidden());
        section.set_field_visible(section.field(row), true);
        section.set_presentation(value, platform_profile::desktop_qt);
        QCOMPARE(first->minimumHeight(), 25);
        QCOMPARE(second->minimumHeight(), 0);
        QCOMPARE(
            section.row_error(row), QStringLiteral("Host validation failed")
        );
        section.set_row_error(row, {});
    }
}

void shared_ui_tests::editor_scroll_retains_draft_and_footer() {
    editor_panel panel;
    auto* draft = new QLineEdit(QStringLiteral("same draft"));
    panel.set_content(draft);
    panel.resize(500, 300);
    panel.show();
    draft->setFocus();
    for (int i = 0; i < 3; ++i) {
        panel.set_scrollable(true);
        auto* scroll = panel.findChild<QScrollArea*>();
        QVERIFY(scroll);
        QCOMPARE(scroll->widget(), draft);
        QVERIFY(!scroll->isAncestorOf(panel.buttons()));
        panel.set_scrollable(false);
        QCOMPARE(panel.content(), draft);
        QCOMPARE(draft->text(), QStringLiteral("same draft"));
        QCOMPARE(draft->parentWidget(), &panel);
    }
    auto* owner = new editor_panel;
    owner->set_scrollable(true);
    QPointer<QLineEdit> retired = new QLineEdit;
    owner->set_content(retired);
    owner->set_content(new QLineEdit);
    delete owner; // teardown before DeferredDelete must own both widgets
    QVERIFY(retired.isNull());
}

void shared_ui_tests::adaptive_surface_android_uses_touch_window() {
    QWidget viewport;
    viewport.resize(320, 640);
    viewport.show();
    QWidget home(&viewport);
    auto* input = new QLineEdit(QStringLiteral("exact draft"), &home);
    input->setMinimumWidth(220);
    apply_presentation(
        home, { material::system, platform_profile::android, {} }
    );
    adaptive_surface surface(home, *input);
    surface.set_preferred_focus(input);
    home.resize(90, 80);
    home.show();
    surface.place_in(home.rect());
    QVERIFY(surface.trigger()->isVisible());
    QVERIFY(surface.trigger()->height() >= 48);
    QVERIFY(surface.trigger()->width() >= 48);
    surface.trigger()->click();
    QVERIFY(surface.window());
    QVERIFY(surface.window()->isMaximized());
    QCOMPARE(presentation_for(*input).profile, platform_profile::android);
    auto* close = surface.window()->findChild<QDialogButtonBox*>()->button(
        QDialogButtonBox::Close
    );
    QVERIFY(close->minimumHeight() >= 48);
    surface.window()->reject();
    QCOMPARE(input->parentWidget(), &home);
    QCOMPARE(input->text(), QStringLiteral("exact draft"));
    QVERIFY(!surface.window());
    apply_presentation(
        home, { material::system, platform_profile::desktop_qt, {} }
    );
    surface.place_in(home.rect());
    QCOMPARE(surface.trigger()->minimumSize(), QSize(0, 0));
}

void shared_ui_tests::editor_footer_follows_platform() {
    QWidget home;
    apply_presentation(
        home, { material::system, platform_profile::desktop_qt, {} }
    );
    auto* column = new QVBoxLayout(&home);
    auto* panel = new editor_panel(&home);
    column->addWidget(panel);
    auto* content = new QWidget;
    auto* fields = new QVBoxLayout(content);
    auto* draft = new QLineEdit(QStringLiteral("same draft"));
    fields->addWidget(draft);
    auto* nested = new editor_panel(content);
    fields->addWidget(nested);
    apply_presentation(
        *nested, { material::system, platform_profile::desktop_qt, {} }
    );
    const auto nested_native
        = nested->buttons()->button(QDialogButtonBox::Ok)->minimumHeight();
    panel->set_content(content);
    home.resize(320, 640);
    home.show();
    auto* ok = panel->buttons()->button(QDialogButtonBox::Ok);
    const auto native = ok->minimumHeight();
    apply_presentation(
        home, { material::system, platform_profile::android, {} }
    );
    QTRY_VERIFY(ok->height() >= 48);
    QCOMPARE(
        nested->buttons()->button(QDialogButtonBox::Ok)->minimumHeight(),
        nested_native
    );
    auto* late = panel->buttons()->addButton(
        QStringLiteral("Later"), QDialogButtonBox::ActionRole
    );
    QTRY_VERIFY(late->height() >= 48);
    QSignalSpy accepted(panel, &editor_panel::accept_requested);
    ok->click();
    QCOMPARE(accepted.size(), 1);
    QCOMPARE(draft->text(), QStringLiteral("same draft"));
    apply_presentation(
        home, { material::system, platform_profile::desktop_qt, {} }
    );
    QTRY_COMPARE(ok->minimumHeight(), native);
    QCOMPARE(late->minimumHeight(), 0);
}

void shared_ui_tests::adaptive_surface_measurement_is_reversible() {
    QWidget home;
    auto* content = new QWidget(&home);
    auto* column = new QVBoxLayout(content);
    auto* nested = new QHBoxLayout;
    auto* text = new QLabel(
        QStringLiteral("A long translated explanation with several words")
    );
    text->setWordWrap(true);
    nested->addWidget(text);
    nested->addSpacing(13);
    column->addLayout(nested);
    auto* command = new QPushButton(QStringLiteral("Command"));
    column->addWidget(command);
    auto* direct
        = new QLabel(QStringLiteral("Direct translated wrapping text"));
    direct->setWordWrap(true);
    column->addWidget(direct);
    const auto original = text->minimumSize();
    const auto direct_minimum = direct->minimumSize();
    adaptive_surface surface(home, *content);
    home.resize(600, 400);
    home.show();
    surface.place_in(home.rect());
    QCOMPARE(text->minimumSize(), original);
    QVERIFY(content->isVisible());
    QCOMPARE(direct->minimumSize(), direct_minimum);
    home.resize(120, 85);
    surface.place_in(home.rect());
    QVERIFY(surface.trigger()->isVisible());
    direct->setText(QStringLiteral("Short"));
    text->setText(QStringLiteral("Short"));
    command->hide();
    QTRY_VERIFY(content->isVisible());
    QCOMPARE(text->minimumSize(), original);
    QVERIFY(!surface.trigger()->isVisible());
    text->setText(QStringLiteral(
        "A translated label that cannot fit into this small area"
    ));
    command->show();
    QTRY_VERIFY(surface.trigger()->isVisible());
    text->setText(QStringLiteral("Short"));
    command->hide();
    QTRY_VERIFY(content->isVisible());
    QCOMPARE(text->minimumSize(), original);
    QCOMPARE(direct->minimumSize(), direct_minimum);

    class during_resize final : public QObject {
    public:
        std::function<void()> change;

        bool eventFilter(QObject*, QEvent* event) override {
            if (event->type() == QEvent::Resize && change) {
                auto callback = std::exchange(change, {});
                callback();
            }
            return false;
        }
    } invalidation;

    content->installEventFilter(&invalidation);
    invalidation.change = [&] {
        direct->setText(
            QStringLiteral("Another long translation arriving during layout")
        );
        surface.place_in(QRect(0, 0, 90, 60));
    };
    surface.place_in(QRect(0, 0, 320, 200));
    QTRY_VERIFY(surface.trigger()->isVisible());
    QVERIFY(!invalidation.change);
    direct->setText(QStringLiteral("Short"));
    surface.place_in(home.rect());
    QTRY_VERIFY(content->isVisible());
    QCOMPARE(direct->minimumSize(), direct_minimum);

    QWidget framed_home;
    auto* frame = new QFrame(&framed_home);
    frame->setContentsMargins(5, 6, 7, 8);
    auto* fields = new QHBoxLayout(frame);
    fields->setContentsMargins(3, 4, 5, 6);
    auto* fixed = new QWidget;
    fixed->setFixedSize(80, 30);
    fields->addWidget(fixed);
    adaptive_surface framed(framed_home, *frame);
    framed_home.show();
    framed.place_in(QRect(0, 0, 99, 54));
    QVERIFY(framed.trigger()->isVisible());
    framed.place_in(QRect(0, 0, 100, 54));
    QVERIFY(frame->isVisible());
    QVERIFY(!framed.trigger()->isVisible());
}

void shared_ui_tests::adaptive_surface_undersized_touch_targets() {
    QWidget viewport;
    viewport.resize(320, 640);
    viewport.show();
    QWidget home(&viewport);
    auto* content = new QLineEdit(&home);
    content->setMinimumWidth(220);
    adaptive_surface surface(home, *content);
    surface.set_description(
        QStringLiteral("…"), QStringLiteral("Show controls")
    );
    surface.set_preferred_focus(content);
    home.show();
    for (auto value : { material::system, material::felt, material::slate }) {
        for (auto direction : { Qt::LeftToRight, Qt::RightToLeft }) {
            home.setLayoutDirection(direction);
            apply_presentation(home, { value, platform_profile::android, {} });
            for (auto size : { QSize(120, 85), QSize(85, 120), QSize(54, 38),
                               QSize(38, 54) }) {
                home.resize(size);
                surface.place_in(home.rect());
                auto* trigger = surface.trigger();
                QVERIFY(trigger->isVisible());
                QVERIFY(trigger->width() >= 48 && trigger->height() >= 48);
                QVERIFY(trigger->parentWidget()->rect().contains(
                    trigger->geometry()
                ));
                QVERIFY(trigger->visibleRegion().contains(trigger->rect()));
                QCOMPARE(
                    trigger->accessibleName(), QStringLiteral("Show controls")
                );
                surface.open();
                auto* dialog = surface.window();
                QVERIFY(dialog);
                dialog->activateWindow();
                QTRY_VERIFY(dialog->isActiveWindow());
                QTRY_VERIFY(content->hasFocus());
                content->setText(QStringLiteral("retained draft"));
                home.resize(600, 400);
                surface.place_in(home.rect());
                QCOMPARE(surface.window(), dialog);
                dialog->reject();
                QCOMPARE(content->parentWidget(), &home);
                QVERIFY(content->isVisible());
                QTRY_VERIFY(viewport.isActiveWindow());
                QTRY_VERIFY(content->hasFocus());
                QCOMPARE(content->text(), QStringLiteral("retained draft"));
            }
            home.resize(38, 54);
            surface.place_in(home.rect());
            home.hide();
            QTRY_VERIFY(!surface.trigger()->isVisible());
            home.show();
            QTRY_VERIFY(surface.trigger()->isVisible());
            apply_presentation(
                home, { material::system, platform_profile::desktop_qt, {} }
            );
            surface.place_in(home.rect());
            QCOMPARE(surface.trigger()->minimumSize(), QSize(0, 0));
        }
    }
    home.resize(38, 54);
    surface.place_in(home.rect());
    surface.open();
    auto* background = surface.window();
    background->activateWindow();
    QTRY_VERIFY(background->isActiveWindow());
    QWidget foreground;
    foreground.show();
    foreground.activateWindow();
    QTRY_VERIFY(foreground.isActiveWindow());
    background->reject();
    QCOMPARE(QApplication::activeWindow(), &foreground);
}
