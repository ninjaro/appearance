#include "shared_ui/qt/appearance_model.hpp"

#include <algorithm>

namespace shared_ui::qt {
QString preference_scope(const platform_profile profile) {
    switch (profile) {
    case platform_profile::desktop_kde:
        return QStringLiteral("desktop-kde");
    case platform_profile::android:
        return QStringLiteral("android");
    case platform_profile::desktop_qt:
        break;
    }
    return QStringLiteral("desktop-qt");
}

QVariantMap to_variant(const appearance_state& state) {
    QVariantMap overrides;
    for (auto it = state.overrides.cbegin(); it != state.overrides.cend(); ++it)
        overrides.insert(it.key(), it.value());
    return { { QStringLiteral("preset"), state.preset },
             { QStringLiteral("overrides"), overrides } };
}

appearance_state from_variant(const QVariant& value) {
    appearance_state state;
    const QVariantMap map = value.toMap();
    const QVariant preset = map.value(QStringLiteral("preset"));
    if (preset.typeId() == QMetaType::QString)
        state.preset = preset.toString();
    const QVariantMap overrides
        = map.value(QStringLiteral("overrides")).toMap();
    for (auto it = overrides.cbegin(); it != overrides.cend(); ++it)
        if (it.value().typeId() == QMetaType::QString && !it.key().isEmpty())
            state.overrides.insert(it.key(), it.value().toString());
    return state;
}

appearance_model::appearance_model(QObject* parent)
    : QObject(parent) { }

void appearance_model::set_families(const QList<component_family>& families) {
    families_ = families;
    emit changed();
}

const component_family* appearance_model::family(const QString& id) const {
    for (const component_family& f : families_)
        if (f.id == id)
            return &f;
    return nullptr;
}

void appearance_model::set_family_state(
    const QString& id, const bool available, const QString& unavailable_reason,
    const bool visible, const QString& visibility
) {
    for (component_family& f : families_)
        if (f.id == id) {
            f.available = available;
            f.unavailable_reason = unavailable_reason;
            f.visible = visible;
            f.visibility = visibility;
            emit changed();
            return;
        }
}

void appearance_model::set_presets(const QList<appearance_preset>& presets) {
    presets_ = presets;
    emit changed();
}

void appearance_model::load(const appearance_state& saved) {
    state_ = saved;
    saved_ = saved;
    last_change_.reset();
    before_change_.reset();
    emit changed();
}

const appearance_preset*
appearance_model::preset_info(const QString& id) const {
    for (const appearance_preset& p : presets_)
        if (p.id == id)
            return &p;
    return nullptr;
}

void appearance_model::set_presentation(
    const material fallback, const platform_profile profile
) {
    if (fallback_material_ == fallback && profile_ == profile)
        return;
    fallback_material_ = fallback;
    profile_ = profile;
    emit changed();
}

material appearance_model::material_for(
    const appearance_preset* p, const bool overrides
) const {
    for (const auto& f : families_) {
        if (f.role != family_role::material)
            continue;
        const QString requested
            = overrides ? state_.overrides.value(f.id) : QString();
        const QString choice = p ? p->choices.value(f.id) : QString();
        for (const auto& id : { requested, choice }) {
            const auto value = material_from_id(id);
            if (value && offers_on(f.id, id, *value))
                return *value;
        }
    }
    return resolve_material(fallback_material_, profile_);
}

material appearance_model::presentation_material() const {
    return material_for(preset_info(preset()), true);
}

bool appearance_model::offers_on(
    const QString& family_id, const QString& option, const material value
) const {
    const auto* f = family(family_id);
    if (!f)
        return false;
    for (const auto& o : f->options) {
        if (o.id != option)
            continue;
        const auto shown = f->role == family_role::material
            ? material_from_id(option)
            : std::optional<material>(value);
        return shown && o.support.allows(*shown, profile_);
    }
    return false;
}

bool appearance_model::preset_available(const QString& id) const {
    const auto* p = preset_info(id);
    if (!p)
        return false;
    const material shown = material_for(p, false);
    return std::ranges::all_of(families_, [&](const auto& f) {
        const QString choice = p->choices.value(f.id);
        return !f.available || choice.isEmpty()
            || offers_on(f.id, choice, shown);
    });
}

QString appearance_model::preset() const {
    if (preset_available(state_.preset))
        return state_.preset;
    for (const auto& p : presets_)
        if (preset_available(p.id))
            return p.id;
    return {};
}

bool appearance_model::offers(
    const QString& family_id, const QString& option
) const {
    return offers_on(family_id, option, presentation_material());
}

bool appearance_model::option_available(
    const QString& family_id, const QString& option
) const {
    const auto* f = family(family_id);
    return f && f->available && offers(family_id, option);
}

bool appearance_model::choose_preset(const QString& id) {
    if (!preset_available(id))
        return false;
    preset_change change { preset(), id, {} };
    QHash<QString, QString> kept = state_.overrides;
    for (const auto& f : families_)
        if (option_available(f.id, state_.overrides.value(f.id))) {
            change.cleared.append(f.label);
            kept.remove(f.id);
        }
    before_change_ = state_;
    // Unknown and temporarily unavailable choices are retained, including
    // known families. An explicit choice can replace them; a reset cannot.
    state_.preset = id;
    state_.overrides = kept;
    last_change_ = change;
    emit changed();
    return true;
}

bool appearance_model::undo_preset() {
    if (!before_change_)
        return false;
    state_ = *before_change_;
    before_change_.reset();
    last_change_.reset();
    emit changed();
    return true;
}

QString appearance_model::preset_default(const QString& family_id) const {
    const component_family* f = family(family_id);
    if (!f || f->options.isEmpty())
        return {};
    if (const appearance_preset* p = preset_info(preset())) {
        const QString choice = p->choices.value(family_id);
        if (offers(family_id, choice))
            return choice;
    }
    for (const auto& option : f->options)
        if (offers(family_id, option.id))
            return option.id;
    return {};
}

QString appearance_model::effective(const QString& family_id) const {
    QString chosen = state_.overrides.value(family_id);
    if (!chosen.isEmpty() && offers(family_id, chosen))
        return chosen;
    return preset_default(family_id);
}

bool appearance_model::is_override(const QString& family_id) const {
    return family(family_id) && state_.overrides.contains(family_id);
}

bool appearance_model::set_override(
    const QString& family_id, const QString& option
) {
    const component_family* f = family(family_id);
    if (!f || !f->available || !offers(family_id, option))
        return false;
    state_.overrides.insert(family_id, option);
    last_change_.reset();
    before_change_.reset();
    emit changed();
    return true;
}

void appearance_model::clear_override(const QString& family_id) {
    const auto* f = family(family_id);
    if (f && f->available && state_.overrides.remove(family_id) > 0)
        emit changed();
}

void appearance_model::reset_overrides() {
    bool any = false;
    for (const component_family& f : families_)
        if (option_available(f.id, state_.overrides.value(f.id)))
            any = state_.overrides.remove(f.id) > 0 || any;
    if (any)
        emit changed();
}

int appearance_model::override_count() const {
    return static_cast<int>(std::count_if(
        families_.begin(), families_.end(), [this](const component_family& f) {
            return state_.overrides.contains(f.id);
        }
    ));
}

QList<appearance_fallback> appearance_model::fallbacks() const {
    QList<appearance_fallback> out;
    if ((!state_.preset.isEmpty() || !presets_.isEmpty())
        && !preset_available(state_.preset))
        out.append({ {}, state_.preset, preset() });
    for (const component_family& f : families_) {
        const QString chosen = state_.overrides.value(f.id);
        if (state_.overrides.contains(f.id) && !offers(f.id, chosen))
            out.append({ f.id, chosen, effective(f.id) });
    }
    return out;
}

void appearance_model::mark_saved() { mark_saved(state_); }

void appearance_model::mark_saved(const appearance_state& submitted) {
    saved_ = submitted;
    emit changed();
}

void appearance_model::revert() {
    state_ = saved_;
    last_change_.reset();
    before_change_.reset();
    emit changed();
}
} // namespace shared_ui::qt
