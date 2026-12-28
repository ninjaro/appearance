#ifndef STUDIO_SCENARIO_HPP
#define STUDIO_SCENARIO_HPP

#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/readout_group.hpp"
#include "studio/samples.hpp"

#include <QString>

namespace studio {
/// The catalogue entries the Studio can show.
enum class component_kind {
    readout,
    actions,
    settings,
    status,
    controls,
    editor,
    phone_kit,
    phone_forms
};

/// Interaction state a scenario asks the component to show. Error and empty
/// are host situations (a missing value or invalid field, no values), not
/// component modes; each page offers the states that mean something for it.
enum class scenario_state {
    normal,
    focused,
    disabled,
    loading,
    stale,
    error,
    empty
};

/// Everything the Studio varies about the current preview.
struct scenario {
    component_kind component = component_kind::readout;
    shared_ui::qt::platform_profile profile
        = shared_ui::qt::platform_profile::desktop_qt;
    shared_ui::qt::material material = shared_ui::qt::material::felt;
    shared_ui::qt::readout_variant variant
        = shared_ui::qt::readout_variant::strip;
    shared_ui::qt::action_variant actions
        = shared_ui::qt::action_variant::labelled;
    sample_set sample = sample_set::session;
    scenario_state state = scenario_state::normal;
    label_length length = label_length::brief;
    Qt::LayoutDirection direction = Qt::LeftToRight;
    int width = 760;
    bool labels = true;
    shared_ui::qt::readout_density density
        = shared_ui::qt::readout_density::concise;

    /// The surface width the profile allows: a 360 dp phone on Android.
    [[nodiscard]] int available_width() const;
};

/// Parses `key=value,key=value` (component, profile, material, variant,
/// actions, sample, state, length, dir, width, labels, density) over @p base.
/// Unknown keys or values are reported in @p error and leave the field
/// unchanged.
[[nodiscard]] scenario
parse_scenario(const QString& text, scenario base, QString* error = nullptr);
} // namespace studio

#endif // STUDIO_SCENARIO_HPP
