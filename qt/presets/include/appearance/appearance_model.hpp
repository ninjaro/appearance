#ifndef SHARED_UI_QT_APPEARANCE_MODEL_HPP
#define SHARED_UI_QT_APPEARANCE_MODEL_HPP

#include "shared_ui/qt/material.hpp"

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <optional>

namespace shared_ui::qt {
/// One presentation a component family can take, e.g. "Gold piping".
struct appearance_option {
    QString id;
    QString label;
    QString note;
    presentation_support support {};
};

enum class family_role { component, material };

/// A component the host declares configurable. Declaring it means supported;
/// the host also reports whether it is available under current constraints
/// and whether it is visible right now. Neither hides it from the editor.
struct component_family {
    QString id;
    QString label;
    QList<appearance_option> options;
    bool available = true;
    QString unavailable_reason {}; // e.g. "needs KDE profile"
    bool visible = true;
    QString visibility {}; // e.g. "On table · 4 slots", "Not shown now"
    family_role role = family_role::component; // at most one material family
};

/// A coherent, named combination of options.
struct appearance_preset {
    QString id;
    QString label;
    QString note;
    QHash<QString, QString> choices; // family id → option id
};

/// What a host stores: the preset and the explicit departures from it.
struct appearance_state {
    QString preset;
    QHash<QString, QString> overrides;

    friend bool operator==(const appearance_state&, const appearance_state&)
        = default;
};

/// A saved choice this host or version does not offer, and what is shown
/// instead. The saved value is kept until the user picks another.
struct appearance_fallback {
    QString family; // empty for the preset itself
    QString saved;
    QString shown;
};

/// The last preset change, so it can be reported and undone.
struct preset_change {
    QString from;
    QString to;
    QStringList cleared; // labels of the overrides it cleared
};

/// Where a host keeps the preferences of @p profile: desktop Qt, desktop KDE
/// and Android never share a selection.
[[nodiscard]] QString preference_scope(platform_profile profile);

/// @p state as plain values for the host's own storage, and back. Reading
/// ignores entries of the wrong type instead of failing, and keeps entries it
/// does not know so another supported host or profile can still use them.
[[nodiscard]] QVariantMap to_variant(const appearance_state& state);
[[nodiscard]] appearance_state from_variant(const QVariant& value);

/// Presets, overrides and their editing lifecycle for one host and profile.
/// The host declares families and presets, loads and stores the state, and
/// decides what applying a choice does; the model resolves effective choices,
/// tracks unsaved edits and degrades unknown saved values predictably.
class appearance_model final : public QObject {
    Q_OBJECT
public:
    explicit appearance_model(QObject* parent = nullptr);

    void set_families(const QList<component_family>& families);

    [[nodiscard]] const QList<component_family>& families() const {
        return families_;
    }

    [[nodiscard]] const component_family* family(const QString& id) const;
    /// Updates what the host reports right now; choices are unaffected.
    void set_family_state(
        const QString& id, bool available, const QString& unavailable_reason,
        bool visible, const QString& visibility
    );

    /// Changes resolution constraints without rewriting saved or edited
    /// choices.
    void set_presentation(material fallback, platform_profile profile);
    [[nodiscard]] material presentation_material() const;

    [[nodiscard]] platform_profile profile() const { return profile_; }

    [[nodiscard]] bool
    option_available(const QString& family, const QString& option) const;
    [[nodiscard]] bool preset_available(const QString& id) const;

    void set_presets(const QList<appearance_preset>& presets);

    [[nodiscard]] const QList<appearance_preset>& presets() const {
        return presets_;
    }

    /// Loads the host's stored state as saved and current. Unknown values are
    /// kept and reported by fallbacks().
    void load(const appearance_state& saved);

    [[nodiscard]] const appearance_state& state() const { return state_; }

    [[nodiscard]] const appearance_state& saved() const { return saved_; }

    /// The preset in effect: the chosen one if compatible, else the first
    /// compatible preset.
    [[nodiscard]] QString preset() const;
    [[nodiscard]] const appearance_preset* preset_info(const QString& id) const;
    /// Chooses compatible @p id and clears available recognized overrides;
    /// undo_preset() restores both.
    bool choose_preset(const QString& id);

    [[nodiscard]] std::optional<preset_change> last_preset_change() const {
        return last_change_;
    }

    bool undo_preset();

    /// The option in effect for @p family: an offered override, else the
    /// preset's choice, else the family's first compatible option.
    [[nodiscard]] QString effective(const QString& family) const;
    /// The option the preset alone would give @p family.
    [[nodiscard]] QString preset_default(const QString& family) const;
    [[nodiscard]] bool is_override(const QString& family) const;
    /// Refused for families the host declared unavailable or does not declare.
    bool set_override(const QString& family, const QString& option);
    void clear_override(const QString& family);
    void reset_overrides();
    /// Overrides of declared families; kept entries of other families do not
    /// count.
    [[nodiscard]] int override_count() const;

    [[nodiscard]] QList<appearance_fallback> fallbacks() const;

    [[nodiscard]] bool dirty() const { return state_ != saved_; }

    /// The host stored state() successfully.
    void mark_saved();
    /// Acknowledges exactly the submitted snapshot; later edits stay dirty.
    void mark_saved(const appearance_state& submitted);
    /// Cancel: back to the saved state.
    void revert();

signals:
    void changed();

private:
    [[nodiscard]] bool
    offers(const QString& family, const QString& option) const;

    [[nodiscard]] material
    material_for(const appearance_preset* preset, bool overrides) const;
    [[nodiscard]] bool offers_on(
        const QString& family, const QString& option, material value
    ) const;
    material fallback_material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    QList<component_family> families_;
    QList<appearance_preset> presets_;
    appearance_state state_;
    appearance_state saved_;
    std::optional<preset_change> last_change_;
    std::optional<appearance_state> before_change_;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_APPEARANCE_MODEL_HPP
