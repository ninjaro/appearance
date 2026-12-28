#include "studio/pages.hpp"

#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/flow_layout.hpp"
#include "shared_ui/qt/glyphs.hpp"
#include "shared_ui/qt/micro_controls.hpp"
#include "shared_ui/qt/settings_section.hpp"
#include "shared_ui/qt/status_badge.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QAccessible>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QLineEdit>
#include <QPainter>
#include <QPointer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>

namespace studio {
using shared_ui::qt::action_group;
using shared_ui::qt::action_variant;
using shared_ui::qt::flow_layout;
using shared_ui::qt::glyph;
using shared_ui::qt::material;
using shared_ui::qt::material_tokens;
using shared_ui::qt::platform_profile;
using shared_ui::qt::settings_section;
using shared_ui::qt::status_badge;
using shared_ui::qt::status_kind;
using shared_ui::qt::stepper;
using shared_ui::qt::toggle_switch;

namespace {
    // One sample text in the three label lengths.
    struct phrase {
        const char* brief;
        const char* long_form;
        const char* german;

        [[nodiscard]] QString in(const label_length length) const {
            switch (length) {
            case label_length::long_form:
                return studio_text::tr(long_form);
            case label_length::german:
                return QString::fromUtf8(german);
            case label_length::brief:
                break;
            }
            return studio_text::tr(brief);
        }
    };

    QString role_name(QWidget* widget) {
        QAccessibleInterface* face
            = QAccessible::queryAccessibleInterface(widget);
        if (!face)
            return studio_text::tr("widget");
        switch (face->role()) {
        case QAccessible::Grouping:
            return studio_text::tr("group");
        case QAccessible::ToolBar:
            return studio_text::tr("tool bar");
        case QAccessible::SpinBox:
            return studio_text::tr("spin box");
        case QAccessible::CheckBox:
            return studio_text::tr("check box");
        case QAccessible::StaticText:
            return studio_text::tr("static text");
        default:
            return studio_text::tr("widget");
        }
    }

    material_tokens tokens_of(const scenario& s, const QWidget* widget) {
        return shared_ui::qt::tokens_for(
            s.material, s.profile, widget->palette()
        );
    }

    // Owns the page's component widgets; the stage surface may hold them while
    // shown, and deleting them here detaches them.
    template <typename Widget> class owned {
    public:
        explicit owned(Widget* widget)
            : widget_(widget) { }

        ~owned() { delete widget_.data(); }

        owned(const owned&) = delete;
        owned& operator=(const owned&) = delete;

        Widget* operator->() const { return widget_.data(); }

        [[nodiscard]] Widget* get() const { return widget_.data(); }

    private:
        QPointer<Widget> widget_;
    };

    // ---------------------------------------------------------------- actions

    class action_page final : public component_page {
    public:
        action_page()
            : group_(new action_group) {
            for (QAction*& action : actions_)
                action = new QAction(group_.get());
            group_->set_actions({ actions_.begin(), actions_.end() });
            QObject::connect(
                group_.get(), &action_group::overflow_changed, group_.get(),
                [this] {
                    if (changed)
                        changed();
                }
            );
        }

        [[nodiscard]] QString title() const override {
            return studio_text::tr("Action group");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · action_group");
        }

        [[nodiscard]] QString caption(const scenario& s) const override {
            return s.sample == sample_set::session
                ? studio_text::tr(
                      "Kcuckoounter slot actions · the trainer's own commands"
                  )
                : studio_text::tr(
                      "Yodau stream-cell controls · proposal (Yodau still "
                      "draws its own)"
                  );
        }

        [[nodiscard]] QList<variant_choice>
        variants(const scenario& s) const override {
            const material shown
                = shared_ui::qt::resolve_material(s.material, s.profile);
            const bool session = s.sample == sample_set::session;
            return {
                { static_cast<int>(action_variant::labelled),
                  session ? studio_text::tr("Classic")
                          : studio_text::tr("Labelled"),
                  session ? studio_text::tr("labelled buttons with icons")
                          : studio_text::tr("text buttons") },
                { static_cast<int>(action_variant::pills),
                  session ? studio_text::tr("Labelled pills")
                          : studio_text::tr("Pills"),
                  session ? studio_text::tr("Details is the paper pill")
                          : studio_text::tr("kit pills"),
                  shared_ui::qt::action_variant_available(
                      action_variant::pills, shown
                  ),
                  studio_text::tr("A kit form: System keeps native buttons") },
                { static_cast<int>(action_variant::compact),
                  session ? studio_text::tr("Icon rail")
                          : studio_text::tr("Compact"),
                  session ? studio_text::tr("edge column, All stays labelled")
                          : studio_text::tr("icons, overflow menu") }
            };
        }

        [[nodiscard]] int current_variant(const scenario&) const override {
            return static_cast<int>(group_->variant());
        }

        void pick_variant(scenario& s, const int id) const override {
            s.actions = static_cast<action_variant>(id);
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal, scenario_state::focused,
                     scenario_state::disabled };
        }

        [[nodiscard]] QWidget* content() const override { return group_.get(); }

        [[nodiscard]] QWidget* focus_target() const override {
            for (QToolButton* button : group_->buttons())
                if (!button->isHidden())
                    return button;
            return nullptr;
        }

        void apply(const scenario& s) override {
            const material_tokens t = tokens_of(s, group_.get());
            const material shown
                = shared_ui::qt::resolve_material(s.material, s.profile);
            const QColor ink = shown == material::system
                ? group_->palette().color(QPalette::ButtonText)
                : t.text;
            const bool session = s.sample == sample_set::session;
            // Kcuckoounter's slot commands (Details, Swap, Copy, Copy all;
            // Swap shown selected as a source), or Yodau's stream-cell
            // controls (−, +, 90°, Fit, enlarge, close).
            static constexpr phrase session_text[] {
                { QT_TRANSLATE_NOOP("studio_text", "Details"),
                  QT_TRANSLATE_NOOP("studio_text", "Card details and settings"),
                  "Details" },
                { QT_TRANSLATE_NOOP("studio_text", "Swap"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Swap this slot with another"
                  ),
                  "Tauschen" },
                { QT_TRANSLATE_NOOP("studio_text", "Copy"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Copy settings from this slot"
                  ),
                  "Kopieren" },
                { QT_TRANSLATE_NOOP("studio_text", "Copy all"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Copy settings to all slots"
                  ),
                  "Alle kopieren" },
            };
            static constexpr phrase stream_text[] {
                { "−",
                  QT_TRANSLATE_NOOP("studio_text", "Make stream cell smaller"),
                  "Kleiner" },
                { "+",
                  QT_TRANSLATE_NOOP("studio_text", "Make stream cell larger"),
                  "Größer" },
                { "90°",
                  QT_TRANSLATE_NOOP("studio_text", "Rotate clockwise by 90°"),
                  "90° drehen" },
                { QT_TRANSLATE_NOOP("studio_text", "Fit"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Keep the frame's aspect ratio"
                  ),
                  "Einpassen" },
                { QT_TRANSLATE_NOOP("studio_text", "Enlarge"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Open in the focused editor view"
                  ),
                  "Vergrößern" },
                { QT_TRANSLATE_NOOP("studio_text", "Close"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Remove from the visible grid"
                  ),
                  "Schließen" },
            };
            const std::size_t count = session ? 4 : 6;
            for (std::size_t i = 0; i < actions_.size(); ++i) {
                QAction* a = actions_[i];
                a->setVisible(i < count);
                if (i >= count)
                    continue;
                a->setText(
                    (session ? session_text : stream_text)[i].in(s.length)
                );
                a->setToolTip(
                    studio_text::tr(
                        (session ? session_text : stream_text)[i].long_form
                    )
                );
                a->setEnabled(true);
                a->setCheckable(session && i < 3);
                a->setChecked(session && i == 1);
                a->setPriority(QAction::NormalPriority);
                a->setIcon({});
            }
            group_->set_compact_text(actions_[3], {});
            if (session) {
                // Placeholder glyphs; the trainer uses its theme icons.
                actions_[0]->setIcon(
                    shared_ui::qt::glyph_icon(glyph::info, ink, 14)
                );
                actions_[1]->setIcon(
                    shared_ui::qt::glyph_icon(glyph::expand, ink, 14)
                );
                actions_[2]->setIcon(
                    shared_ui::qt::glyph_icon(glyph::plus, ink, 14)
                );
                actions_[3]->setIcon(
                    shared_ui::qt::glyph_icon(glyph::plus, ink, 14)
                );
                group_->set_compact_text(actions_[3], studio_text::tr("All"));
                group_->set_primary(
                    s.actions == action_variant::pills ? actions_[0] : nullptr
                );
                group_->set_icons_visible(true);
                group_->set_orientation(
                    s.actions == action_variant::compact ? Qt::Vertical
                                                         : Qt::Horizontal
                );
                // A crowded slot moves its whole overlay to a window.
                group_->set_overflow(shared_ui::qt::action_overflow::host);
                group_->setAccessibleName(studio_text::tr("Slot actions"));
            } else {
                actions_[4]->setIcon(
                    shared_ui::qt::glyph_icon(glyph::expand, ink, 14)
                );
                actions_[5]->setIcon(
                    shared_ui::qt::glyph_icon(glyph::cross, ink, 14)
                );
                group_->set_primary(nullptr);
                group_->set_icons_visible(false);
                group_->set_orientation(Qt::Horizontal);
                group_->set_overflow(shared_ui::qt::action_overflow::menu);
                group_->setAccessibleName(
                    studio_text::tr("Stream cell actions")
                );
            }
            group_->set_presentation(s.material, s.profile);
            group_->set_variant(s.actions);
            group_->setEnabled(s.state != scenario_state::disabled);
        }

        [[nodiscard]] QList<check> checks(const scenario& s) const override {
            QList<check> out;
            const material_tokens t = tokens_of(s, group_.get());
            const material shown = group_->presentation_material();
            if (shown == material::system)
                out.append(
                    { studio_text::tr(
                          "System: platform buttons, no style sheet"
                      ),
                      chip_kind::info }
                );
            else {
                const QColor ground
                    = group_->variant() == action_variant::labelled
                        && shown == material::felt
                    ? t.panel
                    : (shown == material::slate ? t.control : t.surface);
                out.append(
                    contrast_check(studio_text::tr("labels"), t.text, ground)
                );
                if (s.sample == sample_set::session)
                    out.append(contrast_check(
                        studio_text::tr("primary"), t.on_primary,
                        group_->variant() == action_variant::pills
                                && shown == material::felt
                            ? t.card
                            : t.primary
                    ));
            }
            const qsizetype hidden = group_->overflow_actions().size();
            const int total = s.sample == sample_set::session ? 4 : 6;
            if (hidden > 0)
                out.append(
                    { studio_text::tr(
                          "All %1 actions reachable · %n in More actions",
                          nullptr, static_cast<int>(hidden)
                    )
                          .arg(total) }
                );
            else
                out.append(
                    { studio_text::tr("All %1 actions shown at %2 px")
                          .arg(total)
                          .arg(s.available_width()) }
                );
            if (s.sample == sample_set::session)
                out.append(
                    { studio_text::tr(
                          "No menu overflow: a crowded slot opens its whole "
                          "overlay in a window (host fallback)"
                      ),
                      chip_kind::info }
                );
            out.append(
                { studio_text::tr("Focus order follows the buttons (Tab)") }
            );
            if (group_->variant() == action_variant::compact)
                out.append(
                    { studio_text::tr(
                        "Icon-only buttons show their description on "
                        "keyboard focus"
                    ) }
                );
            out.append(
                { studio_text::tr(
                      "Enablement and shortcuts stay with the host"
                  ),
                  chip_kind::info }
            );
            if (group_->variant() != s.actions)
                out.append(
                    { studio_text::tr(
                          "Pills are a kit form — System keeps native "
                          "labelled buttons"
                      ),
                      chip_kind::info }
                );
            if (s.profile == platform_profile::android)
                out.append(
                    { studio_text::tr("Touch targets 48 dp"), chip_kind::info }
                );
            return out;
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            const QWidget* first = focus_target();
            return { studio_text::tr(
                         "%1, %n button(s)", nullptr,
                         static_cast<int>(
                             group_->actions_shown().size()
                             + (group_->overflow_actions().isEmpty() ? 0 : 1)
                         )
                     )
                         .arg(role_name(group_.get())),
                     group_->accessibleName(),
                     first ? first->accessibleName().isEmpty()
                             ? dynamic_cast<const QToolButton*>(first)->text()
                             : first->accessibleName()
                           : QStringLiteral("—") };
        }

    private:
        owned<action_group> group_;
        std::array<QAction*, 6> actions_ {};
    };

    // --------------------------------------------------------------- settings

    class settings_page final : public component_page {
    public:
        settings_page()
            : session_(new settings_section)
            , stream_(new settings_section) {
            shoe_ = new toggle_switch;
            decks_ = new stepper;
            decks_->set_range(1, 12);
            decks_->set_value(6);
            strategy_ = new QComboBox;
            strategy_->addItems(
                { QStringLiteral("Hi-Lo"), QStringLiteral("KO"),
                  QStringLiteral("Omega II") }
            );
            session_->add_row(studio_text::tr("Infinite shoe"), shoe_);
            session_->add_row(studio_text::tr("Decks"), decks_);
            session_->add_row(studio_text::tr("Strategy"), strategy_);
            QObject::connect(decks_, &stepper::value_changed, decks_, [this] {
                validate();
                if (changed)
                    changed();
            });

            name_ = new QLineEdit;
            line_width_ = new QComboBox;
            line_width_->addItems(
                { studio_text::tr("thin"), studio_text::tr("medium"),
                  studio_text::tr("thick") }
            );
            line_width_->setCurrentIndex(1);
            closed_ = new toggle_switch;
            stream_->add_row(studio_text::tr("Name"), name_);
            stream_->add_row(studio_text::tr("Width"), line_width_);
            stream_->add_row(studio_text::tr("Closed"), closed_);
            stream_->set_footnote(
                studio_text::tr("Advanced · response, palette")
            );
            QObject::connect(name_, &QLineEdit::textChanged, name_, [this] {
                validate();
                if (changed)
                    changed();
            });
        }

        [[nodiscard]] QString title() const override {
            return studio_text::tr("Settings section");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · settings_section");
        }

        [[nodiscard]] QString caption(const scenario& s) const override {
            return s.sample == sample_set::session
                ? studio_text::tr("Synthetic host surface · slot rules")
                : studio_text::tr("Synthetic host surface · inspector");
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal, scenario_state::focused,
                     scenario_state::disabled, scenario_state::error };
        }

        [[nodiscard]] QWidget* content() const override { return current(); }

        [[nodiscard]] QWidget* focus_target() const override {
            return current()->field(0);
        }

        void apply(const scenario& s) override {
            session_mode_ = s.sample == sample_set::session;
            settings_section* section = current();
            section->set_presentation(s.material, s.profile);
            const bool card = section->on_card();
            const material_tokens t = tokens_of(s, section);
            static constexpr phrase session_labels[] {
                { QT_TRANSLATE_NOOP("studio_text", "Infinite shoe"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Infinite shoe (reshuffle continuously)"
                  ),
                  "Endloser Schlitten" },
                { QT_TRANSLATE_NOOP("studio_text", "Decks"),
                  QT_TRANSLATE_NOOP(
                      "studio_text", "Number of decks in the shoe"
                  ),
                  "Kartendecks" },
                { QT_TRANSLATE_NOOP("studio_text", "Strategy"),
                  QT_TRANSLATE_NOOP("studio_text", "Counting strategy"),
                  "Zählstrategie" },
            };
            static constexpr phrase stream_labels[] {
                { QT_TRANSLATE_NOOP("studio_text", "Name"),
                  QT_TRANSLATE_NOOP("studio_text", "Line name"), "Name" },
                { QT_TRANSLATE_NOOP("studio_text", "Width"),
                  QT_TRANSLATE_NOOP("studio_text", "Line width"), "Breite" },
                { QT_TRANSLATE_NOOP("studio_text", "Closed"),
                  QT_TRANSLATE_NOOP("studio_text", "Closed polygon"),
                  "Geschlossen" },
            };
            for (int i = 0; i < 3; ++i) {
                const QString text
                    = (session_mode_ ? session_labels : stream_labels)[i].in(
                        s.length
                    );
                section->label(i)->setText(text);
                section->field(i)->setAccessibleName(text);
            }
            section->set_title(
                session_mode_ ? studio_text::tr("Slot 03")
                              : studio_text::tr("line profile")
            );
            for (toggle_switch* toggle : { shoe_, closed_ })
                toggle->set_presentation(s.material, s.profile, card);
            decks_->set_presentation(s.material, s.profile, card);
            const QPalette fields
                = section->presentation_material() == material::system
                ? section->palette()
                : field_palette(t, card, section->palette());
            for (QWidget* field : { static_cast<QWidget*>(strategy_),
                                    static_cast<QWidget*>(name_),
                                    static_cast<QWidget*>(line_width_) }) {
                field->setPalette(fields);
                field->setMinimumHeight(
                    s.profile == platform_profile::android ? 48 : 0
                );
            }
            shoe_->setChecked(true);
            const bool error = s.state == scenario_state::error;
            decks_->set_value(error ? 9 : 6);
            name_->setText(error ? QString() : QStringLiteral("tripwire_east"));
            section->setEnabled(s.state != scenario_state::disabled);
            validate();
        }

        [[nodiscard]] QList<check> checks(const scenario& s) const override {
            QList<check> out;
            const settings_section* section = current();
            const material_tokens t = tokens_of(s, section);
            const bool card = section->on_card();
            const QColor ground
                = card ? t.card : shared_ui::qt::flatten(t.panel, t.surface);
            out.append(contrast_check(
                studio_text::tr("labels"),
                card ? t.card_text
                     : (section->presentation_material() == material::slate
                            ? t.muted
                            : t.text),
                ground
            ));
            bool failing = false;
            for (int i = 0; i < section->row_count(); ++i)
                failing = failing || !section->row_error(i).isEmpty();
            if (failing) {
                out.append(contrast_check(
                    studio_text::tr("error"),
                    shared_ui::qt::readable_on(t.negative, ground), ground
                ));
                out.append(
                    { studio_text::tr(
                        "Host error shown as text and in the field's "
                        "accessible description"
                    ) }
                );
            }
            out.append(
                { studio_text::tr(
                    "%n field(s) labelled", nullptr, section->row_count()
                ) }
            );
            out.append(
                { studio_text::tr("Ranges and validity come from the host"),
                  chip_kind::info }
            );
            if (card)
                out.append(
                    { studio_text::tr("Felt: fields drawn on the paper card"),
                      chip_kind::info }
                );
            return out;
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            const settings_section* section = current();
            const QWidget* first = section->field(0);
            return {
                studio_text::tr(
                    "%1, %n field(s)", nullptr, section->row_count()
                )
                    .arg(role_name(const_cast<settings_section*>(section))),
                section->accessibleName(),
                first ? first->accessibleName() : QString()
            };
        }

    private:
        [[nodiscard]] settings_section* current() const {
            return session_mode_ ? session_.get() : stream_.get();
        }

        // The Studio plays the host: it owns the rules and reports violations.
        void validate() {
            session_->set_row_error(
                1,
                decks_->value() > 8
                    ? studio_text::tr("The host accepts 1–8 decks.")
                    : QString()
            );
            stream_->set_row_error(
                0,
                name_->text().trimmed().isEmpty()
                    ? studio_text::tr("A line needs a name.")
                    : QString()
            );
        }

        owned<settings_section> session_;
        owned<settings_section> stream_;
        toggle_switch* shoe_ = nullptr;
        stepper* decks_ = nullptr;
        QComboBox* strategy_ = nullptr;
        QLineEdit* name_ = nullptr;
        QComboBox* line_width_ = nullptr;
        toggle_switch* closed_ = nullptr;
        bool session_mode_ = true;
    };

    // ----------------------------------------------------------------- status

    class status_page final : public component_page {
    public:
        status_page()
            : box_(new QWidget) {
            layout_ = new flow_layout(box_.get(), 8, 8);
        }

        [[nodiscard]] QString title() const override {
            return studio_text::tr("Status feedback");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · status_badge");
        }

        [[nodiscard]] QString caption(const scenario& s) const override {
            return s.sample == sample_set::session
                ? studio_text::tr(
                      "Kcuckoounter answer outcomes · proposal (the trainer "
                      "draws its own feedback)"
                  )
                : studio_text::tr(
                      "Yodau source and delivery states · proposal (Yodau "
                      "writes them as text)"
                  );
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal, scenario_state::disabled };
        }

        [[nodiscard]] QWidget* content() const override { return box_.get(); }

        [[nodiscard]] QWidget* focus_target() const override { return nullptr; }

        void apply(const scenario& s) override {
            struct sample {
                status_kind kind;
                phrase text;
            };

            // Kcuckoounter's answer outcomes. A correct answer resumes at
            // once and shows nothing; a wrong training answer or permitted
            // skip shows the correction (YOU/WAS) with Continue; a terminal
            // wrong answer ends the deck. The badges propose a shared form
            // for the trainer's own stamp band.
            static constexpr sample session[] {
                { status_kind::negative,
                  { QT_TRANSLATE_NOOP("studio_text", "You 3 · was 4"),
                    QT_TRANSLATE_NOOP(
                        "studio_text", "You set 3; the count was 4"
                    ),
                    "Du 3 · war 4" } },
                { status_kind::neutral,
                  { QT_TRANSLATE_NOOP("studio_text", "Skipped · was 4"),
                    QT_TRANSLATE_NOOP(
                        "studio_text", "Skipped; the count was 4"
                    ),
                    "Übersprungen · war 4" } },
                { status_kind::negative,
                  { QT_TRANSLATE_NOOP("studio_text", "Deck ended · was 4"),
                    QT_TRANSLATE_NOOP(
                        "studio_text", "Wrong answer ended the deck"
                    ),
                    "Stapel beendet · war 4" } },
                { status_kind::warning,
                  { QT_TRANSLATE_NOOP("studio_text", "Paused"),
                    QT_TRANSLATE_NOOP("studio_text", "Session paused"),
                    "Pausiert" } },
            };
            // Yodau's actual source and delivery states; stale is a 3 s
            // presentation threshold, not a diagnosed failure.
            static constexpr sample stream[] {
                { status_kind::live,
                  { QT_TRANSLATE_NOOP("studio_text", "Recent · 1.2 s"),
                    QT_TRANSLATE_NOOP(
                        "studio_text", "Recent — 1.2 s since GUI delivery"
                    ),
                    "Aktuell · 1,2 s" } },
                { status_kind::warning,
                  { QT_TRANSLATE_NOOP("studio_text", "Stale · 3.4 s"),
                    QT_TRANSLATE_NOOP(
                        "studio_text", "Stale — 3.4 s since GUI delivery"
                    ),
                    "Veraltet · 3,4 s" } },
                { status_kind::progress,
                  { QT_TRANSLATE_NOOP("studio_text", "Loading media"),
                    QT_TRANSLATE_NOOP("studio_text", "Loading media"),
                    "Medien laden" } },
                { status_kind::neutral,
                  { QT_TRANSLATE_NOOP("studio_text", "Processing unavailable"),
                    QT_TRANSLATE_NOOP("studio_text", "Processing unavailable"),
                    "Verarbeitung nicht verfügbar" } },
                { status_kind::neutral,
                  { QT_TRANSLATE_NOOP("studio_text", "Inactive"),
                    QT_TRANSLATE_NOOP(
                        "studio_text", "Inactive — observations retained"
                    ),
                    "Inaktiv" } },
                { status_kind::negative,
                  { QT_TRANSLATE_NOOP("studio_text", "Source error"),
                    QT_TRANSLATE_NOOP(
                        "studio_text", "Source error: media unavailable"
                    ),
                    "Quellfehler" } },
            };
            layout_->clear();
            badges_.clear();
            const bool is_session = s.sample == sample_set::session;
            const qsizetype n
                = is_session ? std::size(session) : std::size(stream);
            for (qsizetype i = 0; i < n; ++i) {
                const sample& item = is_session ? session[i] : stream[i];
                auto* badge = new status_badge(
                    item.kind, item.text.in(s.length), box_.get()
                );
                badge->set_presentation(s.material, s.profile);
                layout_->addWidget(badge);
                badge->show();
                badges_.append(badge);
            }
            box_->setEnabled(s.state != scenario_state::disabled);
            box_->setLayoutDirection(s.direction);
            layout_->invalidate();
        }

        [[nodiscard]] QList<check> checks(const scenario& s) const override {
            QList<check> out;
            qreal worst = 21;
            for (const status_badge* badge : badges_) {
                const auto c = shared_ui::qt::status_colors_for(
                    badge->kind(), badge->tokens()
                );
                worst = std::min(
                    worst, shared_ui::qt::contrast_ratio(c.ink, c.fill)
                );
            }
            out.append(
                { studio_text::tr("Contrast · lowest text %1:1")
                      .arg(worst, 0, 'f', 1),
                  worst >= 4.5 ? chip_kind::ok : chip_kind::warn }
            );
            out.append(
                { studio_text::tr(
                    "Every state has text plus an icon or a dashed edge"
                ) }
            );
            out.append(
                { studio_text::tr(
                      "Outcomes are supplied by the host, never decided here"
                  ),
                  chip_kind::info }
            );
            if (s.sample == sample_set::session)
                out.append(
                    { studio_text::tr(
                          "A correct answer resumes at once: no feedback "
                          "badge exists for it"
                      ),
                      chip_kind::info }
                );
            return out;
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            return { studio_text::tr(
                         "%n static text(s)", nullptr,
                         static_cast<int>(badges_.size())
                     ),
                     studio_text::tr("each badge is named by its text"),
                     badges_.isEmpty()
                         ? QString()
                         : badges_.constFirst()->accessibleName() };
        }

    private:
        owned<QWidget> box_;
        flow_layout* layout_ = nullptr;
        QList<status_badge*> badges_;
    };

    // --------------------------------------------------------------- controls

    // The generic glyph set, drawn in the material's muted colour.
    class glyph_strip final : public QWidget {
    public:
        using QWidget::QWidget;

        void set_color(const QColor& color) {
            color_ = color;
            update();
        }

        [[nodiscard]] QSize sizeHint() const override { return { 6 * 28, 20 }; }

    protected:
        void paintEvent(QPaintEvent*) override {
            QPainter p(this);
            p.setLayoutDirection(layoutDirection());
            int x = 0;
            for (const glyph g : { glyph::chevron, glyph::check, glyph::info,
                                   glyph::plus, glyph::warning, glyph::more }) {
                const QRect box(x, 1, 18, 18);
                shared_ui::qt::paint_glyph(
                    p, g, QStyle::visualRect(layoutDirection(), rect(), box),
                    isEnabled()
                        ? color_
                        : shared_ui::qt::mix_colors(color_, Qt::gray, 0.5)
                );
                x += 28;
            }
        }

    private:
        QColor color_ = Qt::gray;
    };

    class controls_page final : public component_page {
    public:
        controls_page()
            : box_(new QWidget) {
            // Wraps, so touch-sized controls stay whole on a phone.
            auto* row = new flow_layout(box_.get(), 16, 12);
            stepper_ = new stepper(box_.get());
            size_note_ = new QLabel(box_.get());
            switch_ = new toggle_switch(box_.get());
            glyphs_ = new glyph_strip(box_.get());
            row->addWidget(stepper_);
            row->addWidget(size_note_);
            row->addWidget(switch_);
            row->addWidget(glyphs_);
        }

        [[nodiscard]] QString title() const override {
            return studio_text::tr("Stepper & switch");
        }

        [[nodiscard]] QString code_name() const override {
            return QStringLiteral("shared_ui · micro_controls");
        }

        [[nodiscard]] QString caption(const scenario&) const override {
            return studio_text::tr("Synthetic host surface · controls");
        }

        [[nodiscard]] QList<scenario_state> states() const override {
            return { scenario_state::normal, scenario_state::focused,
                     scenario_state::disabled };
        }

        [[nodiscard]] QWidget* content() const override { return box_.get(); }

        [[nodiscard]] QWidget* focus_target() const override {
            return stepper_;
        }

        void apply(const scenario& s) override {
            const material_tokens t = tokens_of(s, box_.get());
            const bool session = s.sample == sample_set::session;
            static constexpr phrase decks {
                QT_TRANSLATE_NOOP("studio_text", "Decks"),
                QT_TRANSLATE_NOOP("studio_text", "Number of decks"),
                "Kartendecks"
            };
            static constexpr phrase response {
                QT_TRANSLATE_NOOP("studio_text", "Response"),
                QT_TRANSLATE_NOOP("studio_text", "Detector response"),
                "Empfindlichkeit"
            };
            static constexpr phrase shoe {
                QT_TRANSLATE_NOOP("studio_text", "Infinite shoe"),
                QT_TRANSLATE_NOOP("studio_text", "Infinite shoe (reshuffle)"),
                "Endloser Schlitten"
            };
            static constexpr phrase closed {
                QT_TRANSLATE_NOOP("studio_text", "Closed"),
                QT_TRANSLATE_NOOP("studio_text", "Closed polygon"),
                "Geschlossen"
            };
            if (session) {
                stepper_->set_decimals(0);
                stepper_->set_range(1, 8);
                stepper_->set_step(1);
                stepper_->set_value(6);
            } else {
                stepper_->set_decimals(2);
                stepper_->set_range(0, 1);
                stepper_->set_step(0.05);
                stepper_->set_value(0.5);
            }
            stepper_->setAccessibleName(
                (session ? decks : response).in(s.length)
            );
            stepper_->set_presentation(s.material, s.profile);
            switch_->setText((session ? shoe : closed).in(s.length));
            switch_->setChecked(true);
            switch_->set_presentation(s.material, s.profile);
            QPalette text = box_->palette();
            text.setColor(QPalette::WindowText, t.text);
            text.setColor(QPalette::ButtonText, t.text);
            switch_->setPalette(
                shared_ui::qt::resolve_material(s.material, s.profile)
                        == material::system
                    ? box_->palette()
                    : text
            );
            tint(size_note_, t.muted);
            size_note_->setText(
                s.profile == platform_profile::android
                    ? studio_text::tr("touch 48 dp")
                    : studio_text::tr("desktop 26 px")
            );
            glyphs_->set_color(t.muted);
            box_->setEnabled(s.state != scenario_state::disabled);
        }

        [[nodiscard]] QList<check> checks(const scenario& s) const override {
            QList<check> out;
            const material_tokens t = tokens_of(s, box_.get());
            out.append(contrast_check(
                studio_text::tr("value"), t.text,
                shared_ui::qt::flatten(t.panel, t.surface)
            ));
            out.append(
                { s.profile == platform_profile::android
                      ? studio_text::tr(
                            "Touch targets 48 dp — a separate size, not scaled"
                        )
                      : studio_text::tr("Desktop targets 26 px") }
            );
            out.append(
                { studio_text::tr(
                      "Stepper: one tab stop · arrows, Page, Home/End"
                  ),
                  chip_kind::info }
            );
            if (shared_ui::qt::resolve_material(s.material, s.profile)
                == material::system)
                out.append(
                    { studio_text::tr(
                          "System switch is the platform check box"
                      ),
                      chip_kind::info }
                );
            out.append(
                { studio_text::tr(
                      "Bounds come from the host; the ends disable at the "
                      "limits"
                  ),
                  chip_kind::info }
            );
            return out;
        }

        [[nodiscard]] accessibility_summary accessibility() const override {
            return { role_name(stepper_) + studio_text::tr(" + ")
                         + role_name(switch_),
                     stepper_->accessibleName(),
                     studio_text::tr("value %1").arg(stepper_->text()) };
        }

    private:
        owned<QWidget> box_;
        stepper* stepper_ = nullptr;
        QLabel* size_note_ = nullptr;
        toggle_switch* switch_ = nullptr;
        glyph_strip* glyphs_ = nullptr;
    };
} // namespace

std::unique_ptr<component_page> make_action_page() {
    return std::make_unique<action_page>();
}

std::unique_ptr<component_page> make_settings_page() {
    return std::make_unique<settings_page>();
}

std::unique_ptr<component_page> make_status_page() {
    return std::make_unique<status_page>();
}

std::unique_ptr<component_page> make_controls_page() {
    return std::make_unique<controls_page>();
}
} // namespace studio
