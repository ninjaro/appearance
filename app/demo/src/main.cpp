#include <shared_ui/qt/settings_section.hpp>

#include <QApplication>
#include <QCheckBox>
#include <QCommandLineParser>
#include <QLineEdit>
#include <QSpinBox>

#include <iostream>

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Appearance public Widgets API demonstration"
    );
    parser.addHelpOption();
    parser.addOption(
        { "check", "Construct and verify the public components, then exit." }
    );
    parser.process(application);

    shared_ui::qt::settings_section section("Appearance Widgets");
    auto* name = section.add_control<QLineEdit>(
        "Name", "name", "Owned by the host application"
    );
    name->setText("Public API demonstration");
    auto* count = section.add_control<QSpinBox>("Count", "count");
    count->setRange(1, 100);
    count->setValue(16);
    auto* error
        = section.add_control<QCheckBox>("Show validation feedback", "error");
    QObject::connect(error, &QCheckBox::toggled, &section, [&](bool enabled) {
        section.set_row_error(
            0, enabled ? "Example validation supplied by the host" : QString()
        );
    });
    section.set_footnote(
        "Native controls, row ownership and accessible validation are shared "
        "presentation."
    );
    section.resize(480, 280);
    section.show();
    if (parser.isSet("check")) {
        application.processEvents();
        error->setChecked(true);
        const bool valid = section.row_count() == 3 && section.field(0) == name
            && count->value() == 16 && !section.row_error(0).isEmpty()
            && !name->accessibleDescription().isEmpty();
        std::cout << "Appearance Widgets API: "
                  << (valid ? "verified" : "failed") << '\n';
        return valid ? 0 : 1;
    }
    return application.exec();
}
