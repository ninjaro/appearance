#include "shared_ui/qt/material.hpp"
#include "studio/studio_window.hpp"
#include <appearance/presets.hpp>
#include <shared_ui/qt/localization.hpp>

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QTimer>

#include <cstdio>
#include <memory>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Appearance Studio"));
    QApplication::setApplicationVersion(
        QStringLiteral(ECOSYSTEM_PROJECT_VERSION)
    );

    appearance::install();
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral(
        "Exercises the shared Appearance components without a host application."
    ));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption scenario_option(
        QStringLiteral("scenario"),
        QStringLiteral(
            "Initial scenario, e.g. profile=android,material=felt,"
            "variant=tiles,state=stale,length=german,width=480."
        ),
        QStringLiteral("pairs")
    );
    const QCommandLineOption screenshot_option(
        QStringLiteral("screenshot"),
        QStringLiteral("Save the window to <png> once laid out, then exit."),
        QStringLiteral("png")
    );
    const QCommandLineOption size_option(
        QStringLiteral("size"), QStringLiteral("Window size as WxH."),
        QStringLiteral("size"), QStringLiteral("1440x980")
    );
    parser.addOptions({ scenario_option, screenshot_option, size_option });
    parser.process(app);

    shared_ui::qt::register_material_fonts();

    shared_ui::qt::localization languages(QStringLiteral("shared_ui"));
    auto window = std::make_unique<studio::studio_window>();
    QObject::connect(
        &languages, &shared_ui::qt::localization::change_requested, &app, [&] {
            const auto scenario = window->current();
            const auto geometry = window->saveGeometry();
            window.reset();
            languages.apply();
            window = std::make_unique<studio::studio_window>();
            window->set_scenario(scenario);
            window->restoreGeometry(geometry);
            window->show();
        }
    );
    if (parser.isSet(scenario_option)) {
        QString error;
        const studio::scenario chosen = studio::parse_scenario(
            parser.value(scenario_option), window->current(), &error
        );
        if (!error.isEmpty()) {
            std::fprintf(
                stderr, "Unknown scenario entries: %s\n", qPrintable(error)
            );
            return 2;
        }
        window->set_scenario(chosen);
    }
    const QStringList size = parser.value(size_option).split(u'x');
    if (size.size() == 2)
        window->resize(size[0].toInt(), size[1].toInt());
    window->show();

    if (parser.isSet(screenshot_option)) {
        const QString path = parser.value(screenshot_option);
        QTimer::singleShot(300, window.get(), [&window, path] {
            const bool saved = window->grab().save(path);
            QCoreApplication::exit(saved ? 0 : 1);
        });
    }
    return QApplication::exec();
}
