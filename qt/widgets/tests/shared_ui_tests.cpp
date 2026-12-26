#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/fonts.hpp"
#include "shared_ui/qt/icons.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QApplication>
#include <QtTest>

using shared_ui::qt::apply_style_tokens;
using shared_ui::qt::style_token;

void shared_ui_tests::initTestCase() {
#ifdef Q_OS_ANDROID
    QApplication::setQuitOnLastWindowClosed(false);
#endif
}

void shared_ui_tests::tokens_replace_in_one_pass() {
    // Declaration order must not matter: `$gold$` cannot eat `$gold_light$`.
    const QString sheet = QStringLiteral(
        "a { color: $gold$; } b { color: $gold_light$; border: $gold$; }"
    );
    QCOMPARE(
        apply_style_tokens(
            sheet,
            { { QStringLiteral("gold"), QStringLiteral("#d4af37") },
              { QStringLiteral("gold_light"), QStringLiteral("#f0dc9a") } }
        ),
        QStringLiteral(
            "a { color: #d4af37; } b { color: #f0dc9a; border: #d4af37; }"
        )
    );
}

void shared_ui_tests::tokens_keep_unknown_placeholders() {
    const QList<style_token> tokens { { QStringLiteral("ui"),
                                        QStringLiteral("Archivo") } };
    QCOMPARE(
        apply_style_tokens(QStringLiteral("$missing$ \"$ui$\""), tokens),
        QStringLiteral("$missing$ \"Archivo\"")
    );
    // A stray `$` may open the next real token.
    QCOMPARE(
        apply_style_tokens(QStringLiteral("5$ $ui$"), tokens),
        QStringLiteral("5$ Archivo")
    );
    QCOMPARE(
        apply_style_tokens(QStringLiteral("tail $ui"), tokens),
        QStringLiteral("tail $ui")
    );
    QCOMPARE(apply_style_tokens({}, tokens), QString());
}

void shared_ui_tests::tokens_do_not_rescan_values() {
    QCOMPARE(
        apply_style_tokens(
            QStringLiteral("url($check$) $ui$"),
            { { QStringLiteral("check"), QStringLiteral("/a/$ui$/b.svg") },
              { QStringLiteral("ui"), QStringLiteral("Noto Sans") } }
        ),
        QStringLiteral("url(/a/$ui$/b.svg) Noto Sans")
    );
}

void shared_ui_tests::colors_mix_and_format_for_style_sheets() {
    const QColor from(0, 100, 200);
    const QColor to(100, 0, 255);
    QCOMPARE(shared_ui::qt::mix_colors(from, to, 0.0), from);
    QCOMPARE(shared_ui::qt::mix_colors(from, to, 1.0), to);
    QCOMPARE(shared_ui::qt::mix_colors(from, to, 0.5), QColor(50, 50, 228));
    QCOMPARE(
        shared_ui::qt::css_rgba(QColor(212, 175, 55), 0.28),
        QStringLiteral("rgba(212, 175, 55, 0.28)")
    );
}

void shared_ui_tests::fonts_skip_missing_files_and_fall_back() {
    const QStringList before = QFontDatabase::families();
    shared_ui::qt::register_fonts(
        { QString(), QStringLiteral(":/missing/font.ttf"),
          QStringLiteral(":/missing/font.ttf") }
    );
    QCOMPARE(QFontDatabase::families(), before);
    QCOMPARE(
        shared_ui::qt::first_family(
            { QStringLiteral("No Such Family 7f3c") }, QFontDatabase::FixedFont
        ),
        QFontDatabase::systemFont(QFontDatabase::FixedFont).family()
    );
}

void shared_ui_tests::fonts_pick_first_known_family() {
    const QStringList families = QFontDatabase::families();
    if (families.isEmpty())
        QSKIP("The platform font database lists no families");
    const QString& known = families.constFirst();
    QCOMPARE(
        shared_ui::qt::first_family(
            { QStringLiteral("No Such Family 7f3c"), known.toUpper(), known },
            QFontDatabase::GeneralFont
        ),
        known.toUpper()
    );
}

void shared_ui_tests::icons_fall_back_to_style() {
    const QIcon icon = shared_ui::qt::themed_icon(
        { "shared-ui-no-such-icon-7f3c" }, QStyle::SP_DialogOkButton
    );
    QVERIFY(!icon.isNull());
    const QIcon expected
        = QApplication::style()->standardIcon(QStyle::SP_DialogOkButton);
    QCOMPARE(icon.pixmap(16).toImage(), expected.pixmap(16).toImage());
}

QTEST_MAIN(shared_ui_tests)
