#ifndef SHARED_UI_QT_MATERIAL_HPP
#define SHARED_UI_QT_MATERIAL_HPP

#include <QColor>
#include <QList>
#include <QPalette>
#include <QString>

#include <optional>

namespace shared_ui::qt {
/// The presentation target a component is drawn for. Desktop Qt and KDE share
/// desktop sizes; Android has its own materials, variants and touch sizes.
enum class platform_profile { desktop_qt, desktop_kde, android };

/// Visual language of shared components. System follows the platform palette
/// and fonts (Android adds scoped touch geometry only); Felt, Slate and
/// Graphite are the materials Kcuckoounter, Yodau and Chess developed. On
/// phones the three share one dark kit and differ in ground and accent.
enum class material {
    system,
    felt,
    slate,
    graphite,
    midnight,
    parchment,
    classic_red,
    classic_green,
    classic_blue,
    night
};

/// Empty constraints mean all supported values. Components and editors share
/// these constraints; visibility is a separate host concern.
struct presentation_support {
    QList<platform_profile> profiles;
    QList<material> materials;
    [[nodiscard]] bool allows(material value, platform_profile profile) const;
};

[[nodiscard]] QString material_id(material value);
[[nodiscard]] std::optional<material> material_from_id(const QString& id);

/// Optional host surface colour, e.g. the user's table colour. Presentation
/// only.
struct material_context {
    QColor felt_surface;
    /// A host-owned, coloured overlay in otherwise Native presentation.
    QColor overlay_surface = {};
    QColor overlay_text = {};
    QColor overlay_input = {};
};

/// What one material gives shared components to draw with.
struct material_tokens {
    QColor window; // opaque window chrome, distinct from the host surface
    QColor inset;
    QColor separator;
    QColor quiet; // small, secondary decorative captions
    QColor success_fill;
    QColor negative_fill;
    QColor toolbar;
    QColor canvas;
    QColor raised;
    QColor selection;
    QColor surface; // host surface behind components
    QColor panel; // component background
    QColor line; // borders and separators
    QColor text;
    QColor muted; // captions, labels and units
    QColor accent; // accent-toned values; plain text where none
    QColor focus;
    QColor negative;
    QColor warning;
    QColor positive;
    QColor primary; // fill of the one emphasised command
    QColor on_primary; // text on primary
    QColor active; // on-state of switches
    QColor control; // button face
    QColor control_line; // button edge
    QColor disabled_text;
    QColor card; // raised card (Felt's paper)
    QColor card_recess; // recessed groups and preview trays on a card
    QColor card_text;
    QColor card_muted;
    QString font_family;
    QString mono_family;
    int radius = 3;
};

/// Materials offered on @p profile, System first. Without a provider only
/// System is offered.
[[nodiscard]] QList<material> materials_for(platform_profile profile);

[[nodiscard]] bool material_available(material value, platform_profile profile);

/// @p requested where @p profile offers it, else System. Saved choices that a
/// profile does not offer degrade to System rather than drawing a foreign kit.
[[nodiscard]] material
resolve_material(material requested, platform_profile profile);

/// Tokens of @p value on @p profile. System derives its colours from
/// @p palette and its faces from the platform; the kits use their own and the
/// families registered by register_material_fonts, falling back to the
/// platform's.
[[nodiscard]] material_tokens tokens_for(
    material value, platform_profile profile, const QPalette& palette,
    const material_context& context = {}
);

/// Type and spacing factor: 1.25 on Android, 1 on desktop.
[[nodiscard]] qreal type_scale(platform_profile profile);

/// Registers the Felt and Slate faces found in @p directory (the package's
/// `assets/sets/fonts`). Missing files are skipped. GUI thread only.
void register_material_fonts(const QString& directory = {});

/// Shared provider data only: same-prefix install or platform data locations.
/// Empty means unavailable; hosts need not duplicate material assets.
[[nodiscard]] QString material_resource_path(const QString& relative);

/// WCAG 2 contrast ratio of two opaque colours, 1 to 21.
[[nodiscard]] qreal contrast_ratio(const QColor& a, const QColor& b);

/// @p color moved towards black or white until it reaches @p minimum contrast
/// on @p ground, e.g. Felt's pale error colour on its paper card.
[[nodiscard]] QColor
readable_on(const QColor& color, const QColor& ground, qreal minimum = 4.5);

/// @p over composited onto opaque @p under.
[[nodiscard]] QColor flatten(const QColor& over, const QColor& under);
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_MATERIAL_HPP
