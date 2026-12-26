#include "studio/studio_window.hpp"

#include "shared_ui/qt/flow_layout.hpp"
#include "studio/widgets.hpp"

#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QScrollArea>
#include <QSlider>
#include <QSplitter>
#include <QTimer>
#include <QVBoxLayout>

#include <utility>

namespace studio {
using shared_ui::qt::flow_layout;
using shared_ui::qt::material;
using shared_ui::qt::platform_profile;
using shared_ui::qt::readout_density;

namespace {
    constexpr int component_role = Qt::UserRole + 1;

    constexpr scenario_state all_states[] {
        scenario_state::normal,   scenario_state::focused,
        scenario_state::disabled, scenario_state::loading,
        scenario_state::stale,    scenario_state::error,
        scenario_state::empty,
    };
} // namespace

studio_window::studio_window(QWidget* parent)
    : QMainWindow(parent) {
    pages_[component_kind::readout] = make_readout_page();
    pages_[component_kind::actions] = make_action_page();
    pages_[component_kind::settings] = make_settings_page();
    pages_[component_kind::status] = make_status_page();
    pages_[component_kind::controls] = make_controls_page();
    pages_[component_kind::editor] = make_editor_page();
    pages_[component_kind::phone_kit] = make_phone_kit_page();
    pages_[component_kind::phone_forms] = make_phone_forms_page();
    for (auto& [kind, page] : pages_)
        page->changed = [this] {
            if (!applying_) {
                if (const auto value = this->page()->selected_material()) {
                    scenario_.material = *value;
                    materials_->set_current(static_cast<int>(*value));
                }
                update_checks();
            }
        };

    setWindowTitle(tr("Appearance Studio"));
    auto* central = new QWidget(this);
    auto* column = new QVBoxLayout(central);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(build_toolbar());

    auto* splitter = new QSplitter(Qt::Horizontal, central);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(build_catalogue());
    splitter->addWidget(build_stage());
    splitter->addWidget(build_inspector());
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setStretchFactor(2, 0);
    splitter->setSizes({ 240, 860, 300 });
    column->addWidget(splitter, 1);
    setCentralWidget(central);
    apply();
}

// Pages delete their widgets first, detaching them from the surface.
studio_window::~studio_window() { pages_.clear(); }

component_page* studio_window::page() const {
    return pages_.at(scenario_.component).get();
}

void studio_window::set_scenario(const scenario& value) {
    scenario_ = value;
    apply();
}

QWidget* studio_window::build_toolbar() {
    auto* bar = new QWidget(this);
    auto* flow = new flow_layout(bar, 22, 10);
    flow->setContentsMargins(16, 8, 16, 8);

    const auto group = [bar](QWidget* first, QWidget* second) {
        auto* box = new QWidget(bar);
        auto* row = new QHBoxLayout(box);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(8);
        first->setParent(box);
        second->setParent(box);
        row->addWidget(first);
        row->addWidget(second);
        return box;
    };

    auto* title = new QLabel(tr("Appearance Studio"), bar);
    title->setFont(scaled(title->font(), 1.08, 700));
    flow->addWidget(
        group(title, muted_label(tr("standalone · no host loaded"), bar))
    );

    profiles_ = new segmented(bar);
    profiles_->add(
        static_cast<int>(platform_profile::desktop_qt), tr("Desktop Qt")
    );
    profiles_->add(
        static_cast<int>(platform_profile::desktop_kde), tr("Desktop KDE")
    );
    profiles_->add(
        static_cast<int>(platform_profile::android), tr("Android (simulated)")
    );
    profiles_->on_pick([this](int id) {
        scenario_.profile = static_cast<platform_profile>(id);
        apply();
    });
    flow->addWidget(group(muted_label(tr("Platform profile"), bar), profiles_));

    materials_ = new segmented(bar);
    materials_->add(static_cast<int>(material::system), tr("System"));
    materials_->add(static_cast<int>(material::felt), tr("Felt"));
    materials_->add(static_cast<int>(material::slate), tr("Slate"));
    materials_->add(static_cast<int>(material::graphite), tr("Graphite"));
    materials_->on_pick([this](int id) {
        scenario_.material = static_cast<material>(id);
        apply();
    });
    flow->addWidget(group(muted_label(tr("Material"), bar), materials_));

    samples_ = new segmented(bar);
    samples_->add(static_cast<int>(sample_set::session), tr("Session"));
    samples_->add(static_cast<int>(sample_set::stream), tr("Stream"));
    samples_->on_pick([this](int id) {
        scenario_.sample = static_cast<sample_set>(id);
        apply();
    });
    flow->addWidget(group(muted_label(tr("Sample host"), bar), samples_));
    return bar;
}

QWidget* studio_window::build_catalogue() {
    catalogue_ = new QListWidget(this);
    catalogue_->setAccessibleName(tr("Component catalogue"));
    catalogue_->setWordWrap(true);
    catalogue_->setMinimumWidth(200);
    catalogue_->setSpacing(2);

    const auto section = [this](const QString& text) {
        auto* item = new QListWidgetItem(text, catalogue_);
        QFont font = scaled(catalogue_->font(), 0.85, 600);
        font.setCapitalization(QFont::AllUppercase);
        item->setFont(font);
        item->setFlags(Qt::NoItemFlags);
    };
    const auto entry = [this](const QString& title, const QString& note) {
        return new QListWidgetItem(title + u'\n' + note, catalogue_);
    };
    const auto built = [&](const component_kind kind, const QString& title,
                           const QString& note) {
        QListWidgetItem* item = entry(title, note);
        item->setData(component_role, static_cast<int>(kind));
    };

    section(tr("Implemented"));
    built(
        component_kind::readout, tr("Readout group"),
        tr("in use: Yodau Processing readout · proposal: Kcuckoounter HUD")
    );
    built(
        component_kind::actions, tr("Action group"),
        tr("in use: Kcuckoounter slot actions · proposal: Yodau cell controls")
    );
    built(
        component_kind::settings, tr("Settings section"),
        tr("proposal: slot settings card · Yodau inspector · Chess options")
    );
    built(
        component_kind::status, tr("Status feedback"),
        tr("proposal: answer outcomes · stream states")
    );
    built(
        component_kind::controls, tr("Stepper & switch"),
        tr("micro-controls · desktop and touch sizes")
    );
    built(
        component_kind::phone_kit, tr("Phone kit"),
        tr("in use: Kcuckoounter, Chess and Yodau phones")
    );
    built(
        component_kind::phone_forms, tr("Phone forms"),
        tr("in use: Yodau's stream, line and log forms")
    );
    section(tr("Host-integrated"));
    built(
        component_kind::editor, tr("Appearance editor"),
        tr("stand-in hosts with the real families")
    );
    section(tr("Proposals · no consumer"));
    for (const auto& [title, note] :
         { std::pair { tr("Transfer progress"), tr("Share, planned") },
           std::pair { tr("Event ribbon"), tr("Yodau, research") } }) {
        QListWidgetItem* item = entry(title, note);
        item->setFlags(Qt::NoItemFlags);
        item->setToolTip(tr("Listed, not built. Not selectable."));
    }
    connect(
        catalogue_, &QListWidget::currentItemChanged, this,
        [this](QListWidgetItem* item) {
            if (applying_ || !item || !item->data(component_role).isValid())
                return;
            scenario_.component = static_cast<component_kind>(
                item->data(component_role).toInt()
            );
            apply();
        }
    );
    return catalogue_;
}

QWidget* studio_window::build_stage() {
    auto* stage = new QWidget(this);
    auto* column = new QVBoxLayout(stage);
    column->setContentsMargins(22, 18, 22, 18);
    column->setSpacing(14);

    auto* header = new QHBoxLayout;
    header->setSpacing(14);
    title_ = new QLabel(stage);
    title_->setFont(scaled(title_->font(), 1.5, 700));
    code_name_ = muted_label({}, stage);
    code_name_->setFont(mono(12));
    profile_note_ = muted_label({}, stage);
    header->addWidget(title_, 0, Qt::AlignBaseline);
    header->addWidget(code_name_, 0, Qt::AlignBaseline);
    header->addStretch(1);
    header->addWidget(profile_note_, 0, Qt::AlignBaseline);
    column->addLayout(header);

    variants_ = new segmented(stage, 0, true);
    variants_->setAccessibleName(tr("Variant"));
    variants_->on_pick([this](int id) {
        page()->pick_variant(scenario_, id);
        apply();
    });
    column->addWidget(variants_, 0, Qt::AlignLeft);

    auto* scroll = new QScrollArea(stage);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* canvas = new preview_canvas(scroll);
    auto* inner = new QVBoxLayout(canvas);
    inner->setContentsMargins(28, 28, 28, 28);
    inner->setSpacing(12);
    stage_caption_ = new QLabel(canvas);
    stage_caption_->setFont(mono(11.5));
    tint(stage_caption_, QColor(0x3d, 0x42, 0x47));
    inner->addLayout(centred(stage_caption_));

    simulation_banner_ = new QLabel(
        tr("Desktop simulation of a 360 dp surface. Not Android acceptance — "
           "run the Studio on a device for that."),
        canvas
    );
    simulation_banner_->setWordWrap(true);
    // A fixed width keeps the wrapped height right under centred alignment.
    simulation_banner_->setFixedWidth(520);
    simulation_banner_->setAutoFillBackground(true);
    simulation_banner_->setMargin(6);
    {
        QPalette palette = simulation_banner_->palette();
        palette.setColor(QPalette::Window, QColor(0xff, 0xf4, 0xd6));
        palette.setColor(QPalette::WindowText, QColor(0x5a, 0x43, 0x00));
        simulation_banner_->setPalette(palette);
    }
    inner->addLayout(centred(simulation_banner_));

    frame_ = new device_frame(canvas);
    surface_ = new host_surface(frame_);
    frame_->layout()->addWidget(surface_);
    inner->addLayout(centred(frame_));
    inner->addStretch(1);
    scroll->setWidget(canvas);
    scroll->setMinimumHeight(420);
    column->addWidget(scroll, 1);

    checks_ = new QWidget(stage);
    checks_->setAccessibleName(tr("Studio checks"));
    checks_layout_ = new flow_layout(checks_, 8, 8);
    column->addWidget(checks_);
    return stage;
}

QWidget* studio_window::build_inspector() {
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setMinimumWidth(260);
    scroll->setAccessibleName(tr("Scenario"));
    auto* panel = new QWidget(scroll);
    auto* column = new QVBoxLayout(panel);
    column->setContentsMargins(16, 16, 16, 16);
    column->setSpacing(8);

    column->addWidget(heading(tr("State"), panel));
    states_ = new segmented(panel, 2);
    for (const scenario_state state : all_states) {
        const char* label = "Normal";
        switch (state) {
        case scenario_state::normal:
            break;
        case scenario_state::focused:
            label = "Focused";
            break;
        case scenario_state::disabled:
            label = "Disabled";
            break;
        case scenario_state::loading:
            label = "Loading";
            break;
        case scenario_state::stale:
            label = "Stale";
            break;
        case scenario_state::error:
            label = "Error";
            break;
        case scenario_state::empty:
            label = "Empty";
            break;
        }
        states_->add(static_cast<int>(state), tr(label));
    }
    states_->on_pick([this](int id) {
        scenario_.state = static_cast<scenario_state>(id);
        apply();
    });
    column->addWidget(states_);
    column->addSpacing(10);

    column->addWidget(heading(tr("Content"), panel));
    column->addWidget(muted_label(tr("Label length"), panel));
    lengths_ = new segmented(panel);
    lengths_->add(static_cast<int>(label_length::brief), tr("Short"));
    lengths_->add(static_cast<int>(label_length::long_form), tr("Long"));
    lengths_->add(static_cast<int>(label_length::german), tr("German"));
    lengths_->on_pick([this](int id) {
        scenario_.length = static_cast<label_length>(id);
        apply();
    });
    column->addWidget(lengths_, 0, Qt::AlignLeft);
    column->addWidget(muted_label(tr("Direction"), panel));
    directions_ = new segmented(panel);
    directions_->add(static_cast<int>(Qt::LeftToRight), tr("LTR"));
    directions_->add(static_cast<int>(Qt::RightToLeft), tr("RTL"));
    directions_->on_pick([this](int id) {
        scenario_.direction = static_cast<Qt::LayoutDirection>(id);
        apply();
    });
    column->addWidget(directions_, 0, Qt::AlignLeft);

    auto* width_row = new QHBoxLayout;
    auto* width_caption = muted_label(tr("Available width"), panel);
    width_label_ = new QLabel(panel);
    width_label_->setFont(mono(12));
    width_row->addWidget(width_caption);
    width_row->addStretch(1);
    width_row->addWidget(width_label_);
    column->addLayout(width_row);
    width_slider_ = new QSlider(Qt::Horizontal, panel);
    // Wide enough for the editor's three columns.
    width_slider_->setRange(240, 1400);
    width_slider_->setSingleStep(10);
    width_slider_->setPageStep(50);
    width_slider_->setAccessibleName(tr("Available width"));
    width_caption->setBuddy(width_slider_);
    connect(width_slider_, &QSlider::valueChanged, this, [this](int value) {
        const int snapped = (value + 5) / 10 * 10;
        if (applying_ || snapped == scenario_.width)
            return;
        scenario_.width = snapped;
        apply();
    });
    column->addWidget(width_slider_);
    column->addSpacing(10);

    presentation_ = new QWidget(panel);
    auto* presentation = new QVBoxLayout(presentation_);
    presentation->setContentsMargins(0, 0, 0, 0);
    presentation->setSpacing(8);
    presentation->addWidget(heading(tr("Presentation"), presentation_));
    labels_box_ = new QCheckBox(tr("Show labels"), presentation_);
    connect(labels_box_, &QCheckBox::toggled, this, [this](bool on) {
        if (applying_)
            return;
        scenario_.labels = on;
        apply();
    });
    presentation->addWidget(labels_box_);
    presentation->addWidget(muted_label(tr("Density"), presentation_));
    densities_ = new segmented(presentation_);
    densities_->add(static_cast<int>(readout_density::concise), tr("Concise"));
    densities_->add(
        static_cast<int>(readout_density::detailed), tr("Detailed")
    );
    densities_->on_pick([this](int id) {
        scenario_.density = static_cast<readout_density>(id);
        apply();
    });
    presentation->addWidget(densities_, 0, Qt::AlignLeft);
    column->addWidget(presentation_);

    auto* note = muted_label(
        tr("What exists, whether it is valid or fresh and what it does comes "
           "from the host. The Studio feeds synthetic content only."),
        panel
    );
    note->setWordWrap(true);
    note->setFont(scaled(note->font(), 0.92));
    column->addWidget(note);
    column->addSpacing(10);

    column->addWidget(heading(tr("Accessibility"), panel));
    auto* form = new QFormLayout;
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(4);
    a11y_role_ = new QLabel(panel);
    a11y_name_ = new QLabel(panel);
    a11y_first_ = new QLabel(panel);
    for (QLabel* label : { a11y_role_, a11y_name_, a11y_first_ })
        label->setWordWrap(true);
    form->addRow(muted_label(tr("Role"), panel), a11y_role_);
    form->addRow(muted_label(tr("Name"), panel), a11y_name_);
    form->addRow(muted_label(tr("First item"), panel), a11y_first_);
    column->addLayout(form);
    column->addStretch(1);
    scroll->setWidget(panel);
    return scroll;
}

void studio_window::apply() {
    applying_ = true;
    scenario& s = scenario_;
    component_page* current = page();
    const QList<scenario_state> offered = current->states();
    if (!offered.contains(s.state))
        s.state = scenario_state::normal;
    const bool android = s.profile == platform_profile::android;
    const bool kde = s.profile == platform_profile::desktop_kde;
    const material shown
        = shared_ui::qt::resolve_material(s.material, s.profile);

    for (int row = 0; row < catalogue_->count(); ++row) {
        QListWidgetItem* item = catalogue_->item(row);
        const QVariant kind = item->data(component_role);
        if (kind.isValid() && kind.toInt() == static_cast<int>(s.component))
            catalogue_->setCurrentItem(item);
    }
    profiles_->set_current(static_cast<int>(s.profile));
    materials_->set_text(
        static_cast<int>(material::system),
        kde ? tr("System · KDE") : tr("System")
    );
    materials_->set_text(
        static_cast<int>(material::felt),
        android ? tr("Night Felt") : tr("Felt")
    );
    materials_->set_current(static_cast<int>(shown));
    samples_->set_current(static_cast<int>(s.sample));

    title_->setText(current->title());
    code_name_->setText(current->code_name());
    const QList<variant_choice> choices = current->variants(s);
    if (shown_variants_for_ != s.component || !variants_rebuilt_) {
        variants_->reset();
        for (const variant_choice& choice : choices)
            variants_->add(choice.id, {});
        shown_variants_for_ = s.component;
        variants_rebuilt_ = true;
    }
    for (const variant_choice& choice : choices) {
        variants_->set_text(choice.id, choice.title + u'\n' + choice.note);
        variants_->set_available(choice.id, choice.available, choice.reason);
    }
    variants_->setVisible(!choices.isEmpty());

    for (const scenario_state state : all_states)
        states_->set_available(
            static_cast<int>(state), offered.contains(state),
            tr("Not a state of this component")
        );
    states_->set_current(static_cast<int>(s.state));
    lengths_->set_current(static_cast<int>(s.length));
    directions_->set_current(static_cast<int>(s.direction));
    densities_->set_current(static_cast<int>(s.density));
    presentation_->setVisible(current->uses_presentation());
    width_slider_->setValue(s.width);
    width_slider_->setEnabled(!android);
    width_label_->setText(
        android ? tr("360 dp (fixed)") : tr("%1 px").arg(s.width)
    );
    labels_box_->setChecked(s.labels);

    current->apply(s);
    if (!choices.isEmpty())
        variants_->set_current(current->current_variant(s));

    const int width = s.available_width();
    surface_->set_content(current->content());
    surface_->setLayoutDirection(s.direction);
    surface_->set_look(
        shared_ui::qt::tokens_for(s.material, s.profile, surface_->palette()),
        shared_ui::qt::type_scale(s.profile), android, width,
        current->caption(s)
    );
    frame_->set_android(android);
    simulation_banner_->setVisible(android);
    profile_note_->setText(
        android   ? tr("Android profile: Android-only materials and variants")
            : kde ? tr("KDE profile: real KDE integration, nothing imitated")
                  : tr("Plain Qt profile")
    );
    QString caption = material_name(shown, s.profile);
    for (const variant_choice& choice : choices)
        if (choice.id == current->current_variant(s))
            caption += u" · " + choice.title;
    stage_caption_->setText(tr("%1 · %2 px available").arg(caption).arg(width));
    applying_ = false;

    update_checks();
    if (s.state == scenario_state::focused)
        QTimer::singleShot(0, this, [this] {
            if (QWidget* target = page()->focus_target())
                target->setFocus(Qt::TabFocusReason);
        });
}

void studio_window::update_checks() {
    checks_layout_->clear();
    const scenario& s = scenario_;
    QList<check> all = page()->checks(s);
    const material shown
        = shared_ui::qt::resolve_material(s.material, s.profile);
    if (shown != s.material)
        all.append(
            { tr("Saved material not offered on this profile — System "
                 "shown"),
              chip_kind::info }
        );
    if (s.profile == platform_profile::desktop_kde && shown == material::system)
        all.append(
            running_kde()
                ? check { tr("KDE colour scheme & fonts · no style sheet "
                             "applied"),
                          chip_kind::info }
                : check { tr("Not running under KDE — System shows this "
                             "platform's palette"),
                          chip_kind::warn }
        );
    if (s.profile == platform_profile::android)
        all.append(
            { tr("Touch profile · 1.25× type and spacing"), chip_kind::info }
        );
    for (const check& c : all) {
        auto* chip = new check_chip(c.text, c.kind, checks_);
        checks_layout_->addWidget(chip);
        chip->show();
    }
    checks_layout_->invalidate();
    update_accessibility_summary();
}

void studio_window::update_accessibility_summary() {
    const accessibility_summary summary = page()->accessibility();
    a11y_role_->setText(summary.role);
    a11y_name_->setText(summary.name);
    a11y_first_->setText(summary.first);
}
} // namespace studio
