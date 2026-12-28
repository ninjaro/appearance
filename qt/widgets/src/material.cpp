#include "shared_ui/qt/material.hpp"
#include "shared_ui/qt/visual_style.hpp"

#include "shared_ui/qt/fonts.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

#include <cmath>
#include <utility>

namespace shared_ui::qt {
bool presentation_support::allows(
    const material value, const platform_profile profile
) const {
    return material_available(value, profile)
        && (profiles.isEmpty() || profiles.contains(profile))
        && (materials.isEmpty() || materials.contains(value));
}

QString material_id(const material value) {
    switch (value) {
    case material::midnight:
        return QStringLiteral("midnight");
    case material::parchment:
        return QStringLiteral("parchment");
    case material::classic_red:
        return QStringLiteral("classic_red");
    case material::classic_green:
        return QStringLiteral("classic_green");
    case material::classic_blue:
        return QStringLiteral("classic_blue");
    case material::night:
        return QStringLiteral("night");
    case material::system:
        return QStringLiteral("system");
    case material::felt:
        return QStringLiteral("felt");
    case material::slate:
        return QStringLiteral("slate");
    case material::graphite:
        return QStringLiteral("graphite");
    }
    return {};
}

std::optional<material> material_from_id(const QString& id) {
    for (const auto value : materials_for(platform_profile::desktop_qt))
        if (material_id(value) == id)
            return value;
    return std::nullopt;
}

QList<material> materials_for(const platform_profile) {
    if (!installed_decorations())
        return { material::system };
    return { material::system,       material::felt,
             material::slate,        material::graphite,
             material::midnight,     material::parchment,
             material::classic_red,  material::classic_green,
             material::classic_blue, material::night };
}

bool material_available(const material value, const platform_profile profile) {
    return materials_for(profile).contains(value);
}

material
resolve_material(const material requested, const platform_profile profile) {
    return material_available(requested, profile) ? requested
                                                  : material::system;
}

namespace {
    material_tokens system_tokens(const QPalette& palette) {
        material_tokens t;
        t.surface = palette.color(QPalette::Base);
        t.panel = palette.color(QPalette::Window);
        t.line = palette.color(QPalette::Mid);
        t.text = palette.color(QPalette::WindowText);
        // Placeholder text is often too faint for readouts; stay near the text.
        t.muted = mix_colors(t.text, t.panel, 0.3);
        t.accent = t.text;
        t.focus = palette.color(QPalette::Highlight);
        const bool dark = t.panel.lightnessF() < 0.5;
        t.negative = dark ? QColor(0xf0, 0x80, 0x70) : QColor(0xb0, 0x3a, 0x2e);
        t.warning = dark ? QColor(0xf2, 0xc1, 0x4e) : QColor(0x8a, 0x5a, 0x00);
        t.positive = dark ? QColor(0x7f, 0xd8, 0xcc) : QColor(0x1b, 0x5e, 0x35);
        t.primary = palette.color(QPalette::Highlight);
        t.on_primary = palette.color(QPalette::HighlightedText);
        t.active = t.primary;
        t.control = palette.color(QPalette::Button);
        t.control_line = t.line;
        t.disabled_text
            = palette.color(QPalette::Disabled, QPalette::WindowText);
        t.card = palette.color(QPalette::Base);
        t.card_recess = palette.color(QPalette::AlternateBase);
        t.card_text = palette.color(QPalette::Text);
        t.card_muted = t.muted;
        t.font_family
            = QFontDatabase::systemFont(QFontDatabase::GeneralFont).family();
        t.mono_family
            = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
        t.radius = 3;
        t.window = t.panel;
        t.inset = t.control;
        t.separator = t.line;
        t.quiet = t.muted;
        t.success_fill = t.positive;
        t.negative_fill = t.negative;
        t.toolbar = t.panel;
        t.canvas = t.surface;
        t.raised = t.control;
        t.selection = t.primary;
        return t;
    }

} // namespace

material_tokens tokens_for(
    const material value, const platform_profile, const QPalette& palette,
    const material_context& context
) {
    if (const auto* skin = installed_decorations();
        skin && value != material::system)
        return skin->desktop(value, context);
    return system_tokens(palette);
}

qreal type_scale(const platform_profile profile) {
    return profile == platform_profile::android ? 1.25 : 1.0;
}

QString material_resource_path(const QString& relative) {
    if (relative.startsWith(u'/') || relative.contains(QStringLiteral("..")))
        return {};
    QString embedded = QStringLiteral(":/shared_ui/") + relative;
    if (QFile::exists(embedded))
        return embedded;
    const QString suffix
        = QStringLiteral("/share/shared_ui/assets/") + relative;
    const QString local = QDir(QCoreApplication::applicationDirPath())
                              .absoluteFilePath(QStringLiteral("..") + suffix);
    if (QFile::exists(local))
        return QDir::cleanPath(local);
    return QStandardPaths::locate(
        QStandardPaths::GenericDataLocation,
        QStringLiteral("shared_ui/assets/") + relative
    );
}

void register_material_fonts(const QString& directory) {
    if (const auto* skin = installed_decorations())
        skin->fonts(directory);
}

namespace {
    qreal luminance(const QColor& color) {
        const auto channel = [](const float value) {
            const qreal c = value;
            return c <= 0.04045 ? c / 12.92
                                : std::pow((c + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF())
            + 0.0722 * channel(color.blueF());
    }
} // namespace

qreal contrast_ratio(const QColor& a, const QColor& b) {
    qreal lighter = luminance(a);
    qreal darker = luminance(b);
    if (lighter < darker)
        std::swap(lighter, darker);
    return (lighter + 0.05) / (darker + 0.05);
}

QColor
readable_on(const QColor& color, const QColor& ground, const qreal minimum) {
    const QColor target
        = ground.lightnessF() < 0.5 ? QColor(Qt::white) : QColor(Qt::black);
    QColor result = flatten(color, ground);
    for (int step = 1; step <= 20 && contrast_ratio(result, ground) < minimum;
         ++step)
        result = mix_colors(flatten(color, ground), target, step * 0.05);
    return result;
}

QColor flatten(const QColor& over, const QColor& under) {
    QColor solid = mix_colors(under, over, over.alphaF());
    solid.setAlpha(255);
    return solid;
}
} // namespace shared_ui::qt
