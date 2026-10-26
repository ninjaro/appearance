#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/appearance_editor.hpp"

#include <QAbstractButton>
#include <QAccessible>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QtTest>

#include <algorithm>
#include <memory>

using shared_ui::qt::appearance_editor;
using shared_ui::qt::appearance_model;
using shared_ui::qt::appearance_state;
using shared_ui::qt::commit_style;
using shared_ui::qt::editor_command;

namespace {
QString s(const char* text) { return QString::fromUtf8(text); }

// A small host: two families, two presets, one saved override.
struct editor_host {
    appearance_model model;
    std::unique_ptr<appearance_editor> editor;

    explicit editor_host(
        const appearance_state& saved
        = { s("felt"), { { s("speed"), s("hidden") } } }
    ) {
        model.set_families(
            {
                { s("frame"),
                  s("Slot frame"),
                  { { s("classic"), s("Classic"), {} },
                    { s("thin"), s("Thin outline"), {} } },
                  true,
                  {},
                  true,
                  s("On table") },
                { s("speed"),
                  s("Pickup interval text"),
                  { { s("shown"), s("Shown"), {} },
                    { s("hidden"), s("Hidden"), {} } },
                  true,
                  {},
                  false,
                  s("Not shown now") },
                { s("clock"),
                  s("KDE game clock"),
                  { { s("strip"), s("Inline"), {} },
                    { s("tile"), s("Tile"), {} } },
                  false,
                  s("needs KDE profile"),
                  false,
                  s("Not shown") },
            }
        );
        model.set_presets(
            {
                { s("classic"),
                  s("Classic"),
                  s("Original look"),
                  { { s("frame"), s("classic") },
                    { s("speed"), s("shown") } } },
                { s("felt"),
                  s("Felt"),
                  s("Green-and-gold kit"),
                  { { s("frame"), s("thin") }, { s("speed"), s("shown") } } },
            }
        );
        model.load(saved);
        editor = std::make_unique<appearance_editor>(&model);
        editor->resize(1300, 800);
        editor->show();
    }

    [[nodiscard]] QPushButton* notice_button(const QString& text) const {
        for (QPushButton* button : editor->findChildren<QPushButton*>())
            if (button->text() == text && button->isVisible())
                return button;
        return nullptr;
    }

    [[nodiscard]] bool notice_contains(const QString& text) const {
        return std::ranges::any_of(
            editor->notices(),
            [&](const QString& notice) { return notice.contains(text); }
        );
    }
};
} // namespace

void shared_ui_tests::editor_lists_only_declared_families() {
    editor_host host;
    QCOMPARE(host.editor->family_buttons().size(), 3);
    QCOMPARE(host.editor->preset_buttons().size(), 2);
    QCOMPARE(host.editor->selected_family(), s("frame"));
    // Preset default first, then each option.
    QCOMPARE(host.editor->option_buttons().size(), 3);
    QVERIFY(host.editor->preset_buttons()[1]->isChecked());
    for (QAbstractButton* card : host.editor->preset_buttons()) {
        QAccessibleInterface* face
            = QAccessible::queryAccessibleInterface(card);
        QCOMPARE(face->role(), QAccessible::RadioButton);
        // Cards keep their full text rather than eliding it.
        QVERIFY2(
            card->width() >= card->sizeHint().width(),
            qPrintable(QStringLiteral("%1 < %2")
                           .arg(card->width())
                           .arg(card->sizeHint().width()))
        );
    }
    host.editor->set_presentation(
        shared_ui::qt::material::felt,
        shared_ui::qt::platform_profile::desktop_qt
    );
    QCoreApplication::processEvents();
    for (QAbstractButton* card : host.editor->preset_buttons())
        QVERIFY2(
            card->width() >= card->sizeHint().width(),
            qPrintable(QStringLiteral("felt %1 < %2")
                           .arg(card->width())
                           .arg(card->sizeHint().width()))
        );
    QVERIFY(host.editor->family_buttons()[1]->accessibleName().contains(
        s("OVERRIDE")
    ));
    QVERIFY(host.editor->family_buttons()[1]->accessibleName().contains(
        s("Not shown now")
    ));
}

void shared_ui_tests::editor_cards_edit_overrides() {
    editor_host host;
    QTest::mouseClick(host.editor->option_buttons()[1], Qt::LeftButton);
    QVERIFY(host.model.is_override(s("frame")));
    QCOMPARE(host.model.effective(s("frame")), s("classic"));
    QVERIFY(host.model.dirty());
    // Cards survive the edit, so keyboard focus is not lost.
    QCOMPARE(host.editor->option_buttons().size(), 3);
    QVERIFY(host.editor->option_buttons()[1]->isChecked());
    QTest::mouseClick(host.editor->option_buttons()[0], Qt::LeftButton);
    QVERIFY(!host.model.is_override(s("frame")));
    QCOMPARE(host.editor->status_text(), s("Matches the saved appearance."));

    host.editor->select_family(s("clock"));
    for (QAbstractButton* card : host.editor->option_buttons())
        QVERIFY(!card->isEnabled());
}

void shared_ui_tests::editor_preset_change_offers_undo() {
    QTest::failOnWarning(QRegularExpression(QStringLiteral("QString::arg:.*")));
    editor_host host;
    QTest::mouseClick(host.editor->preset_buttons()[0], Qt::LeftButton);
    QCOMPARE(host.model.preset(), s("classic"));
    QVERIFY(
        host.notice_contains(s("1 override cleared: Pickup interval text"))
    );
    QPushButton* undo = host.notice_button(s("Undo"));
    QVERIFY(undo);
    QTest::mouseClick(undo, Qt::LeftButton);
    QCOMPARE(host.model.preset(), s("felt"));
    QVERIFY(host.model.is_override(s("speed")));
}

void shared_ui_tests::editor_save_reports_outcome() {
    editor_host host;
    QSignalSpy saves(host.editor.get(), &appearance_editor::save_requested);
    QAbstractButton* save = host.editor->command(editor_command::save);
    QVERIFY(!save->isEnabled());
    host.model.set_override(s("frame"), s("classic"));
    QVERIFY(save->isEnabled());
    QTest::mouseClick(save, Qt::LeftButton);
    QCOMPARE(saves.count(), 1);
    QCOMPARE(
        saves.at(0).at(1).value<appearance_state>().overrides.value(s("frame")),
        s("classic")
    );

    host.editor->report_save_failed(
        saves.at(0).at(0).toULongLong(), s("The settings file is read-only."),
        s("AccessError")
    );
    QVERIFY(host.notice_contains(s("Appearance was not saved")));
    QVERIFY(host.model.dirty());
    QPushButton* retry = host.notice_button(s("Retry"));
    QVERIFY(retry);
    QTest::mouseClick(retry, Qt::LeftButton);
    QCOMPARE(saves.count(), 2);
    host.editor->report_saved(saves.constLast().at(0).toULongLong());
    QVERIFY(!host.model.dirty());
    QCOMPARE(host.editor->status_text(), s("Saved and applied."));
    QVERIFY(!host.notice_contains(s("Appearance was not saved")));
}

void shared_ui_tests::editor_trial_is_revertible() {
    editor_host host;
    QSignalSpy trials(host.editor.get(), &appearance_editor::trial_requested);
    QSignalSpy reverted(host.editor.get(), &appearance_editor::trial_reverted);
    host.editor->set_trial(
        { true, s("Try on table"), {}, s("Gameplay keeps running.") }
    );
    QAbstractButton* trial = host.editor->command(editor_command::trial);
    QVERIFY(trial->isVisible() && trial->isEnabled());
    QCOMPARE(trial->text(), s("Try on table"));
    QTest::mouseClick(trial, Qt::LeftButton);
    QVERIFY(host.editor->trial_active());
    QCOMPARE(trials.count(), 1);
    QVERIFY(
        host.notice_contains(s("Trying Felt with Hidden pickup interval text"))
    );
    // Edits during the trial reach the host live.
    host.model.set_override(s("frame"), s("classic"));
    QCOMPARE(trials.count(), 2);
    QTest::keyClick(host.editor.get(), Qt::Key_Escape);
    QVERIFY(!host.editor->trial_active());
    QCOMPARE(reverted.count(), 1);
    // The edits stay in the window.
    QVERIFY(host.model.is_override(s("frame")));

    host.editor->set_trial(
        { true, s("Try on table"), s("A drill is being scored."), {} }
    );
    QVERIFY(!trial->isEnabled());
    QCOMPARE(trial->toolTip(), s("A drill is being scored."));
    QVERIFY(host.notice_contains(s("A drill is being scored.")));
}

void shared_ui_tests::editor_dialog_commits_and_closes() {
    editor_host host;
    host.editor->set_commit_style(commit_style::dialog);
    QVERIFY(host.editor->command(editor_command::save)->isHidden());
    QVERIFY(!host.editor->command(editor_command::ok)->isHidden());
    QSignalSpy saves(host.editor.get(), &appearance_editor::save_requested);
    QSignalSpy finished(host.editor.get(), &appearance_editor::finished);
    host.model.set_override(s("frame"), s("classic"));
    host.editor->set_trial({ false, {}, s("Two streams are recording."), {} });
    QVERIFY(!host.editor->command(editor_command::apply)->isEnabled());
    QTest::mouseClick(host.editor->command(editor_command::ok), Qt::LeftButton);
    QCOMPARE(saves.count(), 1);
    QCOMPARE(finished.count(), 0);
    host.editor->report_saved(saves.constLast().at(0).toULongLong());
    QCOMPARE(finished.count(), 1);
    QCOMPARE(finished.at(0).at(0).toBool(), true);

    host.model.set_override(s("frame"), s("thin"));
    QTest::mouseClick(
        host.editor->command(editor_command::cancel), Qt::LeftButton
    );
    QCOMPARE(finished.count(), 2);
    QCOMPARE(finished.at(1).at(0).toBool(), false);
    QVERIFY(!host.model.dirty());
}

void shared_ui_tests::editor_phone_opens_details() {
    editor_host host;
    host.editor->set_presentation(
        shared_ui::qt::material::felt, shared_ui::qt::platform_profile::android
    );
    host.editor->resize(360, 800);
    QVERIFY(!host.editor->showing_detail());
    QVERIFY(host.editor->family_buttons()[0]->isVisible());
    QVERIFY(!host.editor->option_buttons()[0]->isVisible());
    QVERIFY(host.editor->command(editor_command::trial)->isHidden());
    QCOMPARE(host.editor->command(editor_command::save)->text(), s("Apply"));
    QTest::mouseClick(host.editor->family_buttons()[1], Qt::LeftButton);
    QVERIFY(host.editor->showing_detail());
    QCOMPARE(host.editor->selected_family(), s("speed"));
    QVERIFY(host.editor->option_buttons()[0]->isVisible());
    QVERIFY(!host.editor->family_buttons()[0]->isVisible());
    QVERIFY(host.editor->command(editor_command::save)->minimumHeight() >= 48);
    QTest::keyClick(host.editor.get(), Qt::Key_Escape);
    QVERIFY(!host.editor->showing_detail());
    // Leaving the phone profile restores the columns.
    host.editor->set_presentation(
        shared_ui::qt::material::felt,
        shared_ui::qt::platform_profile::desktop_qt
    );
    QVERIFY(host.editor->family_buttons()[0]->isVisible());
    QVERIFY(host.editor->option_buttons()[0]->isVisible());
}

void shared_ui_tests::editor_reports_obsolete_choices() {
    editor_host host({ s("felt"), { { s("frame"), s("glass") } } });
    QVERIFY(host.notice_contains(s("“glass”")));
    QVERIFY(host.notice_contains(s("Showing Thin outline instead")));
    QCOMPARE(host.model.state().overrides.value(s("frame")), s("glass"));
}
