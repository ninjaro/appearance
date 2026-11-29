#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/flow_layout.hpp"
#include "shared_ui/qt/story_controls.hpp"
#include "shared_ui/qt/touch_layouts.hpp"

#include <QDialog>
#include <QLabel>
#include <QPointer>
#include <QScrollBar>
#include <QScroller>
#include <QVBoxLayout>
#include <QtTest>

void shared_ui_tests::story_controls_receive_native_input() {
    shared_ui::qt::story_page page;
    auto* layout = new QVBoxLayout(&page);
    auto* button = new shared_ui::qt::story_button("Play", &page);
    button->setCheckable(true);
    button->set_primary(true);
    layout->addWidget(button);
    page.resize(240, 140);
    page.show();
    QSignalSpy clicks(button, &QAbstractButton::clicked);
    QTest::mouseClick(button, Qt::LeftButton);
    QCOMPARE(clicks.size(), 1);
    QVERIFY(button->isChecked());
    button->setFocus();
    QTest::keyClick(button, Qt::Key_Space);
    QCOMPARE(clicks.size(), 2);
    QVERIFY(!button->isChecked());
    QVERIFY(button->sizeHint().height() >= 48);
    button->setEnabled(false);
    QTest::mouseClick(button, Qt::LeftButton);
    QCOMPARE(clicks.size(), 2);
    QVERIFY(!page.grab().isNull());
}

void shared_ui_tests::story_page_keeps_dark_ink_in_touch_scroll() {
    auto* page = new shared_ui::qt::story_page;
    auto* label = new QLabel("Queen Chase", page);
    auto light_text = label->palette();
    light_text.setColor(QPalette::WindowText, Qt::white);
    label->setPalette(light_text);
    auto* layout = new QVBoxLayout(page);
    layout->addWidget(label);
    auto* row = new QWidget(page);
    auto* row_layout = new QVBoxLayout(row);
    auto* row_label = new QLabel("Your turn", row);
    row_label->setPalette(light_text);
    row_layout->addWidget(row_label);
    layout->addWidget(row);
    shared_ui::qt::touch_scroll scroll(page);
    scroll.resize(280, 140);
    scroll.show();

    QCOMPARE(label->palette().color(QPalette::WindowText), QColor("#2c2824"));
    QCOMPARE(
        row_label->palette().color(QPalette::WindowText), QColor("#2c2824")
    );

    QDialog dialog(page);
    QLabel dialog_label("Could not load", &dialog);
    dialog_label.setPalette(light_text);
    dialog.show();
    QCOMPARE(
        dialog_label.palette().color(QPalette::WindowText), QColor(Qt::white)
    );
}

void shared_ui_tests::horizontal_touch_scroll_keeps_items_reachable() {
    auto* strip = new QWidget;
    strip->setMinimumSize(640, 48);
    shared_ui::qt::touch_scroll scroll(strip, nullptr, Qt::Horizontal);
    scroll.resize(240, 64);
    scroll.show();
    QTRY_VERIFY(scroll.horizontalScrollBar()->maximum() > 0);
    QCOMPARE(scroll.verticalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
    QVERIFY(QScroller::grabbedGesture(scroll.viewport()) != Qt::GestureType(0));
    scroll.horizontalScrollBar()->setValue(
        scroll.horizontalScrollBar()->maximum()
    );
    QCOMPARE(
        strip->mapTo(scroll.viewport(), QPoint(strip->width(), 0)).x(),
        scroll.viewport()->width()
    );
}

void shared_ui_tests::choice_cards_keep_host_content() {
    shared_ui::qt::choice_card card;
    QPixmap supplied(40, 40);
    supplied.fill(Qt::red);
    card.set_picture(supplied);
    supplied.fill(Qt::blue);
    card.set_caption("World", "Host-owned selection");
    card.resize(160, 132);
    card.show();
    QSignalSpy clicks(&card, &QAbstractButton::clicked);
    QTest::mouseClick(&card, Qt::LeftButton);
    QCOMPARE(clicks.size(), 1);
    QVERIFY(card.isChecked());
    QCOMPARE(card.accessibleName(), QString("World"));
    QCOMPARE(card.accessibleDescription(), QString("Host-owned selection"));
    QCOMPARE(card.grab().toImage().pixelColor(80, 40), QColor(Qt::red));
    card.set_scene(true);
    card.setChecked(false);
    QVERIFY(!card.grab().isNull());
}

void shared_ui_tests::shared_flow_wraps_and_clears() {
    QWidget host;
    auto* flow = new shared_ui::qt::flow_layout(&host, 8, 8);
    QPointer<QWidget> first;
    for (int i = 0; i < 3; ++i) {
        auto* button = new shared_ui::qt::story_button("Action", &host);
        button->setFixedSize(80, 48);
        flow->addWidget(button);
        if (i == 0)
            first = button;
    }
    host.resize(180, 150);
    host.show();
    flow->setGeometry(host.rect());
    QCOMPARE(flow->count(), 3);
    QVERIFY(
        flow->itemAt(2)->geometry().top() > flow->itemAt(0)->geometry().top()
    );
    QVERIFY(flow->heightForWidth(180) > flow->heightForWidth(280));
    host.setLayoutDirection(Qt::RightToLeft);
    flow->setGeometry(host.rect());
    QVERIFY(
        flow->itemAt(0)->geometry().left() > flow->itemAt(1)->geometry().left()
    );
    flow->clear();
    QVERIFY(first.isNull());
    QCOMPARE(flow->count(), 0);
}
