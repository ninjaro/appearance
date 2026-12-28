#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/material.hpp"
#include "shared_ui/qt/readout_group.hpp"

#include <QAccessible>
#include <QAction>
#include <QLabel>
#include <QSignalSpy>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtTest>

using shared_ui::qt::material;
using shared_ui::qt::platform_profile;
using shared_ui::qt::readout_freshness;
using shared_ui::qt::readout_group;
using shared_ui::qt::readout_item;
using shared_ui::qt::readout_variant;

void shared_ui_tests::readout_updates_all_fields_without_replacing_cells() {
    QWidget host;
    auto* layout = new QVBoxLayout(&host);
    auto* group = new readout_group(&host);
    layout->addWidget(group);
    group->set_variant(readout_variant::list);
    group->set_presentation(material::slate, platform_profile::desktop_qt);
    group->set_density(shared_ui::qt::readout_density::detailed);
    group->set_text_selectable(true);
    QList<readout_item> items { { "Latency", "300", "ms", "Measured" },
                                { "Count", "10", {}, {} } };
    group->set_items(items);
    host.resize(400, 250);
    host.show();
    host.activateWindow();
    QCoreApplication::processEvents();
    const auto widgets = group->item_widgets();
    auto* value = qobject_cast<QLabel*>(widgets[0]);
    QVERIFY(value);
    value->setFocus();
    value->setSelection(0, 3);
    QSignalSpy changed(group, &readout_group::presentation_changed);
    group->set_items(items);
    QCOMPARE(changed.count(), 0);
    QCOMPARE(value->selectedText(), QStringLiteral("300"));
    const auto color = value->palette().color(QPalette::WindowText);
    items[0].tone = shared_ui::qt::readout_tone::warning;
    group->set_items(items);
    QCOMPARE(group->item_widgets(), widgets);
    QCOMPARE(value->selectedText(), QStringLiteral("300"));
    QVERIFY(value->hasFocus());
    QVERIFY(value->palette().color(QPalette::WindowText) != color);
    items[1].value = "11";
    group->set_items(items);
    QCOMPARE(value->selectedText(), QStringLiteral("300"));
    items[0].unit = "seconds";
    group->set_items(items);
    QCOMPARE(group->shown_value(0), QStringLiteral("300 seconds"));
    items[0].label = "Duration";
    items[0].detail = "Updated detail";
    items[0].freshness = readout_freshness::stale;
    group->set_items(items);
    QVERIFY(value->accessibleName().contains("Duration"));
    QCOMPARE(group->shown_detail(0), QStringLiteral("Updated detail"));
    items[0].available = false;
    group->set_items(items);
    QCOMPARE(group->item_widgets(), widgets);
    QVERIFY(!group->shown_value(0).contains("300"));
}

namespace {
QList<readout_item> session(const bool long_labels = false) {
    QList<readout_item> items;
    const auto add = [&](const char* brief, const char* full, const char* value,
                         const char* unit) {
        readout_item item;
        item.label = QString::fromLatin1(long_labels ? full : brief);
        item.value = QString::fromLatin1(value);
        item.unit = QString::fromLatin1(unit);
        items.append(item);
    };
    add("Verified", "Verified answers this session", "12", "");
    add("Errors", "Incorrect running-count answers", "1", "");
    add("Pickup", "Pickup interval between cards", "300", "ms");
    add("Elapsed", "Elapsed session time", "04:12", "");
    return items;
}

// Lays @p group out at @p width with the height it asks for. Hidden widgets
// get no resize events, so the group is shown first.
void lay_out(readout_group& group, const int width) {
    group.show();
    group.resize(width, group.heightForWidth(width));
}
} // namespace

void shared_ui_tests::materials_follow_profile() {
    using shared_ui::qt::materials_for;
    using shared_ui::qt::resolve_material;
    // Every host material exists on phones too: the touch kit draws Felt,
    // Slate and Graphite; profiles differ in variants, not materials.
    const QList<material> all { material::system,       material::felt,
                                material::slate,        material::graphite,
                                material::midnight,     material::parchment,
                                material::classic_red,  material::classic_green,
                                material::classic_blue, material::night };
    QCOMPARE(materials_for(platform_profile::android), all);
    QCOMPARE(materials_for(platform_profile::desktop_kde), all);
    QCOMPARE(
        resolve_material(material::slate, platform_profile::android),
        material::slate
    );
    QCOMPARE(
        resolve_material(material::graphite, platform_profile::desktop_qt),
        material::graphite
    );
    QCOMPARE(
        resolve_material(material::slate, platform_profile::desktop_qt),
        material::slate
    );
    // The story palette distinguishes the primary action from selection.
    for (const auto profile :
         { platform_profile::desktop_qt, platform_profile::desktop_kde,
           platform_profile::android }) {
        const auto paper = shared_ui::qt::tokens_for(
            material::parchment, profile, QPalette()
        );
        QCOMPARE(paper.primary, QColor(0x2f, 0x7d, 0x3a));
        QCOMPARE(paper.on_primary, QColor(Qt::white));
        QCOMPARE(paper.accent, QColor(0x80, 0x47, 0x26));
        const auto midnight = shared_ui::qt::tokens_for(
            material::midnight, profile, QPalette()
        );
        QCOMPARE(midnight.panel, QColor(0x20, 0x23, 0x35));
    }
}

void shared_ui_tests::contrast_matches_wcag() {
    using shared_ui::qt::contrast_ratio;
    QCOMPARE(qRound(contrast_ratio(Qt::black, Qt::white)), 21);
    QCOMPARE(
        contrast_ratio(QColor(0x80, 0x80, 0x80), QColor(0x80, 0x80, 0x80)), 1.0
    );
    // The figures the Appearance canvas quotes for Felt labels and values.
    const auto felt = shared_ui::qt::tokens_for(
        material::felt, platform_profile::desktop_qt, QPalette()
    );
    QCOMPARE(qRound(contrast_ratio(felt.muted, felt.panel) * 10), 77);
    QCOMPARE(qRound(contrast_ratio(felt.text, felt.panel) * 10), 130);
    const QColor half = shared_ui::qt::flatten(felt.line, felt.panel);
    QCOMPARE(half.alpha(), 255);
    QVERIFY(half != felt.panel);
}

void shared_ui_tests::system_tokens_follow_palette() {
    QPalette palette;
    palette.setColor(QPalette::Base, QColor(0x11, 0x22, 0x33));
    palette.setColor(QPalette::Window, QColor(0x20, 0x20, 0x20));
    palette.setColor(QPalette::WindowText, QColor(0xee, 0xee, 0xee));
    palette.setColor(QPalette::Highlight, QColor(0x12, 0x34, 0x56));
    const auto t = shared_ui::qt::tokens_for(
        material::system, platform_profile::desktop_kde, palette
    );
    QCOMPARE(t.surface, palette.color(QPalette::Base));
    QCOMPARE(t.panel, palette.color(QPalette::Window));
    QCOMPARE(t.text, palette.color(QPalette::WindowText));
    QCOMPARE(t.focus, palette.color(QPalette::Highlight));
    // A dark palette gets the light warning shades, which stay readable.
    QVERIFY(shared_ui::qt::contrast_ratio(t.negative, t.panel) >= 4.5);
    QVERIFY(shared_ui::qt::contrast_ratio(t.warning, t.panel) >= 4.5);
    QVERIFY(shared_ui::qt::contrast_ratio(t.muted, t.panel) >= 4.5);
}

void shared_ui_tests::readout_variants_follow_profile() {
    QVERIFY(!shared_ui::qt::readout_variant_available(
        readout_variant::list, platform_profile::android
    ));
    readout_group group;
    group.set_items(session());
    group.set_variant(readout_variant::list);
    group.set_presentation(material::slate, platform_profile::android);
    QCOMPARE(group.variant(), readout_variant::strip);
    QCOMPARE(group.presentation_material(), material::slate);
    // The saved request survives, so desktop gets it back.
    QCOMPARE(group.requested_variant(), readout_variant::list);
    group.set_presentation(material::slate, platform_profile::desktop_qt);
    QCOMPARE(group.variant(), readout_variant::list);
    QCOMPARE(group.presentation_material(), material::slate);
}

void shared_ui_tests::readout_items_are_named_and_focusable() {
    readout_group group;
    QList<readout_item> items = session();
    items[2].available = false;
    items[2].detail = QStringLiteral("Value not supplied by host");
    group.set_items(items);
    group.set_group_name(QStringLiteral("Session metrics"));
    const QList<QWidget*> cells = group.item_widgets();
    QCOMPARE(cells.size(), 4);
    for (QWidget* cell : cells)
        QVERIFY(cell->focusPolicy() & Qt::TabFocus);
    QCOMPARE(cells[0]->accessibleName(), QStringLiteral("Verified: 12"));
    QCOMPARE(
        cells[2]->accessibleName(),
        QStringLiteral("Pickup: unavailable, Value not supplied by host")
    );
    items[2] = session()[2];
    group.set_items(items);
    QCOMPARE(cells[2]->accessibleName(), QStringLiteral("Pickup: 300 ms"));

    QAccessibleInterface* face = QAccessible::queryAccessibleInterface(&group);
    QVERIFY(face);
    QCOMPARE(face->role(), QAccessible::Grouping);
    QCOMPARE(face->text(QAccessible::Name), QStringLiteral("Session metrics"));
    QAccessibleInterface* item
        = QAccessible::queryAccessibleInterface(cells[0]);
    QVERIFY(item);
    QCOMPARE(item->role(), QAccessible::StaticText);
    QVERIFY(item->state().focusable);
}

void shared_ui_tests::readout_hidden_labels_keep_names() {
    readout_group group;
    group.set_items(session());
    group.set_labels_visible(false);
    const QList<QWidget*> cells = group.item_widgets();
    QCOMPARE(cells[3]->accessibleName(), QStringLiteral("Elapsed: 04:12"));
    QCOMPARE(cells[3]->toolTip(), QStringLiteral("Elapsed"));
    QCOMPARE(group.elided_label_count(), 0);
}

void shared_ui_tests::readout_freshness_reaches_names() {
    readout_group group;
    group.set_items(session());
    group.set_freshness(readout_freshness::loading);
    QCOMPARE(
        group.item_widgets()[0]->accessibleName(),
        QStringLiteral("Verified: loading")
    );
    group.set_freshness(readout_freshness::stale, QStringLiteral("4 s"));
    QCOMPARE(
        group.item_widgets()[0]->accessibleName(),
        QStringLiteral("Verified: 12, stale")
    );
    QCOMPARE(group.accessibleDescription(), QStringLiteral("STALE · 4 s"));
    group.set_freshness(readout_freshness::live);
    QCOMPARE(
        group.item_widgets()[0]->accessibleName(),
        QStringLiteral("Verified: 12")
    );
    QVERIFY(group.accessibleDescription().isEmpty());
}

void shared_ui_tests::readout_strip_stays_inside_its_height() {
    readout_group group;
    group.set_presentation(material::slate, platform_profile::desktop_qt);
    group.set_items(session(true));
    for (const int width : { 2000, 760, 444, 300, 180 }) {
        lay_out(group, width);
        for (QWidget* cell : group.item_widgets())
            QVERIFY2(
                group.rect().contains(cell->geometry()),
                qPrintable(QStringLiteral("width %1").arg(width))
            );
    }
    lay_out(group, 2000);
    QCOMPARE(group.elided_label_count(), 0);
    for (QWidget* cell : group.item_widgets())
        QVERIFY(cell->toolTip().isEmpty());
    lay_out(group, 444);
    QVERIFY(group.elided_label_count() > 0);
    bool tooltip = false;
    for (QWidget* cell : group.item_widgets())
        tooltip
            = tooltip || cell->toolTip().startsWith(QStringLiteral("Verified"));
    QVERIFY(tooltip);
}

void shared_ui_tests::readout_tiles_fill_columns() {
    readout_group group;
    group.set_variant(readout_variant::tiles);
    group.set_items(session());
    lay_out(group, 724);
    const QList<QWidget*> cells = group.item_widgets();
    for (QWidget* cell : cells)
        QCOMPARE(cell->y(), cells[0]->y());
    lay_out(group, 320);
    QCOMPARE(cells[1]->y(), cells[0]->y());
    QVERIFY(cells[2]->y() > cells[0]->y());
    QCOMPARE(cells[0]->width(), cells[1]->width());
    for (QWidget* cell : cells)
        QVERIFY(group.rect().contains(cell->geometry()));
}

void shared_ui_tests::readout_mirrors_right_to_left() {
    readout_group group;
    group.set_items(session());
    lay_out(group, 900);
    const QList<QWidget*> cells = group.item_widgets();
    QVERIFY(cells[0]->x() < cells[3]->x());
    group.setLayoutDirection(Qt::RightToLeft);
    lay_out(group, 900);
    QVERIFY(cells[0]->x() > cells[3]->x());
    QVERIFY(cells[0]->geometry().right() <= group.width());
}

void shared_ui_tests::readout_empty_has_no_items() {
    readout_group group;
    group.set_items(session());
    group.set_items({});
    QVERIFY(group.item_widgets().isEmpty());
    QVERIFY(group.heightForWidth(400) > 0);
    QCOMPARE(group.elided_label_count(), 0);
}

void shared_ui_tests::readout_groups_are_independent() {
    readout_group felt;
    readout_group slate;
    felt.set_presentation(material::felt, platform_profile::desktop_qt);
    slate.set_presentation(material::slate, platform_profile::desktop_qt);
    felt.set_items(session());
    slate.set_items(session());
    QVERIFY(felt.tokens().panel != slate.tokens().panel);
    slate.set_variant(readout_variant::tiles);
    slate.set_labels_visible(false);
    QCOMPARE(felt.variant(), readout_variant::strip);
    QVERIFY(felt.labels_visible());
    QCOMPARE(felt.tokens().radius, 6);
}

void shared_ui_tests::readout_inspector_ages_values_alone() {
    // Two delivery paths of one stream age independently; the group itself
    // is live. A value with several lines wraps below its label.
    readout_group group;
    group.set_variant(readout_variant::list);
    group.set_density(shared_ui::qt::readout_density::detailed);
    group.set_title(QStringLiteral("GUI observations"));
    QCOMPARE(group.accessibleName(), QStringLiteral("GUI observations"));
    readout_item input;
    input.label = QStringLiteral("Input delivery");
    input.value = QStringLiteral("Recent — 1.2 s since GUI delivery\n24.0 fps");
    input.freshness = readout_freshness::live;
    readout_item result = input;
    result.label = QStringLiteral("Processed-result delivery");
    result.value = QStringLiteral("Stale — 3.4 s since GUI delivery\n8.1 fps");
    result.freshness = readout_freshness::stale;
    result.detail = QStringLiteral("Inactive — observations retained");
    readout_item missing;
    missing.label = QStringLiteral("Last reported summary");
    missing.available = false;
    missing.detail = QStringLiteral("No result details reported");
    group.set_items({ input, result, missing });
    lay_out(group, 260);
    const QList<QWidget*> cells = group.item_widgets();
    QCOMPARE(cells.size(), 3);
    QVERIFY(!cells[0]->accessibleName().endsWith(QStringLiteral("stale")));
    QVERIFY(cells[1]->accessibleName().endsWith(QStringLiteral(", stale")));
    QVERIFY(cells[2]->accessibleName().contains(QStringLiteral("unavailable")));
    QCOMPARE(group.shown_value(0), input.value);
    QCOMPARE(group.shown_detail(1), result.detail);
    QCOMPARE(group.shown_value(2), QString(QChar(0x2014)));
    QCOMPARE(group.shown_detail(2), missing.detail);
    // Wrapped lines take height; the title takes its own row.
    readout_group single;
    single.set_variant(readout_variant::list);
    single.set_items({ missing });
    QVERIFY(group.heightForWidth(260) > 3 * single.heightForWidth(260));
    QCOMPARE(group.elided_label_count(), 0);

    // Selectable text: the value itself is the focusable item, plain text.
    group.set_text_selectable(true);
    const QList<QWidget*> texts = group.item_widgets();
    for (QWidget* widget : texts) {
        auto* label = qobject_cast<QLabel*>(widget);
        QVERIFY(label);
        QCOMPARE(label->textFormat(), Qt::PlainText);
        QVERIFY(
            label->textInteractionFlags().testFlag(Qt::TextSelectableByKeyboard)
        );
        QVERIFY(!label->accessibleName().isEmpty());
        QVERIFY(label->width() <= group.width());
    }
    QCOMPARE(texts[0]->accessibleName(), cells[0]->accessibleName());
    auto* first = qobject_cast<QLabel*>(texts[0]);
    first->setSelection(0, 6);
    QCOMPARE(first->selectedText(), QStringLiteral("Recent"));
    // Unchanged values keep a selection when the host refreshes.
    group.set_items({ input, result, missing });
    QCOMPARE(first->selectedText(), QStringLiteral("Recent"));
    readout_item markup = input;
    markup.value = QStringLiteral("<b>camera</b>");
    group.set_items({ markup });
    QCOMPARE(group.shown_value(0), QStringLiteral("<b>camera</b>"));
    QCOMPARE(
        qobject_cast<QLabel*>(group.item_widgets()[0])->text(),
        QStringLiteral("<b>camera</b>")
    );
    // Right to left mirrors the leading edge, not the text order.
    group.set_items({ input, result, missing });
    group.setLayoutDirection(Qt::RightToLeft);
    lay_out(group, 260);
    for (QWidget* widget : group.item_widgets())
        QVERIFY(widget->geometry().right() <= group.width());
    // Other variants keep painting their figures.
    group.set_variant(readout_variant::strip);
    QVERIFY(qobject_cast<QLabel*>(group.item_widgets()[0]) == nullptr);
    QVERIFY(group.item_widgets()[0]->focusPolicy() & Qt::TabFocus);
}

void shared_ui_tests::action_toolbar_preserves_metadata_and_mobile_policy() {
    using namespace shared_ui::qt;
    action_group group;
    QAction rotate(
        QStringLiteral("Rotate the long translated stream name"), &group
    );
    rotate.setObjectName(QStringLiteral("rotate"));
    rotate.setIconText(QStringLiteral("90\u00b0"));
    rotate.setToolTip(QStringLiteral("Rotate clockwise"));
    rotate.setWhatsThis(QStringLiteral("Changes presentation only"));
    group.set_variant(action_variant::compact);
    group.set_toolbar_style(true);
    group.set_actions({ &rotate });
    group.resize(100, 50);
    group.show();
    QCoreApplication::processEvents();
    auto* button = group.button_for(&rotate);
    QCOMPARE(button->text(), QStringLiteral("90\u00b0"));
    QCOMPARE(button->accessibleName(), rotate.text());
    QCOMPARE(button->accessibleDescription(), rotate.whatsThis());
    QCOMPARE(button->toolTip(), rotate.toolTip());
    QCOMPARE(button->focusPolicy(), Qt::StrongFocus);
    QVERIFY(button->autoRaise());
    QVERIFY(button->minimumHeight() >= 32);
    button->setFocus();
    rotate.setIconText(QStringLiteral("270\u00b0"));
    rotate.setWhatsThis(QStringLiteral("Updated help"));
    QCOMPARE(group.button_for(&rotate), button);
    QCOMPARE(button->text(), QStringLiteral("270\u00b0"));
    QCOMPARE(button->accessibleDescription(), rotate.whatsThis());
    QVERIFY(button->hasFocus());
    const auto ltr = button->geometry();
    group.setLayoutDirection(Qt::RightToLeft);
    QCoreApplication::processEvents();
    QCOMPARE(button->x(), group.width() - ltr.right() - 1);
    QCOMPARE(button->size(), ltr.size());
    rotate.setWhatsThis(QStringLiteral("<p>Updated <b>help</b></p>"));
    QCOMPARE(button->accessibleDescription(), QStringLiteral("Updated help"));
    group.set_overflow(action_overflow::host);
    group.set_presentation(material::system, platform_profile::android);
    QVERIFY(group.overflow_actions().isEmpty());
    QVERIFY(button->minimumHeight() >= 48);
    group.set_toolbar_style(false);
    QCOMPARE(button->focusPolicy(), Qt::TabFocus);
    QVERIFY(!button->autoRaise());
}
