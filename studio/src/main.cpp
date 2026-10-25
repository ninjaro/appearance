#include "shared_ui/qt/material.hpp"
#include "studio/studio_window.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QTimer>

#include <cstdio>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Appearance Studio"));
    QApplication::setApplicationVersion(
        QStringLiteral(ECOSYSTEM_PROJECT_VERSION)
    );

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

    // Staged beside the executable from the package's assets/brand/fonts.
    shared_ui::qt::register_material_fonts();

    studio::studio_window window;
    if (parser.isSet(scenario_option)) {
        QString error;
        const studio::scenario chosen = studio::parse_scenario(
            parser.value(scenario_option), window.current(), &error
        );
        if (!error.isEmpty()) {
            std::fprintf(
                stderr, "Unknown scenario entries: %s\n", qPrintable(error)
            );
            return 2;
        }
        window.set_scenario(chosen);
    }
    const QStringList size = parser.value(size_option).split(u'x');
    if (size.size() == 2)
        window.resize(size[0].toInt(), size[1].toInt());
    window.show();

    if (parser.isSet(screenshot_option)) {
        const QString path = parser.value(screenshot_option);
        QTimer::singleShot(300, &window, [&window, path] {
            const bool saved = window.grab().save(path);
            QCoreApplication::exit(saved ? 0 : 1);
        });
    }
    return QApplication::exec();
}
