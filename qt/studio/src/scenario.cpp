#include "studio/scenario.hpp"

#include <QStringList>

#include <initializer_list>
#include <utility>

namespace studio {
using shared_ui::qt::action_variant;
using shared_ui::qt::material;
using shared_ui::qt::platform_profile;
using shared_ui::qt::readout_density;
using shared_ui::qt::readout_variant;

int scenario::available_width() const {
    return profile == platform_profile::android ? 360 : width;
}

namespace {
    template <typename Enum>
    bool parse_enum(
        const QString& value,
        std::initializer_list<std::pair<const char*, Enum>> map, Enum& out
    ) {
        for (const auto& [name, e] : map)
            if (value == QLatin1String(name)) {
                out = e;
                return true;
            }
        return false;
    }
} // namespace

scenario parse_scenario(const QString& text, scenario base, QString* error) {
    QStringList problems;
    for (const QString& pair : text.split(u',', Qt::SkipEmptyParts)) {
        const qsizetype eq = pair.indexOf(u'=');
        const QString key = pair.left(eq).trimmed();
        const QString value = eq < 0 ? QString() : pair.mid(eq + 1).trimmed();
        bool ok = false;
        if (key == QLatin1String("component"))
            ok = parse_enum<component_kind>(
                value,
                { { "readout", component_kind::readout },
                  { "actions", component_kind::actions },
                  { "settings", component_kind::settings },
                  { "status", component_kind::status },
                  { "controls", component_kind::controls },
                  { "editor", component_kind::editor },
                  { "phone", component_kind::phone_kit },
                  { "forms", component_kind::phone_forms } },
                base.component
            );
        else if (key == QLatin1String("profile"))
            ok = parse_enum<platform_profile>(
                value,
                { { "qt", platform_profile::desktop_qt },
                  { "kde", platform_profile::desktop_kde },
                  { "android", platform_profile::android } },
                base.profile
            );
        else if (key == QLatin1String("material"))
            ok = parse_enum<material>(
                value,
                { { "system", material::system },
                  { "felt", material::felt },
                  { "slate", material::slate },
                  { "graphite", material::graphite } },
                base.material
            );
        else if (key == QLatin1String("variant"))
            ok = parse_enum<readout_variant>(
                value,
                { { "strip", readout_variant::strip },
                  { "tiles", readout_variant::tiles },
                  { "list", readout_variant::list } },
                base.variant
            );
        else if (key == QLatin1String("actions"))
            ok = parse_enum<action_variant>(
                value,
                { { "labelled", action_variant::labelled },
                  { "pills", action_variant::pills },
                  { "compact", action_variant::compact } },
                base.actions
            );
        else if (key == QLatin1String("sample"))
            ok = parse_enum<sample_set>(
                value,
                { { "session", sample_set::session },
                  { "stream", sample_set::stream } },
                base.sample
            );
        else if (key == QLatin1String("state"))
            ok = parse_enum<scenario_state>(
                value,
                { { "normal", scenario_state::normal },
                  { "focused", scenario_state::focused },
                  { "disabled", scenario_state::disabled },
                  { "loading", scenario_state::loading },
                  { "stale", scenario_state::stale },
                  { "error", scenario_state::error },
                  { "empty", scenario_state::empty } },
                base.state
            );
        else if (key == QLatin1String("length"))
            ok = parse_enum<label_length>(
                value,
                { { "short", label_length::brief },
                  { "long", label_length::long_form },
                  { "german", label_length::german } },
                base.length
            );
        else if (key == QLatin1String("dir"))
            ok = parse_enum<Qt::LayoutDirection>(
                value,
                { { "ltr", Qt::LeftToRight }, { "rtl", Qt::RightToLeft } },
                base.direction
            );
        else if (key == QLatin1String("density"))
            ok = parse_enum<readout_density>(
                value,
                { { "concise", readout_density::concise },
                  { "detailed", readout_density::detailed } },
                base.density
            );
        else if (key == QLatin1String("labels"))
            ok = parse_enum<bool>(
                value, { { "on", true }, { "off", false } }, base.labels
            );
        else if (key == QLatin1String("width")) {
            const int width = value.toInt(&ok);
            ok = ok && width >= 240 && width <= 1400;
            if (ok)
                base.width = width;
        }
        if (!ok)
            problems.append(pair);
    }
    if (error)
        *error = problems.join(QStringLiteral(", "));
    return base;
}
} // namespace studio
