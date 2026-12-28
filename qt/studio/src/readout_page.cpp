#include "studio/pages.hpp"

#include "shared_ui/qt/readout_group.hpp"

#include <QAccessible>
#include <QCoreApplication>
#include <QPointer>

namespace studio {
using shared_ui::qt::material;
using shared_ui::qt::platform_profile;
using shared_ui::qt::readout_freshness;
using shared_ui::qt::readout_group;
using shared_ui::qt::readout_variant;

component_page::~component_page() = default;

check contrast_check(
    const QString& what, const QColor& ink, const QColor& ground
) {
    const qreal ratio = shared_ui::qt::contrast_ratio(
        shared_ui::qt::flatten(ink, ground), ground
    );
    return { QCoreApplication::translate("studio", "Contrast · %1 %2:1")
                 .arg(what)
                 .arg(ratio, 0, 'f', 1),
             ratio >= 4.5 ? chip_kind::ok : chip_kind::warn };
}

namespace {
    variant_choice
    readout_choice(const readout_variant v, const platform_profile profile) {
        const bool android = profile == platform_profile::android;
        const int id = static_cast<int>(v);
        switch (v) {
        case readout_variant::strip:
            return android
                ? variant_choice { id, studio_text::tr("Bottom bar"),
                                   studio_text::tr(
                                       "large figures, wraps when narrow"
                                   ) }
                : variant_choice { id, studio_text::tr("Instrument strip"),
                                   studio_text::tr("Kcuckoounter HUD") };
        case readout_variant::tiles:
            return android
                ? variant_choice { id, studio_text::tr("Cards"),
                                   studio_text::tr("two-column grid") }
                : variant_choice { id, studio_text::tr("Tiles"),
                                   studio_text::tr("caption · figure · unit") };
        case readout_variant::list:
            return { id, studio_text::tr("Inspector list"),
                     android ? studio_text::tr("desktop only")
                             : studio_text::tr("Yodau dense rows"),
                     !android, studio_text::tr("Not offered on Android") };
        }
        return { id, {}, {} };
    }

    class readout_page final : public component_page {
    public:
        readout_page()
            : group_(new readout_group) {
            QObject::connect(
                group_, &readout_group::presentation_changed, group_, [this] {
                    if (changed && !applying_)
                        changed();
                }
            );
        }

        // The surface may have taken the widget as a child; deleting it here
        // detaches it, and a surface torn down first clears the pointer.
        ~readout_page() override { delete group_.data(); }

        [[nodiscard]] QString title() const override {
            return studio_text::tr("Readout group");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · readout_group");
        }

        // Where the scenario comes from, and whether the host really draws
        // it this way or it is a proposal.
        [[nodiscard]] QString caption(const scenario& s) const override {
            const readout_variant shown
                = shared_ui::qt::resolve_readout_variant(s.variant, s.profile);
            if (s.sample == sample_set::session)
                return shown == readout_variant::strip
                    ? studio_text::tr(
                          "Kcuckoounter Session HUD · Instrument strip "
                          "captions"
                      )
                    : studio_text::tr(
                          "Kcuckoounter Session HUD figures · proposal (the "
                          "trainer draws the strip)"
                      );
            return shown == readout_variant::list
                ? studio_text::tr(
                      "Yodau Processing readout · GUI observations (desktop "
                      "dock)"
                  )
                : studio_text::tr(
                      "Yodau GUI observations · proposal (Yodau draws only "
                      "the inspector list)"
                  );
        }

        [[nodiscard]] QList<variant_choice>
        variants(const scenario& s) const override {
            return { readout_choice(readout_variant::strip, s.profile),
                     readout_choice(readout_variant::tiles, s.profile),
                     readout_choice(readout_variant::list, s.profile) };
        }

        [[nodiscard]] int current_variant(const scenario& s) const override {
            return static_cast<int>(
                shared_ui::qt::resolve_readout_variant(s.variant, s.profile)
            );
        }

        void pick_variant(scenario& s, const int id) const override {
            s.variant = static_cast<readout_variant>(id);
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal,   scenario_state::focused,
                     scenario_state::disabled, scenario_state::loading,
                     scenario_state::stale,    scenario_state::error,
                     scenario_state::empty };
        }

        [[nodiscard]] bool uses_presentation() const override { return true; }

        [[nodiscard]] QWidget* content() const override { return group_; }

        [[nodiscard]] QWidget* focus_target() const override {
            const QList<QWidget*> cells = group_->item_widgets();
            return cells.isEmpty() ? nullptr : cells.constFirst();
        }

        void apply(const scenario& s) override {
            applying_ = true;
            const bool stream = s.sample == sample_set::stream;
            group_->set_presentation(s.material, s.profile);
            group_->set_variant(s.variant);
            group_->set_labels_visible(s.labels);
            group_->set_density(s.density);
            // Yodau's inspector: titled section, wrapping selectable text.
            const bool inspector
                = stream && group_->variant() == readout_variant::list;
            group_->set_title(inspector ? sample_name(s.sample) : QString());
            group_->set_text_selectable(inspector);
            switch (s.state) {
            case scenario_state::loading:
                group_->set_freshness(readout_freshness::loading);
                break;
            case scenario_state::stale:
                // Yodau ages each delivery path alone (see the items); a
                // whole stale group is a component capability only.
                group_->set_freshness(
                    stream ? readout_freshness::live : readout_freshness::stale,
                    studio_text::tr("4 s")
                );
                break;
            default:
                group_->set_freshness(readout_freshness::live);
                break;
            }
            group_->set_empty_text(
                studio_text::tr(
                    "No readouts supplied. The component draws nothing "
                    "invented."
                )
            );
            group_->set_items(
                s.state == scenario_state::empty
                    ? QList<shared_ui::qt::readout_item> {}
                    : sample_items(
                          s.sample, s.length,
                          s.state == scenario_state::error
                              ? sample_condition::missing
                              : s.state == scenario_state::stale
                              ? sample_condition::stale
                              : sample_condition::live,
                          inspector
                      )
            );
            group_->setEnabled(s.state != scenario_state::disabled);
            group_->set_group_name(
                studio_text::tr(
                    "%1, %n values", nullptr,
                    static_cast<int>(group_->items().size())
                )
                    .arg(sample_name(s.sample))
            );
            applying_ = false;
        }

        [[nodiscard]] QList<check> checks(const scenario& s) const override {
            QList<check> out;
            const auto& t = group_->tokens();
            const QColor panel = shared_ui::qt::flatten(t.panel, t.surface);
            const qreal labels = shared_ui::qt::contrast_ratio(
                shared_ui::qt::flatten(t.muted, panel), panel
            );
            const qreal values = shared_ui::qt::contrast_ratio(t.text, panel);
            out.append(
                { studio_text::tr("Contrast · labels %1:1 · values %2:1")
                      .arg(labels, 0, 'f', 1)
                      .arg(values, 0, 'f', 1),
                  labels >= 4.5 && values >= 4.5 ? chip_kind::ok
                                                 : chip_kind::warn }
            );
            const qsizetype count = group_->items().size();
            if (count == 0)
                out.append(
                    { studio_text::tr(
                        "Empty: nothing focusable, nothing invented"
                    ) }
                );
            else if (s.state == scenario_state::focused)
                out.append({ studio_text::tr("Focus ring on first item") });
            else
                out.append(
                    { studio_text::tr("Focus order 1 → %1 (Tab)").arg(count) }
                );
            if (count > 0 && s.labels) {
                const int elided = group_->elided_label_count();
                if (elided > 0)
                    out.append(
                        { studio_text::tr(
                              "%n label(s) elided — full text in tooltip & "
                              "accessible name",
                              nullptr, elided
                          ),
                          chip_kind::warn }
                    );
                else
                    out.append(
                        { studio_text::tr("No text clipped at %1 px")
                              .arg(s.available_width()) }
                    );
            }
            if (!s.labels)
                out.append(
                    { studio_text::tr(
                          "Labels hidden visually, kept in accessible names"
                      ),
                      chip_kind::info }
                );
            const bool stream = s.sample == sample_set::stream;
            if (s.state == scenario_state::stale)
                out.append(
                    stream ? check { studio_text::tr(
                                 "One delivery path stale (dashed edge + "
                                 "host text); the other stays live"
                             ) }
                           : check { studio_text::tr(
                                         "Proposal: the trainer's HUD has no "
                                         "stale state"
                                     ),
                                     chip_kind::info }
                );
            if (s.state == scenario_state::loading)
                out.append(
                    { studio_text::tr(
                          "Proposal: neither host reports a loading state yet"
                      ),
                      chip_kind::info }
                );
            if (s.state == scenario_state::error)
                out.append(
                    { studio_text::tr(
                        "Missing value drawn as a dash with the host's reason"
                    ) }
                );
            if (group_->text_selectable())
                out.append(
                    { studio_text::tr(
                        "Values wrap and are selectable plain text"
                    ) }
                );
            if (stream)
                out.append(
                    { studio_text::tr(
                          "GUI-arrival rates and policy targets only — no "
                          "decoder, detector or pipeline timings"
                      ),
                      chip_kind::info }
                );
            if (group_->variant() != s.variant)
                out.append(
                    { studio_text::tr(
                          "Saved variant not offered on this profile — %1 shown"
                      )
                          .arg(
                              readout_choice(group_->variant(), s.profile).title
                          ),
                      chip_kind::info }
                );
            return out;
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            QAccessibleInterface* face
                = QAccessible::queryAccessibleInterface(group_);
            const bool grouping = face && face->role() == QAccessible::Grouping;
            const QList<QWidget*> cells = group_->item_widgets();
            return { studio_text::tr(
                         "%1, %n focusable item(s)", nullptr,
                         static_cast<int>(cells.size())
                     )
                         .arg(
                             grouping ? studio_text::tr("group")
                                      : studio_text::tr("widget")
                         ),
                     group_->accessibleName(),
                     cells.isEmpty() ? QStringLiteral("—")
                                     : cells.constFirst()->accessibleName() };
        }

    private:
        QPointer<readout_group> group_;
        bool applying_ = false;
    };
} // namespace

std::unique_ptr<component_page> make_readout_page() {
    return std::make_unique<readout_page>();
}
} // namespace studio
