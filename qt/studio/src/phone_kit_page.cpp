#include "studio/pages.hpp"

#include "shared_ui/qt/flow_layout.hpp"
#include "shared_ui/qt/learning_guide.hpp"
#include "shared_ui/qt/learning_spotlight.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/touch_kit.hpp"
#include "shared_ui/qt/touch_layouts.hpp"

#include <QCoreApplication>
#include <QPointer>
#include <QVBoxLayout>

namespace studio {
using namespace shared_ui::qt;

namespace {
    QString tr(const char* text) {
        return QCoreApplication::translate("studio", text);
    }

    void preview_guide(QWidget* owner) {
        auto* guide = new learning_guide(tr("Guide preview"), owner);
        guide->setAttribute(Qt::WA_DeleteOnClose);
        guide->resize(360, 640);
        guide->introduce(
            tr("Try a highlighted control or practice without the overlay."),
            tr("Activate the sample with a tap, click or Space."), false
        );
        auto* surface = new touch_panel(touch_surface::ground);
        auto* layout = new QVBoxLayout(surface);
        auto* sample
            = new touch_button(tr("Sample"), touch_button_style::primary);
        layout->addWidget(sample, 0, Qt::AlignCenter);
        guide->set_exercise(*surface);
        auto* gate = new learning_spotlight(*surface);
        const auto start = [guide, sample, gate] {
            sample->setFocusPolicy(Qt::NoFocus);
            guide->show_step(1, 1, tr("Select the marked button."));
            gate->point_to({ { sample->text(), [sample] {
                                  return sample->geometry();
                              } } });
        };
        QObject::connect(
            guide, &learning_guide::tutorial_requested, guide, start
        );
        QObject::connect(
            guide, &learning_guide::restart_requested, guide, start
        );
        QObject::connect(
            guide, &learning_guide::skipped, guide, &QDialog::accept
        );
        QObject::connect(
            guide, &learning_guide::practice_requested, guide, [=] {
                guide->show_practice(tr("Try the sample on your own."));
                gate->clear();
                sample->setFocusPolicy(Qt::StrongFocus);
                sample->setFocus();
            }
        );
        QObject::connect(
            gate, &learning_spotlight::activated, sample,
            &QAbstractButton::click
        );
        QObject::connect(
            sample, &QAbstractButton::clicked, guide, [guide, gate] {
                gate->clear();
                guide->show_result(tr("Sample activated."));
            }
        );
        guide->show();
    }

    // The phone kit as one 360 dp screen: every host material draws the same
    // components, so switching Material compares Kcuckoounter (Felt),
    // Yodau (Slate) and Chess (Graphite) side by side.
    class phone_kit_page final : public component_page {
    public:
        phone_kit_page()
            : screen_(new touch_panel(touch_surface::ground)) {
            screen_->setFixedWidth(360);
            auto* column = new QVBoxLayout(screen_.data());
            column->setContentsMargins(0, 0, 0, 16);
            column->setSpacing(16);
            bar_ = new touch_top_bar(tr("New game"), screen_.data());
            auto* menu = new touch_button({}, touch_button_style::bare_icon);
            menu->set_icon(touch_icon::details);
            menu->setFixedSize(48, 48);
            menu->setAccessibleName(tr("Options"));
            bar_->set_trailing(menu);
            column->addWidget(bar_);

            auto* body = new QVBoxLayout;
            body->setContentsMargins(16, 0, 16, 0);
            body->setSpacing(16);
            column->addLayout(body);

            auto* section = new touch_section(tr("Rules"), screen_.data());
            choice_ = new touch_choice(
                { tr("Lives"), tr("Block") }, touch_choice_style::segmented
            );
            section->add_row(new touch_setting_row(tr("Penalty"), choice_));
            stepper_ = new touch_stepper;
            stepper_->set_range(1, 12);
            stepper_->set_value(3);
            auto* lives = new touch_setting_row(tr("Lives"), stepper_);
            lives->set_note(tr("Shared by every deck"));
            section->add_row(lives);
            switch_ = new touch_switch;
            switch_->setChecked(true);
            switch_->setAccessibleName(tr("Allow skip"));
            section->add_row(new touch_setting_row(tr("Allow skip"), switch_));
            section->add_hint(tr("Question timing is automatic."));
            body->addWidget(section);

            deck_ = new touch_deck_card(screen_.data());
            deck_->set_deck(
                QStringLiteral("1"), tr("Hi-Lo"), tr("1-deck shoe · ends"),
                { tr("TRAINING") }, {}
            );
            body->addWidget(deck_);

            auto* tags = new touch_tag_flow(screen_.data());
            tags->set_tags({ tr("2 decks"), tr("Multi"), tr("Lives 3") },
                           touch_tag_style::chip);
            body->addWidget(tags);
            auto* marks = new QWidget(screen_.data());
            auto* marks_row = new flow_layout(marks, 8, 8);
            for (const auto& [text, style] :
                 { std::pair { tr("YOUR ANSWER"), touch_tag_style::accent },
                   std::pair { tr("RIGHT"), touch_tag_style::positive },
                   std::pair { tr("WRONG"), touch_tag_style::negative },
                   std::pair { tr("LEVEL 1"), touch_tag_style::outline },
                   std::pair { tr("TRAINING"), touch_tag_style::solid } })
                marks_row->addWidget(new touch_tag(text, style, marks));
            body->addWidget(marks);

            auto* figures = new QWidget(screen_.data());
            auto* figure_row = new QHBoxLayout(figures);
            figure_row->setContentsMargins(0, 0, 0, 0);
            figure_row->setSpacing(10);
            auto* points = new touch_stat_tile(true, figures);
            points->set_values(tr("Points"), QStringLiteral("34"), tr("cards"));
            auto* errors = new touch_stat_tile(false, figures);
            errors->set_values(tr("Errors"), QStringLiteral("1"));
            figure_row->addWidget(points, 1);
            figure_row->addWidget(errors, 1);
            body->addWidget(figures);

            banner_ = new touch_banner(screen_.data());
            banner_->set_message(
                tr("Could not save"), tr("The drill list is full."),
                tr("Retry"), true
            );
            body->addWidget(banner_);

            auto* buttons = new QWidget(screen_.data());
            auto* button_rows = new flow_layout(buttons, 8, 8);
            primary_ = new touch_button(tr("Start"), touch_button_style::primary);
            button_rows->addWidget(primary_);
            for (const auto& [text, style] :
                 { std::pair { tr("Save as drill"),
                               touch_button_style::secondary },
                   std::pair { tr("Cancel"), touch_button_style::outline },
                   std::pair { tr("Home"), touch_button_style::ghost },
                   std::pair { tr("Drills"),
                               touch_button_style::accent_outline },
                   std::pair { tr("Finish"), touch_button_style::danger } })
                button_rows->addWidget(new touch_button(text, style, buttons));
            body->addWidget(buttons);
            auto* preview = new touch_button(tr("Preview guide"));
            preview->set_icon(touch_icon::book);
            preview->setObjectName(QStringLiteral("studio_learning"));
            body->addWidget(preview);
            QObject::connect(
                preview, &QAbstractButton::clicked, preview,
                [preview] { preview_guide(preview); }
            );
            column->addStretch();
        }

        ~phone_kit_page() override { delete screen_.data(); }

        phone_kit_page(const phone_kit_page&) = delete;
        phone_kit_page& operator=(const phone_kit_page&) = delete;

        [[nodiscard]] QString title() const override {
            return tr("Phone kit");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · touch_kit");
        }

        [[nodiscard]] QString caption(const scenario&) const override {
            return tr("Phone screen · 360 dp · Felt, Slate and Graphite hosts");
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal, scenario_state::focused,
                     scenario_state::disabled, scenario_state::error };
        }

        [[nodiscard]] bool uses_sample() const override { return false; }

        [[nodiscard]] QWidget* content() const override {
            return screen_.data();
        }

        [[nodiscard]] QWidget* focus_target() const override {
            return choice_;
        }

        void apply(const scenario& s) override {
            // The kit is phone-only: whatever the Studio's profile, the
            // screen is drawn as Android draws it.
            apply_presentation(
                *screen_, { s.material, platform_profile::android, {} }
            );
            screen_->setEnabled(s.state != scenario_state::disabled);
            banner_->setVisible(s.state == scenario_state::error);
            screen_->update();
        }

        [[nodiscard]] QList<check> checks(const scenario& s) const override {
            const auto t = touch_tokens_for(s.material, screen_->palette());
            QList<check> out;
            out.append(contrast_check(tr("text"), t.text, t.surface));
            out.append(contrast_check(tr("caption"), t.label, t.surface));
            out.append(contrast_check(tr("on accent"), t.on_accent, t.accent));
            out.append({ tr("Targets ≥ 44 dp; focus ring only after a key"),
                         chip_kind::info });
            out.append({ tr("Fonts: %1 · %2 · %3")
                             .arg(t.sans, t.display, t.mono),
                         t.sans == QStringLiteral("Inter") ? chip_kind::ok
                                                            : chip_kind::warn });
            return out;
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            return { tr("tab list"), tr("Penalty"),
                     choice_->options().value(choice_->current()) };
        }

    private:
        QPointer<touch_panel> screen_;
        touch_top_bar* bar_ = nullptr;
        touch_choice* choice_ = nullptr;
        touch_stepper* stepper_ = nullptr;
        touch_switch* switch_ = nullptr;
        touch_deck_card* deck_ = nullptr;
        touch_banner* banner_ = nullptr;
        touch_button* primary_ = nullptr;
    };
} // namespace

std::unique_ptr<component_page> make_phone_kit_page() {
    return std::make_unique<phone_kit_page>();
}
} // namespace studio
