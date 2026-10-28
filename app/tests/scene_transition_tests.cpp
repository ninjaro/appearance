#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/control_overlay.hpp"
#include "shared_ui/qt/scene_transition.hpp"
#include <QAction>
#include <QBoxLayout>
#include <QLineEdit>
#include <QPainter>
#include <QProxyStyle>
#include <QPushButton>
#include <QVariantAnimation>
#include <QtTest>
#include <limits>
#include <stdexcept>

using namespace shared_ui::qt;

namespace {
class motion_style final : public QProxyStyle {
public:
    explicit motion_style(QWidget& owner, int duration = 200)
        : QProxyStyle(QStringLiteral("Fusion"))
        , duration_(duration) {
        setParent(&owner);
        owner.setStyle(this);
    }

    int styleHint(
        StyleHint hint, const QStyleOption* option, const QWidget* widget,
        QStyleHintReturn* result
    ) const override {
        return hint == SH_Widget_Animation_Duration
            ? duration_
            : QProxyStyle::styleHint(hint, option, widget, result);
    }

private:
    int duration_;
};

class canvas final : public QWidget {
public:
    using QWidget::QWidget;

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.fillRect(rect(), Qt::magenta);
    }
};

QVariantAnimation& timeline(scene_transition& scene) {
    return *scene.findChild<QVariantAnimation*>();
}

QImage pixels(QWidget& widget) {
    QImage image(widget.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    widget.render(&image, QPoint(), QRegion(), QWidget::RenderFlags {});
    return image;
}

QList<scene_track>
tracks(QWidget& first, QWidget& second, QWidget& a, QWidget& b) {
    return { { &first,
               &a,
               { { 0, 0, 160, 160 }, { 0, 0, 160, 160 } },
               { { 0, 0, 160, 160 }, { 240, 0, 160, 160 } },
               0 },
             { &second,
               &b,
               { { 240, 0, 160, 160 }, { 240, 0, 160, 160 } },
               { { 240, 0, 160, 160 }, { 0, 0, 160, 160 } },
               0 } };
}
}

void shared_ui_tests::scene_transition_keeps_native_controls_and_layers() {
    QWidget root;
    root.resize(420, 220);
    new motion_style(root);
    QWidget a(&root), b(&root);
    canvas first(&a), second(&b);
    first.resize(160, 160);
    second.resize(160, 160);
    QPushButton command(QStringLiteral("Command"), &a);
    command.move(10, 10);
    command.raise();
    a.setGeometry(0, 0, 160, 160);
    b.setGeometry(240, 0, 160, 160);
    scene_transition scene(root);
    scene.set_animation_enabled(true);
    root.show();
    const auto paths = tracks(a, b, first, second);
    QList<item_scene_layer> layers;
    scene.reset(
        paths,
        [&](QPainter& p, qsizetype index, const QSize& size, qreal,
            item_scene_layer layer) {
            layers.append(layer);
            p.fillRect(
                QRect(QPoint(), size),
                layer == item_scene_layer::frame
                    ? QColor(Qt::black)
                    : (index == 0 ? QColor(Qt::red) : QColor(Qt::blue))
            );
        }
    );
    QCOMPARE(scene.progress(), 1.0);
    QVERIFY(scene.isHidden());
    QCOMPARE(pixels(first).pixelColor(80, 80), QColor(Qt::magenta));
    QSignalSpy completed(&scene, &scene_transition::finished);
    QSignalSpy clicks(&command, &QPushButton::clicked);
    scene.transition(paths, true);
    timeline(scene).pause();
    timeline(scene).setCurrentTime(100);
    QCOMPARE(scene.progress(), 0.5);
    QVERIFY(scene.moving_content());
    QVERIFY(scene.testAttribute(Qt::WA_TransparentForMouseEvents));
    QCOMPARE(scene.focusPolicy(), Qt::NoFocus);
    QCOMPARE(a.geometry(), QRect(0, 0, 160, 160));
    QCOMPARE(b.geometry(), QRect(240, 0, 160, 160));
    layers.clear();
    auto image = pixels(scene);
    QCOMPARE(
        layers,
        QList<item_scene_layer>(
            { item_scene_layer::frame, item_scene_layer::frame,
              item_scene_layer::content, item_scene_layer::content }
        )
    );
    QCOMPARE(image.pixelColor(200, 80), QColor(Qt::blue));
    QCOMPARE(pixels(first).pixelColor(80, 80).alpha(), 0);
    QCOMPARE(
        root.childAt(command.mapTo(&root, command.rect().center())), &command
    );
    QTest::mouseClick(&command, Qt::LeftButton);
    QCOMPARE(clicks.count(), 1);
    timeline(scene).setCurrentTime(200);
    QVERIFY(!scene.active());
    QVERIFY(scene.isHidden());
    QCOMPARE(completed.count(), 1);
    scene.complete();
    QCOMPARE(completed.count(), 1);
    QCOMPARE(pixels(first).pixelColor(80, 80), QColor(Qt::magenta));
}

void shared_ui_tests::scene_transition_retargets_and_finishes_once() {
    QWidget root;
    root.resize(500, 300);
    new motion_style(root);
    QWidget a(&root), b(&root);
    canvas first(&a), second(&b);
    root.show();
    scene_transition scene(root);
    scene.set_animation_enabled(true);
    auto paths = tracks(a, b, first, second);
    scene.reset(
        paths,
        [](QPainter&, qsizetype, const QSize&, qreal, item_scene_layer) { }
    );
    paths[0].rotation = 90;
    scene.transition(paths, true);
    timeline(scene).pause();
    timeline(scene).setCurrentTime(100);
    QCOMPARE(scene.sample(0).rotation, 45.0);
    const auto midway = scene.sample(0);
    paths[0].content.from = midway.content;
    paths[0].rotation = 0;
    scene.transition(paths, false);
    QCOMPARE(scene.progress(), 0.0);
    QCOMPARE(scene.sample(0).rotation, 45.0);
    QVERIFY(scene.moving_content());
    timeline(scene).pause();
    timeline(scene).setCurrentTime(180);
    const auto angle = scene.sample(0).rotation;
    new motion_style(root, 50);
    paths[0].rotation = 90;
    scene.transition(paths, true);
    QCOMPARE(timeline(scene).duration(), 50);
    QCOMPARE(scene.progress(), 0.0);
    QCOMPARE(scene.sample(0).rotation, angle);
    QVERIFY(scene.moving_content());
    QSignalSpy finished(&scene, &scene_transition::finished);
    scene.set_animation_enabled(false);
    QCOMPARE(scene.progress(), 1.0);
    QCOMPARE(scene.sample(0).rotation, 90.0);
    QCOMPARE(finished.count(), 1);
    scene.transition(paths, true);
    QCOMPARE(finished.count(), 2);
    QVERIFY(scene.isHidden());
    scene.set_animation_enabled(true);
    scene.transition(paths, true);
    root.hide();
    QCOMPARE(scene.progress(), 1.0);
    QCOMPARE(finished.count(), 3);
    root.show();
    scene.transition(paths, true);
    new motion_style(root, 0);
    QVERIFY(!scene.active());
    QCOMPARE(finished.count(), 4);
    new motion_style(root, 200);
    scene.transition(paths, true);
    timeline(scene).pause();
    timeline(scene).setCurrentTime(100);
    const auto stopped = scene.sample(0);
    QSignalSpy cancelled(&scene, &scene_transition::finished);
    scene.cancel();
    QVERIFY(!scene.active());
    QCOMPARE(scene.count(), qsizetype(2));
    QCOMPARE(scene.sample(0).rotation, stopped.rotation);
    QCOMPARE(cancelled.count(), 0);
    scene.transition(paths, true);
    QCOMPARE(scene.sample(0).rotation, stopped.rotation);
    scene.complete();
}

void shared_ui_tests::scene_transition_validates_and_survives_reentrancy() {
    QWidget root;
    root.resize(500, 300);
    new motion_style(root);
    QWidget a(&root), b(&root);
    auto* first = new canvas(&a);
    canvas second(&b);
    root.show();
    scene_transition scene(root);
    scene.set_animation_enabled(true);
    auto paths = tracks(a, b, *first, second);
    scene.reset(
        paths,
        [](QPainter&, qsizetype, const QSize&, qreal, item_scene_layer) { }
    );
    scene.transition(paths, true);
    timeline(scene).pause();
    timeline(scene).setCurrentTime(80);
    const auto progress = scene.progress();
    auto invalid = paths;
    invalid[0].frame.to.setWidth(std::numeric_limits<qreal>::quiet_NaN());
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, scene.transition(invalid, true)
    );
    QCOMPARE(scene.progress(), progress);
    QVERIFY(scene.moving_content());
    invalid = paths;
    invalid[0].canvas = &second;
    QVERIFY_THROWS_EXCEPTION(
        std::invalid_argument, scene.transition(invalid, true)
    );
    QCOMPARE(scene.progress(), progress);
    delete first;
    QVERIFY(!paths[0].canvas);
    (void)pixels(scene);
    scene.complete();
    scene.clear();
    QCOMPARE(scene.count(), qsizetype(0));
    auto* replacement = new canvas(&a);
    paths = tracks(a, b, *replacement, second);
    scene.reset(
        paths,
        [](QPainter&, qsizetype, const QSize&, qreal, item_scene_layer) { }
    );
    bool cancel = true;
    connect(&scene, &scene_transition::frame_changed, &root, [&] {
        if (cancel && scene.active()) {
            cancel = false;
            scene.clear();
        }
    });
    scene.transition(paths, true);
    QCOMPARE(scene.count(), qsizetype(0));
    QVERIFY(!scene.active());
    QCOMPARE(timeline(scene).state(), QAbstractAnimation::Stopped);
    auto* retiring = new scene_transition(root);
    retiring->set_animation_enabled(true);
    retiring->reset(
        paths,
        [](QPainter&, qsizetype, const QSize&, qreal, item_scene_layer) { }
    );
    QPointer<scene_transition> guard(retiring);
    connect(retiring, &scene_transition::frame_changed, &root, [&] {
        if (guard && guard->active())
            delete retiring;
    });
    retiring->transition(paths, true);
    QVERIFY(guard.isNull());
}

void shared_ui_tests::control_overlay_composes_without_replacing_content() {
    QWidget root;
    root.resize(500, 400);
    control_overlay overlay(&root);
    overlay.resize(root.size());
    QAction command(QStringLiteral("Details"), &root);
    action_group actions;
    actions.set_actions({ &command });
    QLineEdit editor(QStringLiteral("retained draft"));
    overlay.set_widgets(actions, editor);
    overlay.command_surface()->setObjectName(QStringLiteral("commands"));
    root.show();
    editor.show();
    overlay.arrange(Qt::Vertical, Qt::Horizontal, false, false);
    QCoreApplication::processEvents();
    const auto* first = overlay.layout()->itemAt(0);
    overlay.arrange(Qt::Vertical, Qt::Horizontal, false, false);
    QCOMPARE(overlay.layout()->itemAt(0), first);
    editor.setFocus();
    editor.selectAll();
    overlay.arrange(Qt::Horizontal, Qt::Vertical, true, true);
    QCoreApplication::processEvents();
    QCOMPARE(actions.orientation(), Qt::Vertical);
    QCOMPARE(editor.selectedText(), QStringLiteral("retained draft"));
    QCOMPARE(root.focusWidget(), &editor);
    QVERIFY(overlay.isAncestorOf(&editor));
    apply_presentation(
        overlay, { material::felt, platform_profile::desktop_qt, {} }
    );
    overlay.arrange(Qt::Vertical, Qt::Horizontal, true, true);
    QCoreApplication::processEvents();
    QCOMPARE(qobject_cast<QBoxLayout*>(overlay.layout())->stretch(0), 3);
    apply_presentation(
        overlay, { material::system, platform_profile::desktop_qt, {} }
    );
    QCoreApplication::processEvents();
    QCOMPARE(qobject_cast<QBoxLayout*>(overlay.layout())->stretch(0), 1);
    overlay.set_bottom_clearance(18);
    QCOMPARE(overlay.layout()->contentsMargins().bottom(), 18);
    overlay.setLayoutDirection(Qt::RightToLeft);
    QCOMPARE(editor.text(), QStringLiteral("retained draft"));
}
