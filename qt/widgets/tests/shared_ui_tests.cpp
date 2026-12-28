#include "include/shared_ui_tests.hpp"
#include "shared_ui/qt/fonts.hpp"
#include "shared_ui/qt/icons.hpp"
#include "shared_ui/qt/localization.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/style_sheet.hpp"
#include <appearance/presets.hpp>

#include <QApplication>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMenu>
#include <QSettings>
#include <QTranslator>
#include <QUuid>
#include <QVBoxLayout>
#include <QtTest>
#include <shared_ui/qt/visual_style.hpp>

using shared_ui::qt::apply_style_tokens;
using shared_ui::qt::style_token;

void shared_ui_tests::initTestCase() {
    appearance::install();
#ifdef Q_OS_ANDROID
    QApplication::setQuitOnLastWindowClosed(false);
#endif
}

void shared_ui_tests::mobile_presets_recolor_existing_labels_and_alerts() {
    using namespace shared_ui::qt;
    QWidget root;
    QVBoxLayout layout(&root);
    QLabel label("Source");
    touch_label title("Streams", touch_type::body, touch_ink::text);
    touch_panel alert(touch_surface::banner_alert, &root);
    alert.setMinimumSize(160, 64);
    layout.addWidget(&label);
    layout.addWidget(&title);
    layout.addWidget(&alert);
    root.show();
    for (auto value : materials_for(platform_profile::android)) {
        apply_presentation(root, { value, platform_profile::android, {} });
        QCoreApplication::processEvents();
        const auto tokens = touch_tokens_for(root);
        for (auto* item : { &label, static_cast<QLabel*>(&title) }) {
            QVERIFY2(
                contrast_ratio(
                    item->palette().windowText().color(), tokens.ground
                ) > 4.5,
                qPrintable(material_id(value))
            );
        }
        QImage image(alert.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        alert.render(&image, {}, {}, QWidget::DrawChildren);
        const auto fill = image.pixelColor(image.rect().center());
        QCOMPARE(fill.alpha(), 255);
        QVERIFY2(
            contrast_ratio(tokens.text, fill) > 4.5,
            qPrintable(material_id(value))
        );
    }
}

void shared_ui_tests::presets_keep_live_controls() {
    using namespace shared_ui::qt;
    const auto name = QCoreApplication::applicationName();
    QCoreApplication::setApplicationName(
        QUuid::createUuid().toString(QUuid::WithoutBraces)
    );
    QSettings storage(
        QSettings::IniFormat, QSettings::UserScope, "ninjaro",
        QCoreApplication::applicationName()
    );
    auto& style = visual_style::instance();
    const auto original = style.current();
    const auto restore = qScopeGuard([&] {
        style.select(original);
        storage.clear();
        QCoreApplication::setApplicationName(name);
    });
    QWidget root;
    auto* layout = new QVBoxLayout(&root);
    auto* edit = new QLineEdit("draft", &root);
    layout->addWidget(edit);
    auto* label = new QLabel("Title", &root);
    layout->addWidget(label);
    auto* caption = new QLabel("Subtitle", &root);
    set_label_ink(*caption, touch_ink::muted);
    layout->addWidget(caption);
    auto* section = new settings_section("Source", &root);
    section->add_row("Path", new QLineEdit);
    layout->addWidget(section);
    auto* group = new QGroupBox("Line editing", &root);
    auto* summary = new QLabel("Choose a stream", group);
    (new QVBoxLayout(group))->addWidget(summary);
    layout->addWidget(group);
    layout->addWidget(visual_style::picker(&root));
    auto* picker = root.findChild<QComboBox*>("ui_preset");
    QVERIFY(picker);
    auto* menu = visual_style::menu(&root);
    follow_style(root, platform_profile::desktop_qt);
    root.show();
    const auto values = materials_for(platform_profile::desktop_qt);
    QCOMPARE(values.size(), 10);
    QCOMPARE(picker->count(), values.size());
    QCOMPARE(menu->actions().size(), values.size());
    QSet<QString> ids;
    for (auto* action : menu->actions()) {
        action->trigger();
        QCoreApplication::processEvents();
        const auto id = action->data().toString();
        ids.insert(id);
        QCOMPARE(material_from_id(id).value(), style.current());
        QCOMPARE(presentation_for(*edit).value, style.current());
        QCOMPARE(storage.value("ui/preset", "system").toString(), id);
        QCOMPARE(picker->currentData(), id);
        QCOMPARE(root.layout(), layout);
        QCOMPARE(layout->itemAt(0)->widget(), edit);
        QCOMPARE(edit->text(), "draft");
        QVERIFY2(summary->y() >= group->fontMetrics().height(), qPrintable(id));
        if (style.current() != material::system) {
            const auto t = tokens_for(
                style.current(), platform_profile::desktop_qt, root.palette()
            );
            const auto* title
                = qobject_cast<QLabel*>(section->layout()->itemAt(0)->widget());
            QVERIFY(title && title->isVisible());
            const auto expected
                = style.current() == material::felt ? t.card_muted : t.muted;
            QCOMPARE(title->palette().windowText().color(), expected);
        }
        const auto& colors = control_colors();
        const auto backing = cover_fade(100).stops().last().second;
        QVERIFY(contrast_ratio(colors.text, backing) > 4.5);
        QVERIFY2(
            contrast_ratio(
                label->palette().windowText().color(),
                root.palette().window().color()
            ) > 4.5,
            qPrintable(id)
        );
        QCOMPARE(
            caption->palette().windowText().color().name(), colors.muted.name()
        );
    }
    QCOMPARE(ids.size(), values.size());
    picker->activated(0);
    QCOMPARE(style.current(), material::system);
    QVERIFY(menu->actions().first()->isChecked());
    QVERIFY(!material_from_id("unknown"));
}

void shared_ui_tests::gui_language_is_explicit_persistent_and_scoped() {
    using shared_ui::qt::localization;
    const auto id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QSettings stored(QSettings::IniFormat, QSettings::UserScope, "ninjaro", id);
    // KDE can register a translator in the desktop language before main().
    // Reproduce that ordering without requiring a KDE installation.
    const auto handbook = [] {
        return QCoreApplication::translate("KStandardActions", "%1 &Handbook")
            .arg(QStringLiteral("Test"));
    };
    {
        QTranslator desktop;
        QVERIFY(desktop.load(QStringLiteral(":/shared_ui/brand/i18n/de.qm")));
        QVERIFY(QCoreApplication::installTranslator(&desktop));
        QCOMPARE(handbook(), "&Handbuch zu Test");
        localization language(id);
        QCOMPARE(handbook(), "Test &Handbook");
        QCOMPARE(localization::locale().language(), QLocale::English);
    }
    const auto fields = [](int n) {
        return QCoreApplication::translate(
            "studio_text", "%n field(s) labelled", nullptr, n
        );
    };
    {
        localization language(id);
        QCOMPARE(language.language(), "en");
        QCOMPARE(fields(1), "1 field labelled");
        QCOMPARE(fields(2), "2 fields labelled");
        QVERIFY(!language.select("fr"));
        QVERIFY(!stored.contains("ui/language"));
        QWidget host;
        auto* picker = localization::picker(&host);
        auto* box = picker->findChild<QComboBox*>("ui_language");
        QVERIFY(box);
        QCOMPARE(box->currentData().toString(), "en");
        picker->resize(280, picker->sizeHint().height());
        picker->show();
        host.show();
        QSignalSpy switches(&language, &localization::change_requested);
        QTest::keyClick(box, Qt::Key_Down);
        QTRY_COMPARE(switches.size(), 1);
        QCOMPARE(language.preference(), "ru");
        QCOMPARE(language.language(), "en"); // live owner may defer
        language.apply();
        QCOMPARE(localization::locale().language(), QLocale::Russian);
        QCOMPARE(handbook(), QStringLiteral("&Руководство пользователя Test"));
        QCOMPARE(fields(1), QStringLiteral("Подписано 1 поле"));
        QCOMPARE(fields(2), QStringLiteral("Подписано 2 поля"));
        QCOMPARE(fields(5), QStringLiteral("Подписано 5 полей"));
        QCOMPARE(fields(11), QStringLiteral("Подписано 11 полей"));
        QCOMPARE(fields(21), QStringLiteral("Подписано 21 поле"));
        QCOMPARE(localization::tr("Language"), QStringLiteral("Язык"));
        QCOMPARE(QCoreApplication::translate("Unknown", "Missing"), "Missing");
        auto* menu = localization::menu(&host);
        QCOMPARE(menu->title(), QStringLiteral("Язык"));
        QVERIFY(menu->actions().at(1)->isChecked());
        menu->actions().at(2)->trigger();
        QTRY_COMPARE(switches.size(), 2);
    }
    QCOMPARE(localization::tr("Language"), "Language");
    {
        localization reopened(id);
        QCOMPARE(reopened.language(), "de");
        QCOMPARE(localization::locale().language(), QLocale::German);
        QCOMPARE(handbook(), "&Handbuch zu Test");
        QCOMPARE(fields(1), "1 Feld beschriftet");
        QCOMPARE(fields(2), "2 Felder beschriftet");
        QCOMPARE(localization::tr("Language"), "Sprache");
        QVERIFY(reopened.select("en"));
        reopened.apply();
        QCOMPARE(localization::tr("Language"), "Language");
        stored.setValue("ui/language", "../de");
        QCOMPARE(reopened.preference(), "en");
    }
    stored.remove("ui/language");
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
