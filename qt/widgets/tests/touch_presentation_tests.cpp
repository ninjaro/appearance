#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/toolbar_presentation.hpp"
#include "shared_ui/qt/touch_kit.hpp"

#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QSpinBox>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtTest>

using namespace shared_ui::qt;

void shared_ui_tests::touch_controls_are_scoped_and_interactive() {
    QWidget root;
    QVBoxLayout layout(&root);
    QPushButton action(QStringLiteral("Apply"));
    QToolButton tool;
    tool.setText(QStringLiteral("Details"));
    QSpinBox spin;
    spin.setRange(-20, 20);
    QComboBox combo;
    combo.addItems({ QStringLiteral("First"), QStringLiteral("Second") });
    QCheckBox check(QStringLiteral("Enable option"));
    QSlider slider(Qt::Horizontal);
    slider.setRange(100, 1000);
    for (auto* widget :
         QList<QWidget*> { &action, &tool, &spin, &combo, &check, &slider })
        layout.addWidget(widget);
    action.setAccessibleName(QStringLiteral("Apply selected settings"));
    action.setShortcut(QKeySequence(QStringLiteral("Alt+A")));
    const auto policy = spin.focusPolicy();
    QWidget unrelated;
    QPushButton desktop(QStringLiteral("Desktop"), &unrelated);
    const auto desktop_hint = desktop.sizeHint();
    const auto native = root.palette();
    apply_presentation(
        root, { material::system, platform_profile::android, {} }
    );
    root.show();
    QCoreApplication::processEvents();
    for (auto* widget :
         QList<QWidget*> { &action, &tool, &spin, &combo, &check, &slider }) {
        QVERIFY2(widget->height() >= 48, widget->metaObject()->className());
        QCOMPARE(
            widget->palette().color(QPalette::Button),
            native.color(QPalette::Button)
        );
    }
    QCOMPARE(desktop.sizeHint(), desktop_hint);
    QVERIFY(unrelated.styleSheet().isEmpty());
    QCOMPARE(spin.focusPolicy(), policy);
    const int ordinary_tool_height = tool.minimumHeight();
    tool.setCheckable(true);
    set_presentation_role(tool, QStringLiteral("primary"));
    QTRY_VERIFY(tool.minimumHeight() > ordinary_tool_height);
    QTest::mouseClick(&tool, Qt::LeftButton);
    QVERIFY(tool.isChecked());
    set_presentation_role(tool, {});
    QTRY_COMPARE(tool.minimumHeight(), ordinary_tool_height);

    QSignalSpy clicked(&action, &QPushButton::clicked);
    action.setFocus();
    QTest::keyClick(&action, Qt::Key_Space);
    QCOMPARE(clicked.size(), 1);
    check.setFocus();
    QTest::keyClick(&check, Qt::Key_Space);
    QVERIFY(check.isChecked());
    spin.setValue(4);
    QTest::keyClick(&spin, Qt::Key_Up);
    QCOMPARE(spin.value(), 5);
    combo.setCurrentIndex(0);
    QTest::keyClick(&combo, Qt::Key_Down);
    QCOMPARE(combo.currentIndex(), 1);
    slider.setValue(300);
    QTest::keyClick(&slider, Qt::Key_Right);
    QVERIFY(slider.value() > 300);
    QCOMPARE(slider.minimum(), 100);
    QCOMPARE(slider.maximum(), 1000);
    const auto* accessible = QAccessible::queryAccessibleInterface(&action);
    QVERIFY(accessible);
    QCOMPARE(accessible->text(QAccessible::Name), action.accessibleName());
    action.setEnabled(false);
    QTest::keyClick(&action, Qt::Key_Space);
    QCOMPARE(clicked.size(), 1);
    QCOMPARE(action.shortcut(), QKeySequence(QStringLiteral("Alt+A")));

    const QPalette system_palette = QApplication::palette();
    QPalette dark = system_palette;
    dark.setColor(QPalette::Button, QColor("#232b35"));
    dark.setColor(QPalette::Highlight, QColor("#587ba2"));
    QApplication::setPalette(dark);
    const bool dark_updated = QTest::qWaitFor([&] {
        return action.palette().color(QPalette::Button) == QColor("#232b35");
    });
    QApplication::setPalette(system_palette);
    const bool native_restored = QTest::qWaitFor([&] {
        return action.palette().color(QPalette::Button)
            == system_palette.color(QPalette::Button);
    });
    QVERIFY(dark_updated);
    QVERIFY(native_restored);

    QWidget overlay;
    QVBoxLayout overlay_layout(&overlay);
    QLineEdit input(&overlay);
    QPushButton overlay_button(QStringLiteral("Check"), &overlay);
    set_presentation_role(overlay_button, QStringLiteral("primary"));
    QComboBox overlay_combo(&overlay);
    overlay_combo.addItem(QStringLiteral("Selected option"));
    action_group commands(&overlay);
    QAction details(QStringLiteral("Details"), &overlay);
    commands.set_actions({ &details });
    overlay_layout.addWidget(&input);
    overlay_layout.addWidget(&overlay_button);
    overlay_layout.addWidget(&overlay_combo);
    overlay_layout.addWidget(&commands);
    material_context context;
    context.overlay_surface = QColor("#10472c");
    context.overlay_text = QColor("#dbba34");
    context.overlay_input = QColor("#123e27");
    apply_presentation(
        overlay, { material::system, platform_profile::android, context },
        presentation_surface::overlay
    );
    overlay.show();
    QCoreApplication::processEvents();
    QCOMPARE(input.palette().color(QPalette::Base), context.overlay_input);
    QCOMPARE(input.palette().color(QPalette::Text), context.overlay_text);
    QCOMPARE(
        overlay_button.palette().color(QPalette::Button),
        context.overlay_surface
    );
    QCOMPARE(
        overlay_button.palette().color(QPalette::ButtonText),
        context.overlay_text
    );
    QCOMPARE(
        overlay_combo.palette().color(QPalette::Base), context.overlay_input
    );
    QCOMPARE(
        overlay_combo.palette().color(QPalette::Text), context.overlay_text
    );
    QCOMPARE(
        commands.button_for(&details)->palette().color(QPalette::Button),
        context.overlay_surface
    );
    QCOMPARE(
        commands.button_for(&details)->palette().color(QPalette::ButtonText),
        context.overlay_text
    );
    overlay_button.setEnabled(false);
    QCOMPARE(
        overlay_button.palette().color(
            QPalette::Disabled, QPalette::ButtonText
        ),
        QApplication::palette().color(QPalette::Disabled, QPalette::ButtonText)
    );
    QVERIFY(overlay.styleSheet().isEmpty());
}

void shared_ui_tests::touch_presentation_restores_host_overrides() {
    QWidget root;
    QVBoxLayout layout(&root);
    QSpinBox spin;
    spin.setMinimumSize(96, 35);
    spin.setStyleSheet(QStringLiteral("QSpinBox { color: #125879; }"));
    const auto child_sheet = spin.styleSheet();
    QPalette palette = spin.palette();
    palette.setColor(QPalette::Base, QColor("#e8e2d0"));
    spin.setPalette(palette);
    QFont font = spin.font();
    font.setPointSize(17);
    spin.setFont(font);
    spin.setFocusPolicy(Qt::ClickFocus);
    layout.addWidget(&spin);
    QPushButton fixed(QStringLiteral("Fixed host control"));
    fixed.setFixedSize(41, 29);
    layout.addWidget(&fixed);
    root.setStyleSheet(QStringLiteral("QLabel { margin: 3px; }"));
    const auto original = root.styleSheet();
    QPushButton emphasised(QStringLiteral("Host font"));
    QFont host_font = emphasised.font();
    host_font.setPointSize(19);
    host_font.setWeight(QFont::Normal);
    emphasised.setFont(host_font);
    set_presentation_role(emphasised, QStringLiteral("primary"));
    layout.addWidget(&emphasised);
    auto* scope = new presentation_scope(root);
    root.show();
    for (int i = 0; i < 3; ++i) {
        scope->apply({ material::system, platform_profile::android, {} });
        QCoreApplication::processEvents();
        QVERIFY(spin.height() >= 48);
        scope->apply({ material::system, platform_profile::desktop_qt, {} });
        QCoreApplication::processEvents();
        QCOMPARE(root.styleSheet(), original);
        QCOMPARE(emphasised.font(), host_font);
        QCOMPARE(fixed.minimumSize(), QSize(41, 29));
        QCOMPARE(fixed.maximumSize(), QSize(41, 29));
        QCOMPARE(spin.minimumSize(), QSize(96, 35));
        QCOMPARE(spin.styleSheet(), child_sheet);
        QCOMPARE(spin.palette().color(QPalette::Base), QColor("#e8e2d0"));
        QCOMPARE(spin.font(), font);
        QCOMPARE(spin.focusPolicy(), Qt::ClickFocus);
    }
    scope->apply({ material::system, platform_profile::android, {} });
    const auto updated = QStringLiteral("QLabel { margin: 5px; }");
    root.setStyleSheet(updated);
    QPalette newer = root.palette();
    newer.setColor(QPalette::Window, QColor("#becada"));
    root.setPalette(newer);
    QFont newer_font = root.font();
    newer_font.setPointSize(16);
    root.setFont(newer_font);
    QCoreApplication::processEvents();
    scope->apply({ material::system, platform_profile::desktop_qt, {} });
    QCOMPARE(root.styleSheet(), updated);
    QCOMPARE(root.palette().color(QPalette::Window), QColor("#becada"));
    QCOMPARE(root.font(), newer_font);
    scope->apply({ material::system, platform_profile::android, {} });
    spin.setMinimumHeight(
        79
    ); // a host edit made while touch presentation is active
    scope->apply({ material::system, platform_profile::android, {} });
    QPalette edited = spin.palette();
    edited.setColor(QPalette::Base, QColor("#e2d0ba"));
    spin.setPalette(edited);
    delete scope;
    QCOMPARE(spin.palette().color(QPalette::Base), QColor("#e2d0ba"));
    QCOMPARE(root.styleSheet(), updated);
    QCOMPARE(spin.minimumSize(), QSize(96, 79));
    QCOMPARE(spin.styleSheet(), child_sheet);
    QCOMPARE(spin.font(), font);

    settings_section section;
    QSpinBox form_field;
    form_field.setMinimumHeight(31);
    section.add_row(QStringLiteral("Host field"), &form_field);
    section.show();
    for (int i = 0; i < 3; ++i) {
        section.set_presentation(material::system, platform_profile::android);
        QCoreApplication::processEvents();
        QVERIFY(form_field.height() >= 48);
        section.set_presentation(
            material::system, platform_profile::desktop_qt
        );
        QCOMPARE(form_field.minimumHeight(), 31);
    }
}

void shared_ui_tests::touch_roles_follow_late_children_and_nested_scopes() {
    QWidget root;
    QVBoxLayout layout(&root);
    QWidget preview;
    QPushButton native(QStringLiteral("Native preview"), &preview);
    const auto native_hint = native.sizeHint();
    apply_presentation(
        preview, { material::system, platform_profile::desktop_qt, {} }
    );
    layout.addWidget(&preview);
    apply_presentation(
        root, { material::system, platform_profile::android, {} }
    );
    root.show();
    auto* button = new QPushButton(QStringLiteral("A long translated action"));
    button->setObjectName(QStringLiteral("host-command"));
    layout.addWidget(button);
    button->show();
    QTRY_VERIFY(button->height() >= 48);
    QCOMPARE(native.sizeHint(), native_hint);
    const auto ordinary = button->sizeHint();
    for (int i = 0; i < 3; ++i) {
        set_presentation_role(*button, QStringLiteral("primary"));
        QTRY_VERIFY(button->sizeHint().height() > ordinary.height());
        set_presentation_role(*button, QStringLiteral("inline-info"));
        QCoreApplication::processEvents();
        const auto inline_height = button->minimumHeight();
        set_presentation_role(*button, QStringLiteral("compact"));
        QTRY_VERIFY(button->minimumHeight() >= inline_height);
        set_presentation_role(*button, {});
        QTRY_COMPARE(button->sizeHint(), ordinary);
    }
    QWidget late_preview(&root);
    QPushButton late_native(QStringLiteral("New nested scope"), &late_preview);
    const auto original_minimum = late_native.minimumSize();
    layout.addWidget(&late_preview);
    late_preview.show();
    late_native.show();
    QTRY_VERIFY(late_native.minimumHeight() >= 48);
    const auto sibling_minimum = button->minimumSize();
    const auto sibling_sheet = button->styleSheet();
    auto* nested = new presentation_scope(late_preview);
    QCOMPARE(button->minimumSize(), sibling_minimum);
    QCOMPARE(button->styleSheet(), sibling_sheet);
    nested->apply({ material::system, platform_profile::desktop_qt, {} });
    QCoreApplication::processEvents();
    QCOMPARE(late_native.minimumSize(), original_minimum);
    QVERIFY(late_native.styleSheet().isEmpty());
    delete nested;
    QTRY_VERIFY(late_native.minimumHeight() >= 48);

    // A real mobile shell creates the toolbar after applying its window scope.
    // Capture its native minima before scoped CSS polishes the new buttons.
    QToolBar late_bar(&root);
    layout.addWidget(&late_bar);
    auto* late_action = late_bar.addAction(
        root.style()->standardIcon(QStyle::SP_MediaPlay), QStringLiteral("Run")
    );
    set_toolbar_presentation(late_bar, toolbar_variant::compact);
    late_bar.show();
    auto* late_button
        = qobject_cast<QToolButton*>(late_bar.widgetForAction(late_action));
    QVERIFY(late_button);
    QTRY_COMPARE(late_button->minimumWidth(), 48);
    auto* bar_scope = new presentation_scope(late_bar);
    bar_scope->apply({ material::system, platform_profile::desktop_qt, {} });
    QCoreApplication::processEvents();
    QCOMPARE(late_button->minimumSize(), QSize(0, 0));

    root.setLayoutDirection(Qt::RightToLeft);
    QCOMPARE(button->layoutDirection(), Qt::RightToLeft);
    QCOMPARE(button->objectName(), QStringLiteral("host-command"));
    // Moving a live control out of the scope must release its touch rules.
    button->setParent(&preview);
    button->show();
    QCoreApplication::processEvents();
    QCOMPARE(presentation_for(*button).profile, platform_profile::desktop_qt);
    QVERIFY(button->sizeHint().height() < ordinary.height());
    QPointer<QWidget> lifetime = button;
    delete button;
    QVERIFY(lifetime.isNull());
}

void shared_ui_tests::touch_scope_ignores_helper_children() {
    // Style animations, timers and other helper objects come and go under a
    // scoped widget while a refresh restyles it. Following them made every
    // refresh schedule the next one: an endless restyle loop on Android.
    QWidget root;
    QVBoxLayout layout(&root);
    auto* slider = new QSlider(Qt::Horizontal);
    layout.addWidget(slider);
    apply_presentation(root, { material::felt, platform_profile::android, {} });
    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    QTest::qWait(50);

    struct counter final : QObject {
        int restyles = 0;

        bool eventFilter(QObject*, QEvent* event) override {
            if (event->type() == QEvent::StyleChange
                || event->type() == QEvent::PaletteChange)
                ++restyles;
            return false;
        }
    } changes;

    slider->installEventFilter(&changes);
    for (int i = 0; i < 5; ++i) {
        delete new QObject(&root);
        QCoreApplication::processEvents();
    }
    QCOMPARE(changes.restyles, 0);

    // A new widget is still decorated.
    auto* late = new QPushButton(QStringLiteral("Late"));
    layout.addWidget(late);
    late->show();
    QTRY_VERIFY(late->minimumHeight() >= 48);
}

void shared_ui_tests::touch_scope_follows_runtime_text_scale() {
    // Android's font size can change while a phone shell is open. Plain
    // labels under the shell's kit scope must follow the application font,
    // not keep the size the scope saw when it was applied.
    const auto size = [](const QFont& font) {
        return font.pointSizeF() > 0 ? font.pointSizeF()
                                     : qreal(font.pixelSize());
    };
    prepare_touch_application(material::slate);
    QWidget window;
    QVBoxLayout outer(&window);
    auto* shell = new QWidget;
    outer.addWidget(shell);
    QVBoxLayout inner(shell);
    auto* label = new QLabel(QStringLiteral("Lines"));
    inner.addWidget(label);
    // A font the host chose stays the host's.
    auto* fixed = new QLabel(QStringLiteral("00:12"));
    QFont fixed_font = fixed->font();
    fixed_font.setPixelSize(31);
    fixed->setFont(fixed_font);
    inner.addWidget(fixed);
    apply_presentation(
        *shell, { material::slate, platform_profile::android, {} }
    );
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const qreal base = size(QApplication::font());
    QCOMPARE(size(label->font()), base);
    set_touch_text_scale(1.5);
    QTRY_COMPARE(size(label->font()), size(QApplication::font()));
    QVERIFY(size(label->font()) > base);
    QCOMPARE(fixed->font().pixelSize(), 31);
    set_touch_text_scale(1.0);
    QTRY_COMPARE(size(label->font()), base);
    QCOMPARE(fixed->font().pixelSize(), 31);
}

void shared_ui_tests::touch_kit_scope_themes_native_forms() {
    QWidget root;
    QVBoxLayout layout(&root);
    auto* group = new QGroupBox(QStringLiteral("Source"));
    auto* rows = new QVBoxLayout(group);
    auto* caption = new QLabel(QStringLiteral("Path"));
    auto* path = new QLineEdit;
    auto* file = new QRadioButton(QStringLiteral("File"));
    auto* kit = new touch_label(
        QStringLiteral("Kit note"), touch_type::small, touch_ink::muted
    );
    for (auto* widget : QList<QWidget*> { caption, path, file, kit })
        rows->addWidget(widget);
    layout.addWidget(group);
    path->setMinimumHeight(30);
    apply_presentation(
        root, { material::slate, platform_profile::android, {} }
    );
    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    const auto t = touch_tokens_for(material::slate, root.palette());

    // A kit scope on a phone themes the native forms its host keeps...
    QVERIFY(root.styleSheet().contains(
        QStringLiteral("QGroupBox[appearance_scope=")
    ));
    QVERIFY(
        root.styleSheet().contains(QStringLiteral(".QLabel[appearance_scope="))
    );
    QTRY_COMPARE(caption->palette().color(QPalette::WindowText), t.text);
    QVERIFY(path->minimumHeight() >= 48);
    QVERIFY(file->minimumHeight() >= 48);
    // ...but never a kit component, which keeps its own ink.
    QCOMPARE(kit->palette().color(QPalette::WindowText), t.muted);

    // System keeps the native look with touch geometry only.
    apply_presentation(
        root, { material::system, platform_profile::android, {} }
    );
    QVERIFY(!root.styleSheet().contains(QStringLiteral("QGroupBox")));
    QVERIFY(path->minimumHeight() >= 48);
    // Leaving the phone profile restores the host's own minimum.
    apply_presentation(
        root, { material::slate, platform_profile::desktop_qt, {} }
    );
    QTRY_COMPARE(path->minimumHeight(), 30);
}
