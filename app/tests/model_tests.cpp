#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/appearance_model.hpp"

#include <QSignalSpy>
#include <QtTest>

using shared_ui::qt::appearance_model;
using shared_ui::qt::appearance_state;
using shared_ui::qt::platform_profile;

namespace {
// Three of Kcuckoounter's families and presets, as its Appearance canvas has
// them.
void declare(appearance_model& model) {
    model.set_families(
        {
            { QStringLiteral("frame"),
              QStringLiteral("Slot frame"),
              { { QStringLiteral("classic"), QStringLiteral("Classic"), {} },
                { QStringLiteral("thin"), QStringLiteral("Thin outline"), {} },
                { QStringLiteral("piping"),
                  QStringLiteral("Gold piping"),
                  {} } },
              true,
              {},
              true,
              QStringLiteral("On table") },
            { QStringLiteral("speed"),
              QStringLiteral("Pickup interval text"),
              { { QStringLiteral("shown"), QStringLiteral("Shown"), {} },
                { QStringLiteral("hidden"), QStringLiteral("Hidden"), {} } },
              true,
              {},
              true,
              QStringLiteral("On table") },
            { QStringLiteral("actions"),
              QStringLiteral("Slot actions"),
              { { QStringLiteral("buttons"), QStringLiteral("Buttons"), {} },
                { QStringLiteral("pills"), QStringLiteral("Pills"), {} } },
              true,
              {},
              false,
              QStringLiteral("On hover or focus") },
        }
    );
    model.set_presets(
        {
            { QStringLiteral("classic"),
              QStringLiteral("Classic"),
              {},
              { { QStringLiteral("frame"), QStringLiteral("classic") },
                { QStringLiteral("speed"), QStringLiteral("shown") },
                { QStringLiteral("actions"), QStringLiteral("buttons") } } },
            { QStringLiteral("felt"),
              QStringLiteral("Felt"),
              {},
              { { QStringLiteral("frame"), QStringLiteral("piping") },
                { QStringLiteral("speed"), QStringLiteral("shown") },
                { QStringLiteral("actions"), QStringLiteral("pills") } } },
        }
    );
}

appearance_state felt_with_hidden_speed() {
    return { QStringLiteral("felt"),
             { { QStringLiteral("speed"), QStringLiteral("hidden") } } };
}
} // namespace

void shared_ui_tests::appearance_overrides_follow_presets() {
    appearance_model model;
    declare(model);
    model.load(felt_with_hidden_speed());
    QCOMPARE(model.preset(), QStringLiteral("felt"));
    QCOMPARE(
        model.effective(QStringLiteral("frame")), QStringLiteral("piping")
    );
    QCOMPARE(
        model.effective(QStringLiteral("speed")), QStringLiteral("hidden")
    );
    QCOMPARE(
        model.preset_default(QStringLiteral("speed")), QStringLiteral("shown")
    );
    QVERIFY(model.is_override(QStringLiteral("speed")));
    QVERIFY(!model.is_override(QStringLiteral("frame")));
    QCOMPARE(model.override_count(), 1);
    QVERIFY(!model.dirty());

    QSignalSpy changed(&model, &appearance_model::changed);
    QVERIFY(
        model.set_override(QStringLiteral("frame"), QStringLiteral("thin"))
    );
    QVERIFY(model.dirty());
    QVERIFY(changed.count() > 0);
    QVERIFY(
        !model.set_override(QStringLiteral("frame"), QStringLiteral("glass"))
    );
    model.clear_override(QStringLiteral("speed"));
    QCOMPARE(model.effective(QStringLiteral("speed")), QStringLiteral("shown"));
    // Cancel returns to what was saved.
    model.revert();
    QCOMPARE(model.state(), felt_with_hidden_speed());
    QVERIFY(
        model.set_override(QStringLiteral("frame"), QStringLiteral("thin"))
    );
    model.mark_saved();
    QVERIFY(!model.dirty());
    QCOMPARE(
        model.saved().overrides.value(QStringLiteral("frame")),
        QStringLiteral("thin")
    );
    model.reset_overrides();
    QCOMPARE(model.override_count(), 0);
}

void shared_ui_tests::appearance_preset_change_is_undoable() {
    appearance_model model;
    declare(model);
    model.load(felt_with_hidden_speed());
    QVERIFY(!model.choose_preset(QStringLiteral("quiet")));
    QVERIFY(model.choose_preset(QStringLiteral("classic")));
    QCOMPARE(model.override_count(), 0);
    QCOMPARE(
        model.effective(QStringLiteral("frame")), QStringLiteral("classic")
    );
    const auto change = model.last_preset_change();
    QVERIFY(change.has_value());
    QCOMPARE(change->from, QStringLiteral("felt"));
    QCOMPARE(change->to, QStringLiteral("classic"));
    QCOMPARE(
        change->cleared, QStringList { QStringLiteral("Pickup interval text") }
    );
    QVERIFY(model.undo_preset());
    QCOMPARE(model.state(), felt_with_hidden_speed());
    QVERIFY(!model.undo_preset());
    // A later edit makes the preset change final.
    model.choose_preset(QStringLiteral("classic"));
    model.set_override(QStringLiteral("frame"), QStringLiteral("thin"));
    QVERIFY(!model.undo_preset());
}

void shared_ui_tests::appearance_obsolete_choice_is_kept() {
    appearance_model model;
    declare(model);
    model.load(
        { QStringLiteral("glass"),
          { { QStringLiteral("actions"), QStringLiteral("glass") } } }
    );
    // Unknown preset → first preset; unknown option → the preset's choice.
    QCOMPARE(model.preset(), QStringLiteral("classic"));
    QCOMPARE(
        model.effective(QStringLiteral("actions")), QStringLiteral("buttons")
    );
    const auto fallbacks = model.fallbacks();
    QCOMPARE(fallbacks.size(), 2);
    QVERIFY(fallbacks[0].family.isEmpty());
    QCOMPARE(fallbacks[0].saved, QStringLiteral("glass"));
    QCOMPARE(fallbacks[1].family, QStringLiteral("actions"));
    QCOMPARE(fallbacks[1].shown, QStringLiteral("buttons"));
    // Nothing is rewritten until the user picks another.
    QCOMPARE(
        model.state().overrides.value(QStringLiteral("actions")),
        QStringLiteral("glass")
    );
    QVERIFY(!model.dirty());
    model.set_override(QStringLiteral("actions"), QStringLiteral("pills"));
    QCOMPARE(model.fallbacks().size(), 1);
    model.load(
        { QStringLiteral("classic"),
          { { QStringLiteral("actions"), QString() } } }
    );
    QVERIFY(model.is_override(QStringLiteral("actions")));
    QCOMPARE(model.fallbacks().size(), 1);
    QCOMPARE(model.fallbacks().front().family, QStringLiteral("actions"));
    QVERIFY(model.fallbacks().front().saved.isEmpty());
    QVERIFY(model.state().overrides.contains(QStringLiteral("actions")));
    model.load({ QString(), {} });
    QCOMPARE(model.fallbacks().size(), 1);
    QVERIFY(model.fallbacks().front().family.isEmpty());
    QVERIFY(model.fallbacks().front().saved.isEmpty());
    QCOMPARE(model.fallbacks().front().shown, QStringLiteral("classic"));
    QVERIFY(!model.dirty());
}

void shared_ui_tests::appearance_keeps_foreign_entries() {
    appearance_model model;
    declare(model);
    // An entry another profile or version declares.
    model.load(
        { QStringLiteral("felt"),
          { { QStringLiteral("kde_clock"), QStringLiteral("dial") } } }
    );
    QCOMPARE(model.override_count(), 0);
    QVERIFY(!model.is_override(QStringLiteral("kde_clock")));
    QVERIFY(
        !model.set_override(QStringLiteral("kde_clock"), QStringLiteral("dial"))
    );
    model.choose_preset(QStringLiteral("classic"));
    model.reset_overrides();
    QCOMPARE(
        model.state().overrides.value(QStringLiteral("kde_clock")),
        QStringLiteral("dial")
    );
}

void shared_ui_tests::appearance_unavailable_family_is_read_only() {
    appearance_model model;
    declare(model);
    model.load(felt_with_hidden_speed());
    model.set_family_state(
        QStringLiteral("frame"), false, QStringLiteral("needs KDE profile"),
        false, QStringLiteral("Not shown now")
    );
    QVERIFY(
        !model.set_override(QStringLiteral("frame"), QStringLiteral("thin"))
    );
    QCOMPARE(
        model.effective(QStringLiteral("frame")), QStringLiteral("piping")
    );
    // Still listed: unavailable or hidden is not unsupported.
    QCOMPARE(model.families().size(), 3);
    QCOMPARE(
        model.family(QStringLiteral("frame"))->unavailable_reason,
        QStringLiteral("needs KDE profile")
    );
    QVERIFY(!model.family(QStringLiteral("actions"))->visible);
    QVERIFY(
        model.set_override(QStringLiteral("actions"), QStringLiteral("buttons"))
    );
}

void shared_ui_tests::appearance_storage_tolerates_bad_values() {
    const appearance_state state = felt_with_hidden_speed();
    QCOMPARE(
        shared_ui::qt::from_variant(shared_ui::qt::to_variant(state)), state
    );
    QVariantMap broken;
    broken.insert(QStringLiteral("preset"), 42);
    broken.insert(
        QStringLiteral("overrides"),
        QVariantMap { { QStringLiteral("frame"), QVariantList { 1, 2 } },
                      { QStringLiteral("speed"), QStringLiteral("hidden") } }
    );
    const appearance_state read = shared_ui::qt::from_variant(broken);
    QVERIFY(read.preset.isEmpty());
    QCOMPARE(read.overrides.size(), 1);
    QCOMPARE(
        read.overrides.value(QStringLiteral("speed")), QStringLiteral("hidden")
    );
    QCOMPARE(
        shared_ui::qt::from_variant(QStringLiteral("junk")), appearance_state {}
    );
}

void shared_ui_tests::appearance_scopes_are_separate() {
    const QStringList scopes {
        shared_ui::qt::preference_scope(platform_profile::desktop_qt),
        shared_ui::qt::preference_scope(platform_profile::desktop_kde),
        shared_ui::qt::preference_scope(platform_profile::android),
    };
    QCOMPARE(QSet<QString>(scopes.begin(), scopes.end()).size(), 3);
}
