#include "studio/pages.hpp"

#include "appearance/appearance_editor.hpp"
#include "appearance/appearance_model.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/flow_layout.hpp"
#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/micro_controls.hpp"
#include "shared_ui/qt/readout_group.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/status_badge.hpp"

#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QGridLayout>
#include <QLabel>
#include <QPointer>
#include <QSlider>
#include <QVBoxLayout>

#include <array>

namespace studio {
using shared_ui::qt::action_group;
using shared_ui::qt::action_variant;
using shared_ui::qt::appearance_editor;
using shared_ui::qt::appearance_model;
using shared_ui::qt::appearance_state;
using shared_ui::qt::commit_style;
using shared_ui::qt::component_family;
using shared_ui::qt::flow_layout;
using shared_ui::qt::material;
using shared_ui::qt::platform_profile;
using shared_ui::qt::readout_group;
using shared_ui::qt::readout_variant;
using shared_ui::qt::status_kind;

namespace {
    QString s(const char* text) { return QString::fromUtf8(text); }

    // Exercise preset edits and persistence without a live application.
    struct synthetic_host {
        QPointer<appearance_editor> editor;
        appearance_model* model = nullptr;
        QList<component_family> families;
        appearance_state saved;
        appearance_state obsolete;
        int trials = 0;
        int saves = 0;
        QString situation;
        QString scope;
        QHash<QString, appearance_state> saved_by_profile;
        std::optional<material> requested_material;
    };

    // The card trainer fixture offers Native or
    // Felt. The stream viewer offers Native or Slate.
    component_family material_family(const QList<material>& offered) {
        component_family f;
        f.id = s("material");
        f.label = studio_text::tr("Material");
        f.role = shared_ui::qt::family_role::material;
        for (const auto value : offered)
            f.options.append(
                { shared_ui::qt::material_id(value),
                  material_name(value, platform_profile::desktop_qt),
                  {},
                  {} }
            );
        return f;
    }

    // Previews are built from the real shared components, in the editor's
    // material, never from look-alikes. Where a host still draws a choice
    // itself, the preview says so instead of imitating it.
    QWidget* preview_of(
        const QString& family, const QString& option, const material shown,
        const platform_profile profile, const bool stream_host
    ) {
        auto* box = new QWidget;
        auto* column = new QVBoxLayout(box);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(10);
        const auto tokens
            = shared_ui::qt::tokens_for(shown, profile, box->palette());
        const auto note = [&](const QString& text) {
            auto* label = new QLabel(text, box);
            label->setWordWrap(true);
            label->setAlignment(Qt::AlignHCenter);
            tint(label, tokens.muted);
            column->addWidget(label);
        };
        const auto text = [&](const QString& line) {
            auto* label = new QLabel(line, box);
            label->setWordWrap(true);
            tint(label, tokens.text);
            column->addWidget(label);
        };
        const auto readout = [&](const readout_variant variant,
                                 const bool stream, const bool labels = true) {
            auto* group = new readout_group(box);
            group->set_presentation(shown, profile);
            group->set_variant(variant);
            group->set_labels_visible(labels);
            const bool inspector
                = stream && group->variant() == readout_variant::list;
            group->set_title(
                inspector ? sample_name(sample_set::stream) : s("")
            );
            group->set_text_selectable(inspector);
            group->set_items(sample_items(
                stream ? sample_set::stream : sample_set::session,
                label_length::brief, sample_condition::live, inspector
            ));
            group->setMinimumWidth(
                profile == platform_profile::android
                    ? 240
                    : (variant == readout_variant::strip ? 440 : 360)
            );
            column->addWidget(group);
        };
        // Kcuckoounter's slot commands in the chosen form: Classic labelled
        // buttons, the Icon rail column (All stays labelled) or Labelled
        // pills with Details as the paper pill. Swap is shown selected.
        const auto slot_actions = [&](const QString& style) {
            auto* group = new action_group(box);
            const QColor ink = tokens.text;
            QList<QAction*> list;
            const std::array names { studio_text::tr("Details"),
                                     studio_text::tr("Swap"),
                                     studio_text::tr("Copy"),
                                     studio_text::tr("Copy all") };
            const std::array glyphs { shared_ui::qt::glyph::info,
                                      shared_ui::qt::glyph::expand,
                                      shared_ui::qt::glyph::plus,
                                      shared_ui::qt::glyph::plus };
            for (std::size_t i = 0; i < names.size(); ++i) {
                auto* action = new QAction(names[i], group);
                action->setIcon(shared_ui::qt::glyph_icon(glyphs[i], ink, 14));
                action->setCheckable(i < 3);
                action->setChecked(i == 1);
                action->setToolTip(names[i]);
                list.append(action);
            }
            group->set_actions(list);
            group->set_icons_visible(true);
            group->set_overflow(shared_ui::qt::action_overflow::host);
            group->set_compact_text(list.last(), studio_text::tr("All"));
            const bool rail = style == QLatin1String("rail");
            group->set_orientation(rail ? Qt::Vertical : Qt::Horizontal);
            if (style == QLatin1String("pills"))
                group->set_primary(list.first());
            group->set_presentation(shown, profile);
            group->set_variant(
                rail                                  ? action_variant::compact
                    : style == QLatin1String("pills") ? action_variant::pills
                                                      : action_variant::labelled
            );
            column->addWidget(group, 0, Qt::AlignHCenter);
        };

        if (family == QLatin1String("material")) {
            // Each host's own migrated component in the chosen material.
            if (stream_host)
                readout(readout_variant::list, true);
            else
                slot_actions(QStringLiteral("classic"));
            note(
                studio_text::tr(
                    "Presentation only. The host retains rules and workspace "
                    "policy; card artwork and video are never recoloured."
                )
            );
        } else if (family == QLatin1String("hud")) {
            if (option == QLatin1String("instruments")) {
                readout(readout_variant::strip, false);
                note(
                    studio_text::tr(
                        "Proposal: the shared strip. The trainer still paints "
                        "its own Instrument strip over the same status text."
                    )
                );
            } else {
                text(
                    studio_text::tr(
                        "Status: Running  Score: 14/16  Time: 00:04:12"
                    )
                );
                note(studio_text::tr("The Classic status text, unchanged."));
            }
        } else if (family == QLatin1String("speed")) {
            if (option == QLatin1String("shown")) {
                auto* group = new readout_group(box);
                group->set_presentation(shown, profile);
                group->set_items(
                    { { studio_text::tr("Pickup interval"),
                        s("300"),
                        studio_text::tr("ms"),
                        {},
                        shared_ui::qt::readout_tone::normal,
                        true } }
                );
                column->addWidget(group);
            } else {
                auto* slider = new QSlider(Qt::Horizontal, box);
                slider->setRange(100, 2000);
                slider->setValue(300);
                slider->setAccessibleName(
                    studio_text::tr("Card pickup interval (ms)")
                );
                column->addWidget(slider);
            }
            note(
                studio_text::tr(
                    "Hidden removes only the text: the slider, its value and "
                    "permission to change it stay with the trainer."
                )
            );
        } else if (
            family == QLatin1String("frame")
            || family == QLatin1String("answer")
            || family == QLatin1String("toolbar")
        ) {
            note(
                studio_text::tr(
                    "Drawn by the trainer itself; not an Appearance component "
                    "yet."
                )
            );
        } else if (family == QLatin1String("feedback")) {
            if (option == QLatin1String("stamp")) {
                auto* badge = new shared_ui::qt::status_badge(
                    status_kind::negative, studio_text::tr("YOU 3 · WAS 4"), box
                );
                badge->set_presentation(shown, profile);
                column->addWidget(badge, 0, Qt::AlignHCenter);
            }
            text(
                studio_text::tr("You've set 3 while the correct answer is 4.")
            );
            note(
                studio_text::tr(
                    "A wrong training answer or a permitted skip shows this "
                    "with Continue; a terminal wrong answer ends the deck; a "
                    "correct answer resumes at once. The stamp badge is a "
                    "proposal for the trainer's own band."
                )
            );
        } else if (family == QLatin1String("actions")) {
            slot_actions(option);
            note(
                studio_text::tr(
                    "The trainer's Details, Swap, Copy and Copy all, drawn by "
                    "Appearance. Hidden while cards run or a quiz is open; a "
                    "crowded slot opens them in a window."
                )
            );
        } else if (family == QLatin1String("settings")) {
            if (option == QLatin1String("card")) {
                auto* section = new shared_ui::qt::settings_section(
                    studio_text::tr("Slot 01"), box
                );
                section->set_presentation(shown, profile);
                auto* shoe = new shared_ui::qt::toggle_switch;
                shoe->setChecked(true);
                auto* decks = new shared_ui::qt::stepper;
                decks->set_range(1, 8);
                decks->set_value(6);
                section->add_row(studio_text::tr("Infinite deck"), shoe);
                section->add_row(studio_text::tr("Deck count"), decks);
                shoe->set_presentation(
                    section->presentation_material(), profile,
                    section->on_card()
                );
                decks->set_presentation(
                    section->presentation_material(), profile,
                    section->on_card()
                );
                section->setMinimumWidth(280);
                column->addWidget(section, 0, Qt::AlignHCenter);
            }
            note(
                studio_text::tr(
                    "Opens from Details with staged OK/Cancel. The card "
                    "preview is Appearance's settings section, a proposal: the "
                    "trainer still draws its own card, drawer and sill."
                )
            );
        } else if (family == QLatin1String("readout")) {
            const auto variant = option == QLatin1String("list")
                ? readout_variant::list
                : option == QLatin1String("tiles") ? readout_variant::tiles
                                                   : readout_variant::strip;
            readout(variant, true);
            note(
                variant == readout_variant::list
                    ? studio_text::tr(
                          "Yodau's Processing readout dock (View › Processing "
                          "readout, Ctrl+Shift+P): GUI-delivery observations "
                          "of the active stream, never on stream cells."
                      )
                    : studio_text::tr(
                          "Proposal: Yodau draws only the inspector list."
                      )
            );
        } else if (family == QLatin1String("cell")) {
            auto* group = new action_group(box);
            QList<QAction*> list;
            for (const QString& name :
                 { s("−"), s("+"), s("90°"), studio_text::tr("Fit"),
                   studio_text::tr("Enlarge"), studio_text::tr("Close") })
                list.append(new QAction(name, group));
            list[4]->setIcon(
                shared_ui::qt::glyph_icon(
                    shared_ui::qt::glyph::expand, tokens.text, 14
                )
            );
            list[5]->setIcon(
                shared_ui::qt::glyph_icon(
                    shared_ui::qt::glyph::cross, tokens.text, 14
                )
            );
            group->set_actions(list);
            group->set_presentation(shown, profile);
            group->set_variant(
                option == QLatin1String("compact") ? action_variant::compact
                                                   : action_variant::labelled
            );
            column->addWidget(group);
            note(
                studio_text::tr(
                    "Proposal: Yodau still draws its own stream-cell "
                    "controls."
                )
            );
        } else if (family == QLatin1String("logs")) {
            note(
                studio_text::tr(
                    "Yodau keeps its own log toolbar; not an Appearance "
                    "component yet."
                )
            );
        } else {
            delete box;
            return nullptr;
        }
        return box;
    }

    QWidget* kc_panel() {
        auto* panel = new QWidget;
        auto* grid = new QGridLayout(panel);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setHorizontalSpacing(12);
        grid->setVerticalSpacing(6);
        const QStringList rows {
            studio_text::tr("Table colour"), studio_text::tr("Green"),
            studio_text::tr("Card artwork"), studio_text::tr("Base card theme"),
            studio_text::tr("Default suit"), studio_text::tr("Clubs")
        };
        for (int i = 0; i < rows.size(); i += 2) {
            grid->addWidget(new QLabel(rows[i], panel), i / 2, 0);
            grid->addWidget(new QLabel(rows[i + 1], panel), i / 2, 1);
        }
        auto* link
            = new QLabel(studio_text::tr("Change in Settings › Table"), panel);
        grid->addWidget(link, 3, 0, 1, 2);
        return panel;
    }

    class editor_page final : public component_page {
    public:
        editor_page() {
            kc_.editor
                = new appearance_editor(kc_.model = new appearance_model);
            kc_.model->setParent(kc_.editor);
            yd_.editor
                = new appearance_editor(yd_.model = new appearance_model);
            yd_.model->setParent(yd_.editor);
            wire(kc_);
            wire(yd_);
            kc_.editor->set_host_panel(
                kc_panel(),
                studio_text::tr("Kcuckoounter settings · shown for convenience")
            );
        }

        ~editor_page() override {
            delete kc_.editor.data();
            delete yd_.editor.data();
        }

        [[nodiscard]] QString title() const override {
            return studio_text::tr("Appearance editor");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · appearance_editor");
        }

        [[nodiscard]] QString caption(const scenario& sc) const override {
            return sc.sample == sample_set::session
                ? studio_text::tr(
                      "Stand-in host · Kcuckoounter families and presets"
                  )
                : studio_text::tr(
                      "Stand-in host · Yodau window style and readout dock"
                  );
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal, scenario_state::focused,
                     scenario_state::disabled, scenario_state::stale,
                     scenario_state::error };
        }

        [[nodiscard]] QWidget* content() const override {
            return current().editor;
        }

        [[nodiscard]] QWidget* focus_target() const override {
            const QList<QAbstractButton*> presets
                = current().editor->preset_buttons();
            return presets.isEmpty() ? nullptr : presets.constFirst();
        }

        [[nodiscard]] std::optional<material>
        selected_material() const override {
            return current().model->presentation_material();
        }

        void apply(const scenario& sc) override {
            session_ = sc.sample == sample_set::session;
            fail_ = sc.state == scenario_state::error;
            synthetic_host& host = session_ ? kc_ : yd_;
            const bool android = sc.profile == platform_profile::android;
            // Re-declaring reloads the saved state, so only a change of host
            // situation does it; resizing or restyling keeps the user's edits.
            const QString situation
                = QStringLiteral("%1/%2/%3")
                      .arg(session_)
                      .arg(sc.state == scenario_state::stale)
                      .arg(static_cast<int>(sc.profile));
            if (host.situation != situation) {
                host.situation = situation;
                if (session_)
                    declare_kc(host);
                else
                    declare_yd(host, sc.profile);
                host.scope = shared_ui::qt::preference_scope(sc.profile);
                host.saved
                    = host.saved_by_profile.value(host.scope, host.saved);
                host.model->load(
                    sc.state == scenario_state::stale ? host.obsolete
                                                      : host.saved
                );
            }
            appearance_editor* editor = host.editor;
            editor->set_presentation(sc.material, sc.profile);
            if (host.requested_material != sc.material) {
                host.requested_material = sc.material;
                host.model->set_override(
                    s("material"), shared_ui::qt::material_id(sc.material)
                );
            }
            editor->setLayoutDirection(sc.direction);
            editor->set_commit_style(
                session_ ? commit_style::save_cancel : commit_style::dialog
            );
            editor->set_preview_caption(
                studio_text::tr("Sample · no session needed")
            );
            editor->set_preview_factory(
                [model = host.model, profile = sc.profile,
                 stream
                 = !session_](const QString& family, const QString& option) {
                    return preview_of(
                        family, option, model->presentation_material(), profile,
                        stream
                    );
                }
            );
            const bool unsafe = sc.state == scenario_state::disabled;
            if (session_) {
                editor->set_identity(
                    { studio_text::tr("Kcuckoounter"),
                      studio_text::tr("Appearance"),
                      android ? studio_text::tr(
                                    "This phone only. Your desktop appearance "
                                    "is kept separately."
                                )
                              : studio_text::tr(
                                    "Android keeps its own appearance. "
                                    "Gameplay, scoring "
                                    "and drills are not affected here."
                                ) }
                );
                editor->set_trial(
                    { true, studio_text::tr("Try on table"),
                      unsafe ? studio_text::tr(
                                   "A drill is being scored. Changes "
                                   "reach the table when you save."
                               )
                             : QString(),
                      studio_text::tr("Gameplay keeps running.") }
                );
            } else {
                editor->set_identity(
                    { studio_text::tr("Yodau"), studio_text::tr("Appearance"),
                      studio_text::tr(
                          "Changes never touch processing, "
                          "lines, streams or dock layout."
                      ) }
                );
                editor->set_trial(
                    { true,
                      {},
                      unsafe ? studio_text::tr(
                                   "Two streams are recording. "
                                   "Changes are shown in the preview "
                                   "only and reach the main window "
                                   "when you press OK."
                               )
                             : QString(),
                      {} }
                );
            }
        }

        [[nodiscard]] QList<check> checks(const scenario& sc) const override {
            QList<check> out;
            const synthetic_host& host = current();
            const appearance_model* model = host.model;
            const auto& t = host.editor->tokens();
            const material shown
                = shared_ui::qt::resolve_material(sc.material, sc.profile);
            if (shown != material::system)
                out.append(contrast_check(
                    studio_text::tr("text"), t.text,
                    shown == material::felt ? t.panel : t.surface
                ));
            int hidden = 0;
            int unavailable = 0;
            for (const component_family& f : model->families()) {
                hidden += f.visible ? 0 : 1;
                unavailable += f.available ? 0 : 1;
            }
            out.append(
                { studio_text::tr(
                    "Only the %n family(ies) this host declares are listed",
                    nullptr, static_cast<int>(model->families().size())
                ) }
            );
            if (hidden > 0)
                out.append(
                    { studio_text::tr(
                        "Hidden is not unsupported: %n not shown now, still "
                        "editable",
                        nullptr, hidden
                    ) }
                );
            if (unavailable > 0)
                out.append(
                    { studio_text::tr(
                          "%n unavailable family(ies) read-only, saved "
                          "value kept",
                          nullptr, unavailable
                      ),
                      chip_kind::info }
                );
            if (!model->fallbacks().isEmpty())
                out.append(
                    { studio_text::tr(
                        "Obsolete saved choice degrades and stays stored"
                    ) }
                );
            if (fail_)
                out.append(
                    { studio_text::tr(
                          "Synthetic host fails every save — try Save"
                      ),
                      chip_kind::warn }
                );
            if (sc.state == scenario_state::disabled)
                out.append(
                    { studio_text::tr(
                          "Live trial not offered: the host reports it unsafe"
                      ),
                      chip_kind::info }
                );
            out.append(
                { studio_text::tr("Preferences scope · %1")
                      .arg(shared_ui::qt::preference_scope(sc.profile)),
                  chip_kind::info }
            );
            out.append(
                { studio_text::tr("Host saw %1 save(s), %2 trial update(s)")
                      .arg(host.saves)
                      .arg(host.trials),
                  chip_kind::info }
            );
            return out;
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            const appearance_editor* editor = current().editor;
            const QList<QAbstractButton*> presets = editor->preset_buttons();
            return { studio_text::tr(
                         "radio groups: %1 presets, %2 components, %3 variants"
                     )
                         .arg(presets.size())
                         .arg(editor->family_buttons().size())
                         .arg(editor->option_buttons().size()),
                     editor->accessibleName(),
                     presets.isEmpty()
                         ? QString()
                         : presets.constFirst()->accessibleName() };
        }

    private:
        [[nodiscard]] const synthetic_host& current() const {
            return session_ ? kc_ : yd_;
        }

        void wire(synthetic_host& host) {
            appearance_editor* editor = host.editor;
            QObject::connect(
                editor, &appearance_editor::save_requested, editor,
                [this, &host](const quint64 id, const appearance_state& state) {
                    ++host.saves;
                    if (fail_)
                        host.editor->report_save_failed(
                            id,
                            studio_text::tr(
                                "The settings file is read-only. The app still "
                                "shows "
                                "the previous look."
                            ),
                            QStringLiteral(
                                "QSettings::AccessError: appearance/%1 is "
                                "read-only"
                            )
                                .arg(state.preset)
                        );
                    else {
                        host.saved = state;
                        host.saved_by_profile.insert(host.scope, state);
                        host.editor->report_saved(id);
                    }
                    if (changed)
                        changed();
                }
            );
            QObject::connect(
                editor, &appearance_editor::trial_requested, editor,
                [this, &host] {
                    ++host.trials;
                    if (changed)
                        changed();
                }
            );
            QObject::connect(
                host.model, &appearance_model::changed, editor, [this, &host] {
                    host.requested_material
                        = host.model->presentation_material();
                    if (changed)
                        changed();
                }
            );
        }

        static component_family family(
            const char* id, const char* label,
            const QList<std::array<const char*, 3>>& options,
            const char* visibility, const bool visible = true
        ) {
            component_family f;
            f.id = s(id);
            f.label = studio_text::tr(label);
            for (const auto& [oid, olabel, onote] : options)
                f.options.append(
                    { s(oid), studio_text::tr(olabel), studio_text::tr(onote) }
                );
            // The same compatibility rules the components apply.
            for (auto& option : f.options) {
                if (f.id == QLatin1String("readout")) {
                    const auto variant = option.id == QLatin1String("list")
                        ? readout_variant::list
                        : option.id == QLatin1String("tiles")
                        ? readout_variant::tiles
                        : readout_variant::strip;
                    option.support
                        = shared_ui::qt::readout_variant_support(variant);
                } else if (
                    (f.id == QLatin1String("actions")
                     || f.id == QLatin1String("cell"))
                    && option.id == QLatin1String("pills")
                )
                    option.support = shared_ui::qt::action_variant_support(
                        action_variant::pills
                    );
            }
            f.visibility = studio_text::tr(visibility);
            f.visible = visible;
            return f;
        }

        // Model the nine desktop card trainer families, their
        // stored IDs and the Classic, Quiet and Felt preset defaults
        // (desktop_ui/preset and desktop_ui/overrides/*).
        static void declare_kc(synthetic_host& host) {
            host.model->set_families(
                {
                    material_family({ material::system, material::felt }),
                    family(
                        "frame", QT_TRANSLATE_NOOP("studio_text", "Slot frame"),
                        { { "classic",
                            QT_TRANSLATE_NOOP("studio_text", "Classic"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Original frame"
                            ) },
                          { "thin", QT_TRANSLATE_NOOP("studio_text", "Thin"),
                            QT_TRANSLATE_NOOP("studio_text", "Thin outline") },
                          { "piping",
                            QT_TRANSLATE_NOOP("studio_text", "Gold piping"),
                            "D-SLOT-2" } },
                        QT_TRANSLATE_NOOP("studio_text", "On table")
                    ),
                    family(
                        "speed",
                        QT_TRANSLATE_NOOP(
                            "studio_text", "Pickup interval text"
                        ),
                        { { "shown", QT_TRANSLATE_NOOP("studio_text", "Shown"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Pickup interval: 300 ms"
                            ) },
                          { "hidden",
                            QT_TRANSLATE_NOOP("studio_text", "Hidden"),
                            QT_TRANSLATE_NOOP(
                                "studio_text",
                                "Slider only; the value stays in its "
                                "accessible "
                                "name"
                            ) } },
                        QT_TRANSLATE_NOOP("studio_text", "On window")
                    ),
                    family(
                        "answer",
                        QT_TRANSLATE_NOOP("studio_text", "Answer entry"),
                        { { "numeric",
                            QT_TRANSLATE_NOOP("studio_text", "Numeric"),
                            QT_TRANSLATE_NOOP("studio_text", "Typed count") },
                          { "chips",
                            QT_TRANSLATE_NOOP("studio_text", "Chip stepper"),
                            "−2, −1, +1, +2" } },
                        QT_TRANSLATE_NOOP(
                            "studio_text",
                            "Not shown now · appears with a question"
                        ),
                        false
                    ),
                    family(
                        "feedback",
                        QT_TRANSLATE_NOOP("studio_text", "Answer feedback"),
                        { { "classic",
                            QT_TRANSLATE_NOOP("studio_text", "Classic text"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "The correction"
                            ) },
                          { "stamp",
                            QT_TRANSLATE_NOOP("studio_text", "Count stamp"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "ACCUMULATED COUNT, YOU and WAS"
                            ) } },
                        QT_TRANSLATE_NOOP(
                            "studio_text",
                            "Not shown now · appears after a wrong answer"
                        ),
                        false
                    ),
                    family(
                        "actions",
                        QT_TRANSLATE_NOOP("studio_text", "Slot actions"),
                        { { "classic",
                            QT_TRANSLATE_NOOP("studio_text", "Classic"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Labelled buttons"
                            ) },
                          { "rail",
                            QT_TRANSLATE_NOOP("studio_text", "Icon rail"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Right edge, icons"
                            ) },
                          { "pills",
                            QT_TRANSLATE_NOOP("studio_text", "Labelled pills"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Paper Details, outlined pills"
                            ) } },
                        QT_TRANSLATE_NOOP("studio_text", "On a paused slot")
                    ),
                    family(
                        "settings",
                        QT_TRANSLATE_NOOP("studio_text", "Slot settings"),
                        { { "classic",
                            QT_TRANSLATE_NOOP("studio_text", "Classic"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Inline or dialog"
                            ) },
                          { "card",
                            QT_TRANSLATE_NOOP("studio_text", "Settings card"),
                            QT_TRANSLATE_NOOP("studio_text", "Centered") },
                          { "drawer",
                            QT_TRANSLATE_NOOP("studio_text", "Edge drawer"),
                            QT_TRANSLATE_NOOP("studio_text", "Right edge") },
                          { "sill",
                            QT_TRANSLATE_NOOP("studio_text", "Bottom sill"),
                            QT_TRANSLATE_NOOP("studio_text", "Bottom edge") } },
                        QT_TRANSLATE_NOOP(
                            "studio_text",
                            "Not shown now · opens from a slot's Details"
                        ),
                        false
                    ),
                    family(
                        "toolbar",
                        QT_TRANSLATE_NOOP("studio_text", "Main toolbar"),
                        { { "classic",
                            QT_TRANSLATE_NOOP("studio_text", "Classic"),
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Icons over text"
                            ) },
                          { "compact",
                            QT_TRANSLATE_NOOP("studio_text", "Compact"),
                            QT_TRANSLATE_NOOP("studio_text", "Icons only") } },
                        QT_TRANSLATE_NOOP("studio_text", "On window")
                    ),
                    family(
                        "hud", QT_TRANSLATE_NOOP("studio_text", "Session HUD"),
                        { { "classic",
                            QT_TRANSLATE_NOOP("studio_text", "Classic"),
                            QT_TRANSLATE_NOOP("studio_text", "Status text") },
                          { "instruments",
                            QT_TRANSLATE_NOOP(
                                "studio_text", "Instrument strip"
                            ),
                            "D-HUD-1" } },
                        QT_TRANSLATE_NOOP("studio_text", "On window")
                    ),
                }
            );
            const auto preset = [](const char* id, const char* label,
                                   const char* note,
                                   const QStringList& values) {
                shared_ui::qt::appearance_preset p {
                    s(id), studio_text::tr(label), studio_text::tr(note), {}
                };
                const QStringList keys { s("material"), s("frame"),
                                         s("speed"),    s("answer"),
                                         s("feedback"), s("actions"),
                                         s("settings"), s("toolbar"),
                                         s("hud") };
                for (qsizetype i = 0; i < keys.size(); ++i)
                    p.choices.insert(keys[i], values[i]);
                return p;
            };
            host.model->set_presets(
                {
                    preset(
                        "classic", QT_TRANSLATE_NOOP("studio_text", "Classic"),
                        QT_TRANSLATE_NOOP("studio_text", "Original look"),
                        { s("system"), s("classic"), s("shown"), s("numeric"),
                          s("classic"), s("classic"), s("classic"),
                          s("classic"), s("classic") }
                    ),
                    preset(
                        "quiet", QT_TRANSLATE_NOOP("studio_text", "Quiet"),
                        QT_TRANSLATE_NOOP(
                            "studio_text", "Thin outline, no readout text"
                        ),
                        { s("system"), s("thin"), s("hidden"), s("numeric"),
                          s("classic"), s("classic"), s("classic"),
                          s("classic"), s("classic") }
                    ),
                    preset(
                        "felt", QT_TRANSLATE_NOOP("studio_text", "Felt"),
                        QT_TRANSLATE_NOOP("studio_text", "Green-and-gold kit"),
                        { s("felt"), s("piping"), s("shown"), s("numeric"),
                          s("stamp"), s("pills"), s("card"), s("classic"),
                          s("instruments") }
                    ),
                }
            );
            host.saved = { s("felt"), { { s("speed"), s("hidden") } } };
            host.obsolete = { s("felt"), { { s("actions"), s("glass") } } };
        }

        // Preview the stream viewer material and its Processing
        // readout dock. Classic/Canvas are workspace presets (docks), not
        // appearance, and stay with Yodau.
        static void
        declare_yd(synthetic_host& host, const platform_profile profile) {
            host.model->set_families(
                {
                    material_family({ material::system, material::slate }),
                    family(
                        "readout",
                        QT_TRANSLATE_NOOP("studio_text", "Processing readout"),
                        { { "list",
                            QT_TRANSLATE_NOOP("studio_text", "Inspector list"),
                            QT_TRANSLATE_NOOP(
                                "studio_text",
                                "Titled sections, selectable text"
                            ) },
                          { "strip", QT_TRANSLATE_NOOP("studio_text", "Strip"),
                            QT_TRANSLATE_NOOP("studio_text", "Proposal") },
                          { "tiles", QT_TRANSLATE_NOOP("studio_text", "Tiles"),
                            QT_TRANSLATE_NOOP("studio_text", "Proposal") } },
                        QT_TRANSLATE_NOOP(
                            "studio_text", "In its own dock · hidden by default"
                        ),
                        false
                    ),
                    family(
                        "cell",
                        QT_TRANSLATE_NOOP(
                            "studio_text", "Stream cell controls"
                        ),
                        { { "labelled",
                            QT_TRANSLATE_NOOP("studio_text", "Labelled"),
                            QT_TRANSLATE_NOOP("studio_text", "Proposal") },
                          { "compact",
                            QT_TRANSLATE_NOOP("studio_text", "Compact"),
                            QT_TRANSLATE_NOOP("studio_text", "Proposal") } },
                        QT_TRANSLATE_NOOP("studio_text", "On every stream cell")
                    ),
                    family(
                        "logs",
                        QT_TRANSLATE_NOOP("studio_text", "Log controls"),
                        { { "toolbar",
                            QT_TRANSLATE_NOOP("studio_text", "Toolbar"),
                            QT_TRANSLATE_NOOP("studio_text", "Yodau's own") } },
                        QT_TRANSLATE_NOOP(
                            "studio_text", "Not shown now · Logs dock hidden"
                        ),
                        false
                    ),
                }
            );
            const bool android = profile == platform_profile::android;
            shared_ui::qt::appearance_preset native {
                s("native"),
                studio_text::tr("Native"),
                studio_text::tr("Platform colours and fonts, no style sheet"),
                {}
            };
            native.choices = { { s("material"), s("system") },
                               { s("readout"), s("list") },
                               { s("cell"), s("labelled") },
                               { s("logs"), s("toolbar") } };
            shared_ui::qt::appearance_preset slate {
                s("slate"),
                studio_text::tr("Slate"),
                studio_text::tr("Dark operator material"),
                {}
            };
            slate.choices = { { s("material"), s("slate") },
                              { s("readout"), s("list") },
                              { s("cell"), s("labelled") },
                              { s("logs"), s("toolbar") } };
            // Android has no readout dock and no Slate.
            if (android)
                host.model->set_family_state(
                    s("readout"), false, studio_text::tr("desktop only"), false,
                    studio_text::tr("No dock on Android")
                );
            host.model->set_presets({ native, slate });
            host.saved = { s("slate"), {} };
            host.obsolete = { s("slate"), { { s("readout"), s("graph") } } };
        }

        synthetic_host kc_;
        synthetic_host yd_;
        bool session_ = true;
        bool fail_ = false;
    };
} // namespace

std::unique_ptr<component_page> make_editor_page() {
    return std::make_unique<editor_page>();
}
} // namespace studio
