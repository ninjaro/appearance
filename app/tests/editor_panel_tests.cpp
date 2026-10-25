#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/editor_panel.hpp"
#include "shared_ui/qt/presentation.hpp"

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QtTest>

using namespace shared_ui::qt;

void shared_ui_tests::editor_panel_retains_draft_through_promotion() {
    QWidget owner;
    owner.resize(800, 600);
    owner.show();
    auto* panel = new editor_panel(&owner);
    panel->set_heading(QStringLiteral("Edit settings"));
    panel->setWindowTitle(QStringLiteral("Settings"));
    QPointer<QLineEdit> draft = new QLineEdit;
    draft->setText(QStringLiteral("Uncommitted draft"));
    panel->set_content(draft);
    apply_presentation(
        *panel, { material::felt, platform_profile::desktop_qt, {} },
        presentation_surface::paper
    );
    panel->place_in(owner.rect());
    QVERIFY(!panel->detached_window());
    panel->setLayoutDirection(Qt::RightToLeft);
    panel->place_in(owner.rect(), Qt::AlignLeft);
    QCOMPARE(panel->geometry().right(), owner.rect().right());
    draft->setFocus();
    QTRY_VERIFY(draft->hasFocus());
    panel->place_in(QRect(0, 0, 10, 10));
    QPointer<QDialog> window = panel->detached_window();
    QVERIFY(window);
    QCOMPARE(window->windowTitle(), QStringLiteral("Settings"));
    QCOMPARE(panel->content(), draft.data());
    QCOMPARE(draft->text(), QStringLiteral("Uncommitted draft"));
    QTRY_VERIFY(draft->hasFocus());
    panel->place_in(owner.rect());
    QCOMPARE(panel->detached_window(), window.data());
    panel->dismiss();
    QCOMPARE(draft->text(), QStringLiteral("Uncommitted draft"));
    delete panel;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(window.isNull());
    QVERIFY(draft.isNull());
}

void shared_ui_tests::editor_panel_requests_leave_decisions_to_host() {
    QPointer<editor_panel> panel = new editor_panel;
    QPointer<QLineEdit> draft = new QLineEdit;
    draft->setText(QStringLiteral("Draft"));
    panel->set_content(draft);
    panel->set_heading(QStringLiteral("Translated settings"));
    panel->resize(500, 180);
    panel->show();
    QCoreApplication::processEvents();
    QSignalSpy accepted(panel, &editor_panel::accept_requested);
    QSignalSpy canceled(panel, &editor_panel::cancel_requested);
    QTest::mouseClick(
        panel->buttons()->button(QDialogButtonBox::Ok), Qt::LeftButton
    );
    QCOMPARE(accepted.count(), 1);
    QCOMPARE(draft->text(), QStringLiteral("Draft"));
    QVERIFY(panel->isVisible());
    draft->setFocus();
    QTRY_VERIFY(draft->hasFocus());
    QTest::keyClick(draft, Qt::Key_Tab);
    QVERIFY(panel->buttons()->isAncestorOf(QApplication::focusWidget()));
    draft->setFocus();
    QTest::keyClick(draft, Qt::Key_Escape);
    QCOMPARE(canceled.count(), 1);
    panel->set_header_style(editor_header::closable);
    QTest::mouseClick(panel->close_button(), Qt::LeftButton);
    QCOMPARE(canceled.count(), 2);
    QCOMPARE(draft->text(), QStringLiteral("Draft"));
    panel->place_in(QRect(0, 0, 1, 1));
    auto* window = panel->detached_window();
    QVERIFY(window);
    window->reject();
    QCOMPARE(canceled.count(), 3);
    QCOMPARE(draft->text(), QStringLiteral("Draft"));
    delete window;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(panel.isNull());
    QVERIFY(draft.isNull());
}

void shared_ui_tests::editor_panel_handles_retirement_during_promotion() {
    QPointer<editor_panel> panel = new editor_panel;
    panel->set_content(new QLineEdit);
    QPointer<QDialog> window;
    QObject::connect(panel, &editor_panel::detached, [&](QDialog* detached) {
        window = detached;
        delete panel;
    });
    panel->place_in(QRect(0, 0, 1, 1));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(panel.isNull());
    QVERIFY(window.isNull());
}
