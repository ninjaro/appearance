#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/touch_kit.hpp"
#include "shared_ui/qt/touch_layouts.hpp"
#include "shared_ui/qt/touch_play.hpp"

#include <QAccessible>
#include <QAction>
#include <QGuiApplication>
#include <QScrollBar>
#include <QScroller>
#include <QStyle>
#include <QStyleHints>
#include <QtTest>
#include <QBoxLayout>

using namespace shared_ui::qt;

namespace {
const QList<material> host_materials { material::felt, material::slate,
                                       material::graphite };

QWidget* scoped(QWidget& root, const material value) {
    apply_presentation(root, { value, platform_profile::android, {} });
    return &root;
}
} // namespace

void shared_ui_tests::touch_tokens_share_one_dark_kit() {
    for (const auto value : host_materials) {
        const auto t = touch_tokens_for(value, QApplication::palette());
        // Body text, secondary text and 11 px captions stay readable on
        // every surface they are drawn on.
        for (const auto& ground : { t.ground, t.surface }) {
            QVERIFY(contrast_ratio(t.text, ground) >= 7.0);
            QVERIFY(contrast_ratio(t.muted, ground) >= 4.5);
            QVERIFY(contrast_ratio(t.label, ground) >= 4.5);
        }
        QVERIFY(contrast_ratio(t.text, t.raised) >= 4.5);
        QVERIFY(contrast_ratio(t.on_accent, t.accent) >= 4.5);
        QVERIFY(contrast_ratio(t.on_status, t.positive) >= 4.5);
        QVERIFY(contrast_ratio(t.on_status, t.negative) >= 4.5);
        // The accent, focus and status colours are UI marks on the ground.
        QVERIFY(contrast_ratio(t.accent, t.ground) >= 3.0);
        QVERIFY(contrast_ratio(t.positive, t.surface) >= 3.0);
        QVERIFY(contrast_ratio(t.negative, t.surface) >= 3.0);
        QVERIFY(t.ground.lightnessF() < 0.2);
        // One type system for every phone host, loaded from Appearance.
        QCOMPARE(t.sans, QStringLiteral("Inter"));
        QCOMPARE(t.display, QStringLiteral("Space Grotesk"));
        QVERIFY(t.mono.startsWith(QStringLiteral("JetBrains Mono")));
    }
    // Hosts differ in ground and accent only.
    const auto felt = touch_tokens_for(material::felt, QApplication::palette());
    const auto slate
        = touch_tokens_for(material::slate, QApplication::palette());
    QVERIFY(felt.accent != slate.accent);
    QVERIFY(felt.ground != slate.ground);
    // The host's table colour tints the play area, never the chrome.
    material_context context;
    context.felt_surface = QColor(100, 20, 20);
    const auto tinted
        = touch_tokens_for(material::felt, QApplication::palette(), context);
    QCOMPARE(tinted.ground, felt.ground);
    QVERIFY(tinted.table != felt.table);
    QCOMPARE(tinted.table.alpha(), 255);
}

void shared_ui_tests::touch_window_paints_ground_under_bars() {
    const QPalette application_palette = QApplication::palette();
    const QString style = QApplication::style()->name();
    QWidget window;
    prepare_touch_window(window, material::graphite);
    const auto t = touch_tokens_for(material::graphite, window.palette());
    QVERIFY(window.autoFillBackground());
    QCOMPARE(window.palette().color(QPalette::Window), t.ground);
    // Native controls draw with Fusion from the kit's palette.
    QCOMPARE(QApplication::style()->name().toLower(), QStringLiteral("fusion"));
    QCOMPARE(QApplication::palette().color(QPalette::Base), t.surface);
    QCOMPARE(QApplication::palette().color(QPalette::Highlight), t.accent);
    QApplication::setStyle(style);
    QApplication::setPalette(application_palette);
    // The bar icon request (colour scheme) only takes effect on platforms
    // that support it; it is checked on Android, not offscreen.
    // The window's own scope is untouched: native dialogs keep System.
    QCOMPARE(presentation_for(window).value, material::system);
    QGuiApplication::styleHints()->unsetColorScheme();
}

void shared_ui_tests::touch_deck_card_reads_without_stray_separators() {
    QWidget root;
    auto* card = new touch_deck_card(scoped(root, material::felt));
    card->set_deck(
        QStringLiteral("1"), QStringLiteral("Hi-Lo"),
        QStringLiteral("1-deck shoe · ends when dealt"), {}, {}
    );
    QCOMPARE(card->accessibleName(), QStringLiteral("1 Hi-Lo"));
    QCOMPARE(
        card->accessibleDescription(),
        QStringLiteral("1-deck shoe · ends when dealt")
    );
    card->set_deck(
        QStringLiteral("2"), QStringLiteral("Zen"), QStringLiteral("endless"),
        { QStringLiteral("TRAINING") }, { QStringLiteral("SHOWS COUNT") }
    );
    QCOMPARE(
        card->accessibleDescription(),
        QStringLiteral("TRAINING, SHOWS COUNT, endless")
    );
    root.resize(360, 120);
    card->resize(340, card->heightForWidth(340));
    root.show();
    QVERIFY(!card->grab().isNull());
}

void shared_ui_tests::touch_controls_choose_switch_and_step() {
    QWidget root;
    scoped(root, material::slate);
    auto* choice = new touch_choice(
        { QStringLiteral("Lives"), QStringLiteral("Block") },
        touch_choice_style::segmented, &root
    );
    auto* toggle = new touch_switch(&root);
    auto* stepper = new touch_stepper(&root);
    stepper->set_range(1, 3);
    stepper->set_value(3);
    root.resize(400, 300);
    choice->setGeometry(0, 0, 300, choice->sizeHint().height());
    toggle->move(0, 60);
    stepper->move(0, 120);
    stepper->resize(stepper->sizeHint());
    root.show();
    QVERIFY(choice->sizeHint().height() >= 44);
    QSignalSpy chosen(choice, &touch_choice::current_changed);
    choice->setFocus();
    QTest::keyClick(choice, Qt::Key_Right);
    QCOMPARE(chosen.size(), 1);
    QCOMPARE(choice->current(), 1);
    QTest::keyClick(choice, Qt::Key_Right);
    QCOMPARE(chosen.size(), 1);
    choice->set_options(
        { QStringLiteral("Auto"), QStringLiteral("Hochformat"),
          QStringLiteral("Querformat") }
    );
    choice->set_stretch(true);
    // 320 logical pixels minus scrollbar, page and section margins.
    QVERIFY(choice->minimumSizeHint().width() <= 256);
    choice->resize(256, choice->height());
    QTest::mouseClick(choice, Qt::LeftButton, Qt::NoModifier, QPoint(220, 22));
    QCOMPARE(choice->current(), 2);
    QTest::mouseClick(choice, Qt::LeftButton, Qt::NoModifier, QPoint(24, 22));
    QCOMPARE(choice->current(), 0);
    QTest::mouseClick(toggle, Qt::LeftButton);
    QVERIFY(toggle->isChecked());
    // At the top of its range the stepper only offers "less".
    auto* more = stepper->findChild<touch_button*>("touch_stepper_more");
    auto* less = stepper->findChild<touch_button*>("touch_stepper_less");
    QVERIFY(more && less);
    QVERIFY(!more->isEnabled());
    QSignalSpy stepped(stepper, &touch_stepper::value_changed);
    QTest::mouseClick(less, Qt::LeftButton);
    QCOMPARE(stepper->value(), 2.0);
    QCOMPARE(stepped.size(), 1);
    QVERIFY(more->isEnabled());
    for (auto* widget : { static_cast<QWidget*>(choice),
                          static_cast<QWidget*>(toggle),
                          static_cast<QWidget*>(stepper) })
        QVERIFY(!widget->grab().isNull());
}

void shared_ui_tests::touch_nav_bar_reports_page_changes_once() {
    QWidget root;
    scoped(root, material::slate);
    auto* bar = new touch_nav_bar(&root);
    auto* monitor = bar->add_item(touch_icon::monitor, QStringLiteral("Monitor"));
    auto* streams = bar->add_item(touch_icon::grid, QStringLiteral("Streams"));
    auto* logs = bar->add_item(touch_icon::list, QStringLiteral("Logs"));
    root.resize(360, 80);
    bar->setGeometry(0, 0, 360, bar->sizeHint().height());
    root.show();
    QCOMPARE(bar->current(), 0);
    QVERIFY(monitor->isChecked());
    QCOMPARE(streams->accessibleName(), QStringLiteral("Streams"));
    QVERIFY(streams->height() >= 44);
    QSignalSpy changed(bar, &touch_nav_bar::current_changed);
    QTest::mouseClick(logs, Qt::LeftButton);
    QCOMPARE(changed.size(), 1);
    QCOMPARE(changed.takeFirst().at(0).toInt(), 2);
    QVERIFY(logs->isChecked() && !monitor->isChecked());
    // Tapping the current page keeps it and reports nothing.
    QTest::mouseClick(logs, Qt::LeftButton);
    QVERIFY(changed.isEmpty());
    QVERIFY(logs->isChecked());
    // The host follows its page stack without echoing a change.
    bar->set_current(1);
    QVERIFY(changed.isEmpty());
    QVERIFY(streams->isChecked() && !logs->isChecked());
    QVERIFY(!bar->grab().isNull());

    // On a phone on its side the bar becomes a rail: items stack from the
    // top in a narrow column and keep their state.
    bar->set_rail(true);
    QVERIFY(bar->is_rail());
    root.resize(400, 360);
    bar->setGeometry(0, 0, bar->sizeHint().width(), 360);
    QCoreApplication::processEvents();
    QVERIFY(bar->width() < 100);
    QCOMPARE(streams->x(), monitor->x());
    QVERIFY(streams->y() > monitor->y());
    QVERIFY(monitor->y() < 20);
    QVERIFY(streams->isChecked());
    bar->set_rail(false);
    QVERIFY(bar->sizeHint().width() > bar->sizeHint().height());
}

void shared_ui_tests::touch_text_scale_follows_reader_preference() {
    QWidget root;
    scoped(root, material::slate);
    auto* body = new touch_label(QStringLiteral("Body"), touch_type::body,
                                 touch_ink::text, &root);
    auto* title = new touch_label(QStringLiteral("Title"), touch_type::heading,
                                  touch_ink::text, &root);
    root.show();
    QCOMPARE(touch_text_scale(), 1.0);
    QCOMPARE(body->font().pixelSize(), 15);
    QCOMPARE(title->font().pixelSize(), 22);
    const int body_height = body->sizeHint().height();
    touch_tool_button tool(touch_icon::list, QStringLiteral("Logs"));
    QCOMPARE(tool.minimumSizeHint().height(), 60);
    set_touch_text_scale(1.3);
    // A wide label steps back toward its unscaled size, never below it.
    const QFont grown = touch_font(touch_tokens_for(root), 15);
    QCOMPARE(grown.pixelSize(), 20);
    QCOMPARE(fit_touch_font(grown, QStringLiteral("Next: deck"), 1, 15).pixelSize(), 15);
    QCOMPARE(fit_touch_font(grown, QStringLiteral("Go"), 400, 15).pixelSize(), 20);
    // Shown labels restyle at once; body text scales fully, large type
    // grows by what 18 px gains.
    QCOMPARE(body->font().pixelSize(), 20);
    QCOMPARE(title->font().pixelSize(), 27);
    QVERIFY(body->sizeHint().height() > body_height);
    // At double size the tool button's label line no longer fits 60 px.
    set_touch_text_scale(2.0);
    QVERIFY(tool.minimumSizeHint().height() > 60);
    set_touch_text_scale(5.0);
    QCOMPARE(touch_text_scale(), 2.0);
    set_touch_text_scale(1.0);
    QCOMPARE(body->font().pixelSize(), 15);

    // A phone application's native widgets take the kit face at the
    // platform's size, in the platform's unit, and follow the text scale.
    const QFont platform = QApplication::font();
    prepare_touch_application(material::slate);
    QCOMPARE(QApplication::font().family(), touch_tokens_for(root).sans);
    const qreal base = QApplication::font().pointSizeF();
    QCOMPARE(base, platform.pointSizeF());
    set_touch_text_scale(1.5);
    QCOMPARE(QApplication::font().pointSizeF(), base * 1.5);
    set_touch_text_scale(1.0);
    QCOMPARE(QApplication::font().pointSizeF(), base);
}

void shared_ui_tests::touch_note_keeps_its_parent_contrast() {
    QWidget parent;
    parent.setPalette(
        touch_palette(touch_tokens_for(material::graphite, parent.palette()))
    );
    touch_label note(
        "Moves and captures", touch_type::note, touch_ink::muted, &parent
    );
    for (int pass = 0; pass < 3; ++pass) {
        note.set_type(touch_type::note, touch_ink::muted);
        QCOMPARE(
            note.palette().color(QPalette::WindowText),
            touch_tokens_for(parent).muted
        );
    }
    auto light = parent.palette();
    light.setColor(QPalette::Window, Qt::white);
    light.setColor(QPalette::WindowText, Qt::black);
    parent.setPalette(light);
    parent.show();
    QTRY_COMPARE(
        note.palette().color(QPalette::WindowText),
        touch_tokens_for(parent).muted
    );
}

void shared_ui_tests::horizontal_touch_scroll_keeps_items_reachable() {
    auto* strip = new QWidget;
    strip->setMinimumSize(640, 48);
    touch_scroll scroll(strip, nullptr, Qt::Horizontal);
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

void shared_ui_tests::touch_targets_drag_without_selecting() {
    for (const bool compact : { false, true }) {
        touch_target_strip strip;
        strip.set_compact(compact);
        strip.resize(240, strip.height());
        QList<touch_target> targets;
        for (int i = 0; i < 8; ++i) {
            touch_target target;
            target.index = QString::number(i + 1);
            target.title = target.index;
            target.value = QStringLiteral("12");
            targets.append(target);
        }
        targets.front().state = touch_target_state::current;
        strip.set_targets(targets);
        strip.show();
        QVERIFY(QTest::qWaitForWindowExposed(&strip));
        QSignalSpy activated(&strip, &touch_target_strip::activated);
        const QPoint left(20, 20);
        const QPoint right(220, 20);
        for (int i = 0; i < 7; ++i) {
            QTest::mousePress(&strip, Qt::LeftButton, {}, right);
            QTest::mouseMove(&strip, left);
            QTest::mouseRelease(&strip, Qt::LeftButton, {}, left);
        }
        QVERIFY(activated.isEmpty());
        QTest::mouseClick(&strip, Qt::LeftButton, {}, right);
        QCOMPARE(activated.size(), 1);
        QCOMPARE(activated.takeFirst().front().toInt(), 7);
        targets.back().state = touch_target_state::done;
        QTest::mousePress(&strip, Qt::LeftButton, {}, left);
        strip.set_targets(targets);
        QTest::mouseRelease(&strip, Qt::LeftButton, {}, left);
        QVERIFY(activated.isEmpty());
        QTest::mouseClick(&strip, Qt::LeftButton, {}, left);
        QCOMPARE(activated.size(), 1);
        QCOMPARE(activated.takeFirst().front().toInt(), 0);
        QTest::mouseClick(&strip, Qt::RightButton, {}, left);
        targets.front().state = touch_target_state::done;
        strip.set_targets(targets);
        QTest::mouseClick(&strip, Qt::LeftButton, {}, left);
        QVERIFY(activated.isEmpty());
    }
}

void shared_ui_tests::touch_entry_keeps_the_sign_visible() {
    touch_entry entry;
    entry.resize(288, entry.height());
    entry.show();
    QVERIFY(QTest::qWaitForWindowExposed(&entry));
    const auto value = QStringLiteral("9223372036854775807");
    entry.set_entry("Count", "Enter", value);
    const auto positive = entry.grab().toImage();
    entry.set_entry("Count", "Enter", QStringLiteral("−") + value);
    QCOMPARE(entry.accessibleDescription(), QStringLiteral("−") + value);
    QVERIFY(entry.grab().toImage() != positive);
}

void shared_ui_tests::touch_empty_state_offers_one_command() {
    QWidget root;
    scoped(root, material::slate);
    auto* empty = new touch_empty_state(&root);
    // Without a command the state is only text.
    empty->set_message(
        touch_icon::monitor, QStringLiteral("No streams yet"),
        QStringLiteral("Add a stream to watch it here.")
    );
    root.resize(360, 640);
    empty->setGeometry(root.rect());
    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    QVERIFY(empty->action()->isHidden());
    QCOMPARE(empty->accessibleName(), QStringLiteral("No streams yet"));
    QCOMPARE(
        empty->accessibleDescription(),
        QStringLiteral("Add a stream to watch it here.")
    );
    empty->set_message(
        touch_icon::monitor, QStringLiteral("No streams yet"), {},
        QStringLiteral("Add a stream")
    );
    QVERIFY(!empty->action()->isHidden());
    QCOMPARE(empty->action()->style(), touch_button_style::primary);
    QVERIFY(empty->action()->height() >= 44);
    // The heading sits above the command, both centred in the page.
    const auto action = empty->action()->geometry();
    QVERIFY(qAbs(action.center().x() - root.width() / 2) <= 1);
    QVERIFY(action.top() > root.height() / 3);
    QVERIFY(action.bottom() < root.height());
    QSignalSpy requested(empty, &touch_empty_state::action_requested);
    QTest::mouseClick(empty->action(), Qt::LeftButton);
    QCOMPARE(requested.size(), 1);
    QVERIFY(!empty->grab().isNull());
}

void shared_ui_tests::touch_confirm_sheet_keeps_or_runs_once() {
    QWidget host;
    host.resize(360, 640);
    QAction restart(QStringLiteral("&Restart"));
    restart.setObjectName(QStringLiteral("restart_confirm"));
    int runs = 0;
    bool closed_first = false;
    QObject::connect(&restart, &QAction::triggered, &restart, [&] {
        ++runs;
        closed_first = !host.findChild<touch_sheet*>()->is_open();
    });
    auto* sheet = make_touch_confirm_sheet(
        host, QStringLiteral("Restart Pawn Battle?"),
        QStringLiteral("The moves of this game are lost."),
        QStringLiteral("Keep playing"), &restart, touch_button_style::alert
    );
    int dismissals = 0;
    QObject::connect(sheet, &touch_sheet::dismissed, sheet, [&] {
        ++dismissals;
    });
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    auto* confirm = sheet->findChild<touch_button*>("restart_confirm");
    QVERIFY(confirm);
    QCOMPARE(confirm->text(), QStringLiteral("Restart"));
    const auto buttons = sheet->findChildren<touch_button*>();
    QCOMPARE(buttons.size(), 2);
    auto* keep = buttons.at(0) == confirm ? buttons.at(1) : buttons.at(0);
    sheet->open();
    QCOMPARE(keep->height(), confirm->height());
    sheet->close_sheet();

    // Keep declines like Back or the scrim: the sheet closes, nothing runs.
    sheet->open();
    keep->click();
    QVERIFY(!sheet->is_open());
    QCOMPARE(dismissals, 1);
    QCOMPARE(runs, 0);

    sheet->open();
    confirm->click();
    QCOMPARE(runs, 1);
    QVERIFY(closed_first);
    QCOMPARE(dismissals, 1);

    // The button follows its command.
    restart.setText(QStringLiteral("Start again"));
    QCOMPARE(confirm->text(), QStringLiteral("Start again"));
}

void shared_ui_tests::touch_setting_row_keeps_its_height_in_a_tall_page() {
    // A settings page: a card of one row above the column's stretch, in a
    // scroll area taller than the content. The card must keep the row's
    // height, not share the free space with the stretch.
    QWidget surface;
    surface.resize(411, 800);
    QVBoxLayout outer(&surface);
    outer.setContentsMargins(0, 0, 0, 0);
    auto* content = new QWidget;
    auto* column = new QVBoxLayout(content);
    column->setContentsMargins(24, 24, 24, 32);
    auto* card = new QWidget;
    auto* rows = new QVBoxLayout(card);
    rows->setContentsMargins(16, 6, 16, 6);
    auto* row = new touch_setting_row(
        QStringLiteral("Record finished games"), new touch_switch
    );
    row->set_note(
        QStringLiteral("Appends each finished game to a local playtest log")
    );
    rows->addWidget(row);
    column->addWidget(card);
    column->addStretch();
    outer.addWidget(new touch_scroll(content));
    apply_presentation(
        surface, { material::graphite, platform_profile::android, {} }
    );
    surface.show();
    QVERIFY(QTest::qWaitForWindowExposed(&surface));
    QTRY_COMPARE(row->height(), row->heightForWidth(row->width()));
    QVERIFY(card->height() < 200);
}

void shared_ui_tests::touch_action_sheet_runs_actions_after_closing() {
    QWidget host;
    host.resize(360, 640);
    QAction save(QStringLiteral("&Save game"));
    save.setToolTip(QStringLiteral("Keep this position for later"));
    QAction load(QStringLiteral("Load saved game"));
    load.setEnabled(false);
    auto* sheet = make_touch_action_sheet(
        host, QStringLiteral("Game"),
        { { &save, touch_icon::save }, { &load, touch_icon::folder } }
    );
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    const auto rows = sheet->findChildren<touch_list_row*>();
    QCOMPARE(rows.size(), 2);
    QCOMPARE(rows.at(0)->text(), QStringLiteral("Save game"));
    QVERIFY(!rows.at(1)->isEnabled());
    // The row follows its action.
    load.setEnabled(true);
    load.setText(QStringLiteral("Load"));
    QVERIFY(rows.at(1)->isEnabled());
    QCOMPARE(rows.at(1)->text(), QStringLiteral("Load"));

    bool closed_first = false;
    QObject::connect(&save, &QAction::triggered, &save, [&] {
        closed_first = !sheet->is_open();
    });
    sheet->open();
    QVERIFY(sheet->is_open());
    rows.at(0)->click();
    QVERIFY(closed_first);
    QVERIFY(!sheet->is_open());
    // A tap on the scrim dismisses the sheet without a command.
    sheet->open();
    emit sheet->dismissed();
    QVERIFY(!sheet->is_open());
    // Back closes the open sheet before the host page sees the key.
    struct back_counter final : QObject {
        int seen = 0;
        bool eventFilter(QObject*, QEvent* event) override {
            if (event->type() == QEvent::KeyPress
                && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Back)
                ++seen;
            return false;
        }
    } host_keys;
    host.installEventFilter(&host_keys);
    auto* opener = new touch_button(
        QStringLiteral("Game"), touch_button_style::icon, &host
    );
    opener->show();
    host.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&host));
    opener->setFocus(Qt::MouseFocusReason);
    sheet->open();
    QTest::keyClick(sheet, Qt::Key_Back);
    QVERIFY(!sheet->is_open());
    QCOMPARE(host_keys.seen, 0);
    // The focus goes back to the opener, not on to a neighbour as if by Tab.
    QCOMPARE(QApplication::focusWidget(), opener);
    QVERIFY(!touch_keyboard_focus(*opener));
}

