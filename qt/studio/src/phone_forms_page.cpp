#include "studio/pages.hpp"

#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/touch_kit.hpp"
#include "shared_ui/qt/touch_layouts.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRadioButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace studio {
using namespace shared_ui::qt;

namespace {
    QString tr(const char* text) {
        return QCoreApplication::translate("studio", text);
    }

    // Native Qt forms that a phone host keeps (Yodau's stream form, a
    // dialog) inside a kit scope: the same 360 dp screen as the Phone kit
    // page, drawn by the touch form theme instead of kit components.
    class phone_forms_page final : public component_page {
    public:
        phone_forms_page()
            : screen_(new touch_panel(touch_surface::ground)) {
            screen_->setFixedWidth(360);
            auto* column = new QVBoxLayout(screen_.data());
            column->setContentsMargins(0, 0, 0, 16);
            column->setSpacing(0);
            column->addWidget(new touch_top_bar(tr("Streams"), screen_.data()));

            tabs_ = new QTabWidget(screen_.data());
            tabs_->setDocumentMode(true);
            auto* sources = new QWidget;
            auto* form = new QVBoxLayout(sources);
            form->setContentsMargins(0, 4, 0, 0);
            form->setSpacing(12);

            auto* source = new QGroupBox(tr("Source"));
            auto* source_rows = new QVBoxLayout(source);
            source_rows->setSpacing(0);
            const QStringList kinds { tr("Video file"), tr("Camera"),
                                      tr("Network stream") };
            for (int i = 0; i < kinds.size(); ++i) {
                auto* kind = new QRadioButton(kinds.at(i));
                kind->setChecked(i == 0);
                source_rows->addWidget(kind);
            }
            form->addWidget(source);

            auto* details = new QGroupBox(tr("Video file"));
            auto* fields = new QFormLayout(details);
            fields->setRowWrapPolicy(QFormLayout::WrapAllRows);
            name_ = new QLineEdit;
            name_->setPlaceholderText(tr("Optional"));
            fields->addRow(tr("Name"), name_);
            auto* decoder = new QComboBox;
            decoder->addItems({ tr("Software"), tr("Hardware") });
            fields->addRow(tr("Decoder"), decoder);
            auto* loop = new QCheckBox(tr("Loop playback"));
            loop->setChecked(true);
            fields->addRow(loop);
            fields->addRow(new QPushButton(tr("Choose file")));
            form->addWidget(details);

            auto* add = new QPushButton(tr("Add"));
            add->setProperty("appearance_role", QStringLiteral("primary"));
            form->addWidget(add);

            auto* list = new QTableWidget(2, 2);
            list->setHorizontalHeaderLabels({ tr("Name"), tr("Source") });
            list->verticalHeader()->hide();
            list->horizontalHeader()->setStretchLastSection(true);
            list->setItem(0, 0, new QTableWidgetItem(tr("Gate")));
            list->setItem(0, 1, new QTableWidgetItem(tr("camera 0")));
            list->setItem(1, 0, new QTableWidgetItem(tr("Yard")));
            list->setItem(1, 1, new QTableWidgetItem(tr("yard.mp4")));
            list->setFixedHeight(140);
            form->addWidget(list);
            form->addStretch();
            tabs_->addTab(sources, tr("Sources"));

            auto* log = new QPlainTextEdit;
            log->setPlainText(tr("[09:12:52] info  local sources refreshed"));
            tabs_->addTab(log, tr("Log"));

            auto* body = new QVBoxLayout;
            body->setContentsMargins(16, 12, 16, 0);
            body->addWidget(tabs_);
            column->addLayout(body, 1);
        }

        ~phone_forms_page() override { delete screen_.data(); }

        phone_forms_page(const phone_forms_page&) = delete;
        phone_forms_page& operator=(const phone_forms_page&) = delete;

        [[nodiscard]] QString title() const override {
            return tr("Phone forms");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · touch form theme");
        }

        [[nodiscard]] QString caption(const scenario&) const override {
            return tr("Native Qt forms in a kit scope · 360 dp");
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal, scenario_state::focused,
                     scenario_state::disabled };
        }

        [[nodiscard]] bool uses_sample() const override { return false; }

        [[nodiscard]] QWidget* content() const override {
            return screen_.data();
        }

        [[nodiscard]] QWidget* focus_target() const override { return name_; }

        void apply(const scenario& s) override {
            apply_presentation(
                *screen_, { s.material, platform_profile::android, {} }
            );
            screen_->setEnabled(s.state != scenario_state::disabled);
            screen_->update();
        }

        [[nodiscard]] QList<check> checks(const scenario& s) const override {
            const auto t = touch_tokens_for(s.material, screen_->palette());
            return {
                contrast_check(tr("field text"), t.text, t.raised),
                contrast_check(tr("group caption"), t.label, t.surface),
                contrast_check(tr("primary"), t.on_accent, t.accent),
                { s.material == material::system
                      ? tr("System: native look, touch geometry only")
                      : tr("Kit theme: 46 dp fields, 44 dp choices"),
                  chip_kind::info },
            };
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            return { tr("edit"), tr("Name"), name_->text() };
        }

    private:
        QPointer<touch_panel> screen_;
        QTabWidget* tabs_ = nullptr;
        QLineEdit* name_ = nullptr;
    };
} // namespace

std::unique_ptr<component_page> make_phone_forms_page() {
    return std::make_unique<phone_forms_page>();
}
} // namespace studio
