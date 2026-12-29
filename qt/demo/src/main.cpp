#include <QVBoxLayout>
#include <appearance/presets.hpp>
#include <shared_ui/qt/localization.hpp>
#include <shared_ui/qt/settings_section.hpp>

#include <QApplication>
#include <QCheckBox>
#include <QCommandLineParser>
#include <QLineEdit>
#include <QSpinBox>

#include <iostream>

class Demo {
    Q_DECLARE_TR_FUNCTIONS(Demo)
};

int main(int argc, char** argv) {
    QApplication application(argc, argv);
    appearance::install();
    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Appearance public Widgets API demonstration"
    );
    parser.addHelpOption();
    parser.addOption(
        { "check", "Construct and verify the public components, then exit." }
    );
    parser.process(application);

    using shared_ui::qt::localization;
    localization languages(QStringLiteral("appearance_demo"));
    QWidget window;
    auto* layout = new QVBoxLayout(&window);
    shared_ui::qt::settings_section* section = nullptr;
    QLineEdit* name = nullptr;
    QSpinBox* count = nullptr;
    QCheckBox* error = nullptr;
    auto rebuild = [&] {
        const auto previous
            = name && name->isModified() ? name->text() : QString();
        const int value = count ? count->value() : 16;
        const bool invalid = error && error->isChecked();
        delete section;
        languages.apply();
        section = new shared_ui::qt::settings_section(
            Demo::tr("Appearance Widgets"), &window
        );
        layout->addWidget(section);
        name = section->add_control<QLineEdit>(
            Demo::tr("Name"), "name", Demo::tr("Owned by the host application")
        );
        name->setText(
            previous.isNull() ? Demo::tr("Public API demonstration") : previous
        );
        name->setModified(!previous.isNull());
        count = section->add_control<QSpinBox>(Demo::tr("Count"), "count");
        count->setRange(1, 100);
        count->setValue(value);
        error = section->add_control<QCheckBox>(
            Demo::tr("Show validation feedback"), "error"
        );
        QObject::connect(
            error, &QCheckBox::toggled, section, [&](bool enabled) {
                section->set_row_error(
                    0,
                    enabled
                        ? Demo::tr("Example validation supplied by the host")
                        : QString()
                );
            }
        );
        error->setChecked(invalid);
        section->set_footnote(
            Demo::tr(
                "Native controls, row ownership and accessible validation are "
                "shared "
                "presentation."
            )
        );
    };
    auto* picker = localization::picker(&window);
    layout->addWidget(picker);
    rebuild();
    QObject::connect(&languages, &localization::change_requested, &window, [&] {
        delete picker;
        rebuild();
        picker = localization::picker(&window);
        layout->insertWidget(0, picker);
    });
    window.resize(480, 340);
    window.show();
    if (parser.isSet("check")) {
        QApplication::processEvents();
        error->setChecked(true);
        const bool valid = section->row_count() == 3
            && section->field(0) == name && count->value() == 16
            && !section->row_error(0).isEmpty()
            && !name->accessibleDescription().isEmpty();
        std::cout << "Appearance Widgets API: "
                  << (valid ? "verified" : "failed") << '\n';
        return valid ? 0 : 1;
    }
    return QApplication::exec();
}
