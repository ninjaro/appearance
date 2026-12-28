#include "appearance/appearance_editor.hpp"
#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/fonts.hpp"
#include "shared_ui/qt/micro_controls.hpp"
#include "shared_ui/qt/readout_group.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/status_badge.hpp"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include <memory>

using namespace shared_ui::qt;

namespace {
QString s(const char* text) { return QString::fromUtf8(text); }

void declare(appearance_model& model) {
    component_family surface { s("surface"),
                               s("Material"),
                               { { s("system"), s("System"), {}, {} },
                                 { s("felt"), s("Felt"), {}, {} },
                                 { s("slate"), s("Slate"), {}, {} } } };
    surface.role = family_role::material;
    model.set_families(
        { surface,
          { s("readout"),
            s("Readout"),
            { { s("strip"),
                s("Strip"),
                {},
                readout_variant_support(readout_variant::strip) },
              { s("list"),
                s("List"),
                {},
                readout_variant_support(readout_variant::list) } } },
          { s("actions"),
            s("Actions"),
            { { s("buttons"),
                s("Buttons"),
                {},
                action_variant_support(action_variant::labelled) },
              { s("pills"),
                s("Pills"),
                {},
                action_variant_support(action_variant::pills) } } } }
    );
    model.set_presets(
        { { s("native"),
            s("Native"),
            {},
            { { s("surface"), s("system") },
              { s("readout"), s("strip") },
              { s("actions"), s("buttons") } } },
          { s("operator"),
            s("Operator"),
            {},
            { { s("surface"), s("slate") },
              { s("readout"), s("list") },
              { s("actions"), s("pills") } } } }
    );
    model.load({ s("native"), {} });
}

quint64 request_id(const QSignalSpy& spy) {
    return spy.constLast()[0].toULongLong();
}
}

void shared_ui_tests::appearance_filters_materials_and_variants() {
    appearance_model model;
    declare(model);
    QVERIFY(!model.option_available(s("actions"), s("pills")));
    QVERIFY(!model.set_override(s("actions"), s("pills")));
    QVERIFY(model.choose_preset(s("operator")));
    QCOMPARE(model.presentation_material(), material::slate);
    QVERIFY(model.option_available(s("actions"), s("pills")));
    const auto saved = model.state();
    model.mark_saved();
    model.set_presentation(material::system, platform_profile::android);
    QCOMPARE(model.state(), saved);
    QVERIFY(!model.dirty());
    QCOMPARE(model.preset(), s("native"));
    QCOMPARE(model.presentation_material(), material::system);
    QVERIFY(!model.preset_available(s("operator")));
    QVERIFY(!model.option_available(s("readout"), s("list")));
    QVERIFY(model.option_available(s("surface"), s("slate")));
    QVERIFY(!model.choose_preset(s("operator")));
    model.set_presentation(material::system, platform_profile::desktop_kde);
    QCOMPARE(model.state(), saved);
    QCOMPARE(model.preset(), s("operator"));
    QVERIFY(model.choose_preset(s("native")));
    QVERIFY(model.undo_preset());
    QCOMPARE(model.state(), saved);
}

void shared_ui_tests::appearance_preserves_unavailable_choices() {
    appearance_model model;
    declare(model);
    const appearance_state saved { s("native"),
                                   { { s("surface"), s("unknown-material") },
                                     { s("actions"), s("pills") },
                                     { s("readout"), s("unknown-variant") },
                                     { s("foreign"), s("kept") } } };
    model.load(saved);
    model.reset_overrides();
    QCOMPARE(model.state(), saved);
    QVERIFY(model.choose_preset(s("native")));
    QCOMPARE(model.state(), saved);
    model.set_presentation(material::felt, platform_profile::desktop_qt);
    model.set_family_state(
        s("actions"), false, s("Temporarily unavailable"), false, {}
    );
    model.reset_overrides();
    QCOMPARE(model.state(), saved);
    QVERIFY(model.set_override(s("surface"), s("felt")));
    QCOMPARE(model.presentation_material(), material::felt);
    QVERIFY(!model.set_override(s("actions"), s("buttons")));
}

void shared_ui_tests::editor_correlates_asynchronous_saves() {
    appearance_model model;
    declare(model);
    appearance_editor editor(&model);
    editor.set_commit_style(commit_style::dialog);
    QSignalSpy saves(&editor, &appearance_editor::save_requested);
    QSignalSpy finished(&editor, &appearance_editor::finished);
    model.set_override(s("readout"), s("list"));
    const auto submitted = model.state();
    editor.command(editor_command::ok)->click();
    QVERIFY(editor.save_pending());
    editor.show();
    QVERIFY(!editor.close());
    editor.command(editor_command::save)->click();
    editor.command(editor_command::apply)->click();
    editor.command(editor_command::cancel)->click();
    QCOMPARE(saves.count(), 1);
    model.set_override(s("surface"), s("felt"));
    const auto edited = model.state();
    editor.report_saved(request_id(saves) + 1);
    QVERIFY(editor.save_pending());
    editor.report_saved(request_id(saves));
    QCOMPARE(model.saved(), submitted);
    QCOMPARE(model.state(), edited);
    QVERIFY(model.dirty());
    QCOMPARE(finished.count(), 0); // OK must not close over newer edits.
    editor.command(editor_command::apply)->click();
    QCOMPARE(saves.count(), 2);
    editor.report_save_failed(saves[0][0].toULongLong(), s("stale"), {});
    QVERIFY(editor.save_pending());
    editor.report_save_failed(request_id(saves), s("disk error"), {});
    QVERIFY(!editor.save_pending());
    QCOMPARE(model.saved(), submitted);
    editor.command(editor_command::ok)->click();
    editor.report_saved(request_id(saves));
    QVERIFY(!model.dirty());
    QCOMPARE(finished.count(), 1);
}

void shared_ui_tests::editor_reverts_trials_on_lifecycle_changes() {
    appearance_model model;
    declare(model);
    auto editor = std::make_unique<appearance_editor>(&model);
    QSignalSpy reverted(editor.get(), &appearance_editor::trial_reverted);
    editor->set_trial({ true, {}, {}, {} });
    editor->show();
    editor->command(editor_command::trial)->click();
    editor->hide();
    QCOMPARE(reverted.count(), 1);
    editor->show();
    editor->command(editor_command::trial)->click();
    editor->set_trial({ false, {}, {}, {} });
    QCOMPARE(reverted.count(), 2);
    editor->set_trial({ true, {}, {}, {} });
    editor->command(editor_command::trial)->click();
    QSignalSpy saves(editor.get(), &appearance_editor::save_requested);
    model.set_override(s("readout"), s("list"));
    editor->command(editor_command::save)->click();
    editor->report_save_failed(request_id(saves), s("Failed"), {});
    QCOMPARE(reverted.count(), 3);
    editor->command(editor_command::trial)->click();
    editor->close();
    QCOMPARE(reverted.count(), 4);
    editor->show();
    editor->command(editor_command::trial)->click();
    editor.reset();
    QCOMPARE(reverted.count(), 5);

    auto* transient = new appearance_model;
    declare(*transient);
    appearance_editor orphan(transient);
    orphan.set_trial({ true, {}, {}, {} });
    QSignalSpy retired(&orphan, &appearance_editor::trial_reverted);
    orphan.command(editor_command::trial)->click();
    delete transient;
    QCOMPARE(retired.count(), 1);
    QVERIFY(!orphan.isEnabled());
    QWidget window;
    appearance_editor embedded(&model, &window);
    embedded.set_trial({ true, {}, {}, {} });
    window.show();
    QSignalSpy hidden(&embedded, &appearance_editor::trial_reverted);
    embedded.command(editor_command::trial)->click();
    window.hide();
    QCOMPARE(hidden.count(), 1);
}

void shared_ui_tests::editor_owns_and_invalidates_previews() {
    appearance_model model;
    declare(model);
    appearance_editor editor(&model);
    int previews = 0;
    QPointer<QWidget> last;
    editor.set_preview_factory([&](const QString&, const QString&) {
        ++previews;
        last = new QLabel(s("Actual preview"));
        return last.data();
    });
    const int initial = previews;
    editor.set_presentation(material::system, platform_profile::desktop_kde);
    QVERIFY(previews > initial);
    const int before_edit = previews;
    QVERIFY(model.set_override(s("surface"), s("felt")));
    QVERIFY(previews > before_edit);
    QPalette palette = editor.palette();
    palette.setColor(QPalette::WindowText, QColor(25, 70, 100));
    const int before_palette = previews;
    editor.setPalette(palette);
    QVERIFY(previews > before_palette);
    const auto old = last;
    editor.invalidate_preview();
    QVERIFY(old.isNull());
    QWidget* reused = last;
    editor.set_preview_factory([reused](const QString&, const QString&) {
        return reused;
    });
    QCOMPARE(last.data(), reused);
    QPointer<QWidget> panel = new QLabel(s("Host panel"));
    editor.set_host_panel(panel, s("Settings"));
    editor.set_host_panel(panel, s("Renamed"));
    QVERIFY(panel);
    editor.set_host_panel(nullptr, {});
    QVERIFY(panel.isNull());
    // Reject an already-owned host widget and cycles without stealing it.
    QWidget owner;
    auto* authored = new QLabel(&owner);
    editor.set_host_panel(authored, {});
    QCOMPARE(authored->parentWidget(), &owner);
    editor.set_preview_factory([authored](const QString&, const QString&) {
        return authored;
    });
    QCOMPARE(authored->parentWidget(), &owner);
    editor.set_host_panel(&editor, {});
}

void shared_ui_tests::editor_filters_actual_cards() {
    appearance_model model;
    declare(model);
    appearance_editor editor(&model);
    editor.set_presentation(material::system, platform_profile::android);
    editor.select_family(s("readout"));
    QVERIFY(!editor.option_buttons()[2]->isEnabled());
    QVERIFY(!editor.preset_buttons()[1]->isEnabled());
    editor.select_family(s("actions"));
    QVERIFY(!editor.option_buttons()[2]->isEnabled());
    editor.set_presentation(material::felt, platform_profile::android);
    // Native preset explicitly selects System; an explicit material overrides
    // it.
    QVERIFY(model.set_override(s("surface"), s("felt")));
    QVERIFY(editor.option_buttons()[2]->isEnabled());
    model.set_presentation(material::system, platform_profile::desktop_qt);
    QCOMPARE(editor.command(editor_command::save)->text(), s("Save"));
    QVERIFY(!editor.showing_detail());
}

void shared_ui_tests::native_children_follow_palette_and_font() {
    const QPalette original = QApplication::palette();
    settings_section global(s("Global"));
    global.add_row(s("Field"), new QLineEdit);
    global.show();
    QPalette updated = original;
    updated.setColor(QPalette::WindowText, QColor(140, 50, 70));
    QApplication::setPalette(updated);
    QCoreApplication::processEvents();
    const QColor changed
        = global.label(0)->palette().color(QPalette::WindowText);
    QApplication::setPalette(original);
    QCOMPARE(changed, QColor(140, 50, 70));
    settings_section section(s("Native"));
    section.add_row(s("Name"), new QLineEdit);
    section.show();
    QPalette palette = section.palette();
    palette.setColor(QPalette::WindowText, QColor(33, 88, 144));
    palette.setColor(
        QPalette::Disabled, QPalette::WindowText, QColor(111, 112, 113)
    );
    section.setPalette(palette);
    QCOMPARE(
        section.label(0)->palette().color(QPalette::WindowText),
        QColor(33, 88, 144)
    );
    QFont font = section.font();
    font.setPointSizeF(font.pointSizeF() + 4);
    section.setFont(font);
    QCOMPARE(section.label(0)->font(), font);
    section.setEnabled(false);
    QCOMPARE(
        section.label(0)->palette().color(
            QPalette::Disabled, QPalette::WindowText
        ),
        QColor(111, 112, 113)
    );
    section.setLayoutDirection(Qt::RightToLeft);
    QCOMPARE(section.label(0)->layoutDirection(), Qt::RightToLeft);
    section.setEnabled(true);
    section.set_presentation(material::felt, platform_profile::desktop_qt);
    section.set_presentation(material::system, platform_profile::desktop_qt);
    QCOMPARE(
        section.label(0)->palette().color(QPalette::WindowText),
        QColor(33, 88, 144)
    );
    QVERIFY(section.styleSheet().isEmpty());
    action_group actions;
    QAction action(s("&Run"), &actions);
    actions.set_actions({ &action });
    actions.set_presentation(material::felt, platform_profile::desktop_qt);
    actions.set_presentation(material::system, platform_profile::desktop_qt);
    QVERIFY(actions.styleSheet().isEmpty());
    for (const auto* button : actions.buttons())
        QVERIFY(button->styleSheet().isEmpty());
    appearance_model model;
    declare(model);
    appearance_editor editor(&model);
    editor.set_identity({ {}, s("Native heading"), {} });
    QLabel* title = nullptr;
    for (auto* label : editor.findChildren<QLabel*>())
        if (label->text() == s("Native heading"))
            title = label;
    QVERIFY(title);
    const int original_height = title->fontMetrics().height();
    editor.setFont(font);
    QVERIFY(title->fontMetrics().height() > original_height);
    stepper value;
    QFont large = font;
    large.setPointSize(40);
    value.setFont(large);
    QVERIFY(value.sizeHint().height() >= value.fontMetrics().height());
    toggle_switch toggle(s("Native Android"));
    toggle.set_presentation(material::system, platform_profile::android);
    QVERIFY(toggle.sizeHint().height() >= 48);
    QVERIFY(toggle.sizeHint().width() >= 48);
    QImage image(section.size() * 2, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(2);
    image.fill(Qt::transparent);
    section.render(&image);
    QVERIFY(!image.isNull());
}

void shared_ui_tests::felt_uses_host_surface() {
    const material_context context { QColor(70, 40, 100) };
    const auto tokens = tokens_for(
        material::felt, platform_profile::desktop_qt, QPalette(), context
    );
    QCOMPARE(tokens.surface, context.felt_surface);
    QVERIFY(
        tokens.panel
        != tokens_for(material::felt, platform_profile::desktop_qt, QPalette())
               .panel
    );
    QVERIFY(contrast_ratio(tokens.text, tokens.panel) >= 4.5);
    QCOMPARE(
        tokens_for(
            material::system, platform_profile::desktop_qt, QPalette(), context
        )
            .surface,
        tokens_for(material::system, platform_profile::desktop_qt, QPalette())
            .surface
    );
    for (const auto surface :
         { Qt::white, Qt::black, Qt::red, Qt::green, Qt::blue, Qt::yellow }) {
        const auto varied = tokens_for(
            material::felt, platform_profile::desktop_qt, QPalette(),
            { QColor(surface) }
        );
        for (const auto& ink :
             { varied.text, varied.muted, varied.accent, varied.focus,
               varied.negative, varied.warning, varied.positive })
            QVERIFY(contrast_ratio(ink, varied.panel) >= 4.5);
    }
}

void shared_ui_tests::fonts_load_provider_data_and_retry() {
    const QString source
        = material_resource_path(s("sets/fonts/Archivo-Regular.ttf"));
    QVERIFY(source.startsWith(s(":/shared_ui/")));
    QVERIFY(QFile::exists(source));
    QLabel native(s("Native text 01234"));
    native.resize(240, 40);
    native.show();
    QCoreApplication::processEvents();
    const QImage native_before = native.grab().toImage();
    const bool had_archivo = QFontDatabase::families().contains(s("Archivo"));
    QSignalSpy changes(qApp, &QGuiApplication::fontDatabaseChanged);
    register_material_fonts();
    QCoreApplication::processEvents();
    QCOMPARE(native.grab().toImage(), native_before);
    QVERIFY(QFontDatabase::families().contains(s("Archivo")));
    if (!had_archivo)
        QVERIFY(!changes.isEmpty());
    const auto registered = changes.count();
    register_material_fonts();
    QCOMPARE(changes.count(), registered);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString later = directory.filePath(s("later.ttf"));
    register_fonts({ later });
    QCOMPARE(changes.count(), registered);
    QVERIFY(QFile::copy(source, later));
    register_fonts({ later });
    QVERIFY(changes.count() > registered);
}
