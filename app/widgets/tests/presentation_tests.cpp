#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/readout_group.hpp"
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolBar>
#include <QVBoxLayout>
#include <QtTest/QtTest>
#include <stdexcept>

using namespace shared_ui::qt;

void shared_ui_tests::presentation_windows_and_previews_are_independent() {
    QWidget felt;
    QWidget slate;
    QVBoxLayout layout(&felt);
    QLineEdit edit(&felt);
    layout.addWidget(&edit);
    apply_presentation(
        felt,
        { material::felt, platform_profile::desktop_qt, { QColor("#104a78") } }
    );
    apply_presentation(
        slate, { material::slate, platform_profile::desktop_qt, {} }
    );
    QWidget preview(&felt);
    QPushButton button(QStringLiteral("Native"), &preview);
    QLabel brand(&preview);
    QPixmap glyph(20, 20);
    glyph.fill(Qt::transparent);
    brand.setPixmap(glyph);
    set_presentation_role(brand, QStringLiteral("brand-icon"));
    auto* native_scope = new presentation_scope(preview);
    native_scope->apply({ material::system, platform_profile::desktop_qt, {} });
    felt.show();
    slate.show();
    preview.show();
    edit.setFocus();
    QCoreApplication::processEvents();
    const auto native = button.palette().color(QPalette::Button);
    QCOMPARE(native, QApplication::palette().color(QPalette::Button));
    QCOMPARE(material_for(edit).surface, QColor("#104a78"));
    QCOMPARE(presentation_for(button).value, material::system);
    apply_presentation(
        felt,
        { material::felt, platform_profile::desktop_qt, { QColor("#771a31") } }
    );
    QCoreApplication::processEvents();
    QCOMPARE(button.palette().color(QPalette::Button), native);
    QCOMPARE(presentation_for(slate).value, material::slate);
    QCOMPARE(material_for(edit).surface, QColor("#771a31"));
    QCOMPARE(material_for(slate).surface, QColor("#232629"));
    QCOMPARE(edit.parentWidget(), &felt);
    QCOMPARE(brand.sizeHint().width(), 20);
    delete native_scope;
    QCOMPARE(presentation_for(button).value, material::felt);
    QCOMPARE(brand.sizeHint().width(), 33);
}

void shared_ui_tests::presentation_restores_native_and_local_overrides() {
    QWidget window;
    const QPalette palette = window.palette();
    const QFont font = window.font();
    const auto style = window.style();
    window.setStyleSheet(QStringLiteral("QLabel { margin: 1px; }"));
    const auto sheet = window.styleSheet();
    auto* scope = new presentation_scope(window);
    for (int i = 0; i < 4; ++i) {
        scope->apply({ material::felt, platform_profile::desktop_qt, {} });
        scope->apply({ material::slate, platform_profile::desktop_qt, {} });
        scope->apply({ material::system, platform_profile::desktop_qt, {} });
        QCOMPARE(window.styleSheet(), sheet);
        QCOMPARE(
            window.palette().color(QPalette::Button),
            palette.color(QPalette::Button)
        );
        QCOMPARE(window.font(), font);
    }
    material_context partial;
    partial.overlay_surface = Qt::red;
    scope->apply(
        { material::system, platform_profile::desktop_qt, partial },
        presentation_surface::overlay
    );
    QCOMPARE(window.palette(), palette);
    QCOMPARE(window.styleSheet(), sheet);
    delete scope;
    QCOMPARE(window.styleSheet(), sheet);
    window.setStyleSheet({});
    QCOMPARE(window.style(), style);
    QCOMPARE(window.palette(), palette);
    QCOMPARE(window.font(), font);
}

void shared_ui_tests::presentation_tracks_children_roles_and_native_palette() {
    QWidget window;
    apply_presentation(
        window, { material::felt, platform_profile::desktop_qt, {} }
    );
    window.show();
    // Construction emits child ParentChange while QToolBar is still creating
    // its menu. Scopes must wait for polish instead of refreshing that tree.
    auto* late_toolbar = new QToolBar(&window);
    late_toolbar->addAction(QStringLiteral("Late toolbar command"));
    late_toolbar->show();
    QCoreApplication::processEvents();
    auto* button = new QPushButton(QStringLiteral("Apply"), &window);
    button->setObjectName(QStringLiteral("host_owned_identity"));
    set_presentation_role(*button, QStringLiteral("primary"));
    button->show();
    QTRY_VERIFY(!button->property("appearance_scope").toString().isEmpty());
    QCOMPARE(button->objectName(), QStringLiteral("host_owned_identity"));
    auto* brand = new QLabel(&window);
    brand->setPixmap(QPixmap(20, 20));
    set_presentation_role(*brand, QStringLiteral("brand-icon"));
    brand->show();
    QTRY_COMPARE(brand->sizeHint().width(), 33); // 20px icon + 5/8px padding
    apply_presentation(
        window, { material::system, platform_profile::desktop_qt, {} }
    );
    const QPalette original = QApplication::palette();
    QPalette dark = original;
    dark.setColor(QPalette::Button, QColor("#181d22"));
    QApplication::setPalette(dark);
    QTRY_COMPARE(button->palette().color(QPalette::Button), QColor("#181d22"));
    QApplication::setPalette(original);
    QTRY_COMPARE(
        button->palette().color(QPalette::Button),
        original.color(QPalette::Button)
    );
}

void shared_ui_tests::presentation_respects_owned_components_and_android() {
    QWidget window;
    QVBoxLayout layout(&window);
    action_group actions(&window);
    readout_group readout(&window);
    layout.addWidget(&actions);
    layout.addWidget(&readout);
    readout.set_items(
        { { QStringLiteral("Count"),
            QStringLiteral("12"),
            {},
            {},
            readout_tone::normal,
            true,
            {} } }
    );
    window.show();
    apply_presentation(
        window,
        { material::felt, platform_profile::desktop_qt, { QColor("#283c71") } }
    );
    QCOMPARE(actions.presentation_material(), material::felt);
    bool rejected = false;
    try {
        presentation_scope unsupported(actions);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    QVERIFY(rejected);
    QCOMPARE(readout.tokens().surface, QColor("#283c71"));
    readout.set_items(
        { { QStringLiteral("Count"),
            QStringLiteral("12"),
            {},
            {},
            readout_tone::normal,
            true,
            {} },
          { QStringLiteral("Late cell"),
            QStringLiteral("34"),
            {},
            {},
            readout_tone::normal,
            true,
            {} } }
    );
    QAction late(QStringLiteral("Late command"), &window);
    actions.set_actions({ &late });
    QCoreApplication::processEvents();
    for (auto* child : actions.findChildren<QWidget*>())
        QVERIFY(child->property("appearance_scope").toString().isEmpty());
    const auto cells = readout.findChildren<QWidget*>();
    QVERIFY(!cells.isEmpty());
    for (auto* cell : cells)
        QVERIFY(cell->property("appearance_scope").toString().isEmpty());
    apply_presentation(
        window, { material::system, platform_profile::desktop_qt, {} }
    );
    QCOMPARE(actions.presentation_material(), material::system);
    QCOMPARE(readout.presentation_material(), material::system);
    QCOMPARE(
        readout.tokens().panel, QApplication::palette().color(QPalette::Window)
    );
    apply_presentation(
        window, { material::slate, platform_profile::android, {} }
    );
    QCOMPARE(presentation_for(window).value, material::system);
    QVERIFY(window.styleSheet().isEmpty());
}

void shared_ui_tests::presentation_lifetime_is_bounded_by_its_window() {
    auto* window = new QWidget;
    QPointer<QObject> scope = new presentation_scope(*window);
    auto* concrete = dynamic_cast<presentation_scope*>(scope.data());
    QVERIFY(concrete);
    concrete->apply({ material::felt, platform_profile::desktop_qt, {} });
    bool duplicate_rejected = false;
    try {
        presentation_scope duplicate(*window);
    } catch (const std::invalid_argument&) {
        duplicate_rejected = true;
    }
    QVERIFY(duplicate_rejected);
    QWidget independent;
    auto* retained = new QPushButton(QStringLiteral("Retained"), window);
    window->show();
    retained->show();
    QCoreApplication::processEvents();
    retained->setParent(&independent);
    delete window;
    QVERIFY(scope.isNull());
    retained->show();
    QCoreApplication::processEvents();
    QCOMPARE(
        retained->palette().color(QPalette::Button),
        independent.palette().color(QPalette::Button)
    );
    QVERIFY(independent.styleSheet().isEmpty());
}

void shared_ui_tests::material_resources_are_provider_owned() {
    for (const auto* asset :
         { "brand/kit_check.svg", "brand/kit_close.svg",
           "brand/fonts/Archivo-Regular.ttf", "brand/fonts/Archivo-OFL.txt",
           "brand/fonts/DejaVuSansMono-LICENSE.txt" }) {
        const auto path = material_resource_path(QString::fromLatin1(asset));
        QVERIFY2(!path.isEmpty(), asset);
        QVERIFY(
            path.startsWith(QStringLiteral(":/shared_ui/"))
            || path.contains(QStringLiteral("/share/shared_ui/assets/"))
        );
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(!file.readAll().isEmpty());
        if (QString::fromLatin1(asset).endsWith(QStringLiteral(".svg"))) {
            QImageReader reader(path);
            QVERIFY(reader.canRead());
            QVERIFY(!reader.read().isNull());
        }
    }
    QVERIFY(material_resource_path(QStringLiteral("../outside.svg")).isEmpty());
    QVERIFY(material_resource_path(QStringLiteral("/outside.svg")).isEmpty());
    QVERIFY(material_resource_path(QStringLiteral("brand/absent-7f3c.svg"))
                .isEmpty());
}
