#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/flow_layout.hpp"

#include <QPointer>
#include <QPushButton>
#include <QtTest>

void shared_ui_tests::shared_flow_wraps_and_clears() {
    QWidget host;
    auto* flow = new shared_ui::qt::flow_layout(&host, 8, 8);
    QPointer<QWidget> first;
    for (int i = 0; i < 3; ++i) {
        auto* button = new QPushButton("Action", &host);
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
