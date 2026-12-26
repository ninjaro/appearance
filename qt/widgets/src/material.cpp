#include "shared_ui/qt/material.hpp"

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
    return { material::system, material::felt, material::slate,
             material::graphite };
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
    QColor rgba(const int r, const int g, const int b, const qreal a) {
        QColor color(r, g, b);
        color.setAlphaF(static_cast<float>(a));
        return color;
    }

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

    material_tokens felt_tokens(const material_context& context) {
        material_tokens t;
        const QColor base(0x0a, 0x50, 0x28);
        t.surface = context.felt_surface.isValid()
            ? flatten(context.felt_surface, base)
            : base;
        t.panel = mix_colors(t.surface, QColor(0x02, 0x0a, 0x05), 0.62);
        t.line = rgba(212, 175, 55, 0.5);
        t.text = QColor(0xe9, 0xe5, 0xd8);
        t.muted = QColor(0xa9, 0xb5, 0xab);
        t.accent = QColor(0xd4, 0xaf, 0x37);
        t.focus = QColor(0xf0, 0xdc, 0x9a);
        t.negative = QColor(0xf0, 0x8f, 0x7c);
        t.warning = QColor(0xf0, 0xdc, 0x9a);
        t.positive = QColor(0x8f, 0xd6, 0xc0);
        t.primary = t.accent;
        t.on_primary = QColor(0x0b, 0x1a, 0x22);
        t.active = QColor(0x2f, 0x8f, 0x78);
        t.control = t.panel;
        t.control_line = rgba(212, 175, 55, 0.6);
        t.disabled_text = QColor(0x7f, 0x8c, 0x82);
        t.card = QColor(0xf3, 0xef, 0xe4);
        t.card_recess = QColor(0xe4, 0xdf, 0xd0);
        t.card_text = QColor(0x14, 0x21, 0x1a);
        t.card_muted = QColor(0x6a, 0x53, 0x20);
        t.font_family = first_family(
            { QStringLiteral("Archivo") }, QFontDatabase::GeneralFont
        );
        t.mono_family = first_family(
            // The bundled subset names itself "JetBrains Mono NL".
            { QStringLiteral("JetBrains Mono"),
              QStringLiteral("JetBrains Mono NL") },
            QFontDatabase::FixedFont
        );
        t.radius = 6;
        t.window = mix_colors(t.surface, QColor(0x0b, 0x0f, 0x0c), 0.9);
        t.inset = t.surface.darker(118);
        t.separator = mix_colors(t.window, t.text, 0.12);
        t.quiet = QColor(0x6f, 0x7d, 0x73);
        t.success_fill = t.active;
        t.negative_fill = QColor(0xb4, 0x50, 0x3f);
        t.toolbar = t.panel;
        t.canvas = t.surface;
        t.raised = t.control;
        t.selection = t.inset;
        return t;
    }

    material_tokens slate_tokens() {
        material_tokens t;
        t.surface = QColor(0x23, 0x26, 0x29);
        t.panel = QColor(0x1b, 0x1e, 0x20);
        t.line = QColor(0x4d, 0x53, 0x59);
        t.text = QColor(0xef, 0xf0, 0xf1);
        t.muted = QColor(0xa7, 0xab, 0xae);
        t.accent = t.text;
        t.focus = QColor(0x3d, 0xae, 0xe9);
        t.negative = QColor(0xf0, 0x80, 0x70);
        t.warning = QColor(0xf2, 0xc1, 0x4e);
        t.positive = QColor(0x7f, 0xd8, 0xcc);
        t.primary = t.focus;
        t.on_primary = QColor(0x12, 0x19, 0x1d);
        t.active = t.focus;
        t.control = QColor(0x31, 0x36, 0x3b);
        t.control_line = t.line;
        t.disabled_text = QColor(0x7f, 0x84, 0x88);
        t.card = t.panel;
        t.card_recess = t.control;
        t.card_text = t.text;
        t.card_muted = t.muted;
        t.font_family = first_family(
            { QStringLiteral("Noto Sans") }, QFontDatabase::GeneralFont
        );
        t.mono_family = first_family(
            { QStringLiteral("DejaVu Sans Mono"),
              QStringLiteral("Noto Sans Mono") },
            QFontDatabase::FixedFont
        );
        t.radius = 3;
        t.window = QColor(0x2a, 0x2e, 0x32);
        t.inset = t.surface;
        t.separator = QColor(0x24, 0x28, 0x2b);
        t.quiet = t.muted;
        t.success_fill = QColor(0x2a, 0x9d, 0x8f);
        t.negative_fill = t.negative;
        t.toolbar = QColor(0x2f, 0x34, 0x39);
        t.canvas = t.window;
        t.raised = QColor(0x3b, 0x40, 0x45);
        t.selection = QColor(0x2e, 0x3a, 0x44);
        return t;
    }

    // Graphite & Brass: one graphite ground and a single brass accent.
    material_tokens graphite_tokens() {
        material_tokens t;
        t.surface = QColor(0x11, 0x12, 0x15);
        t.panel = QColor(0x1a, 0x1c, 0x21);
        t.line = QColor(0x2c, 0x2e, 0x34);
        t.text = QColor(0xee, 0xec, 0xe7);
        t.muted = QColor(0xa3, 0xa2, 0xa9);
        t.accent = QColor(0xe2, 0xb4, 0x5a);
        t.focus = t.accent;
        t.negative = QColor(0xee, 0x7a, 0x6a);
        t.warning = QColor(0xf3, 0xd5, 0x9a);
        t.positive = QColor(0x7f, 0xd1, 0xae);
        t.primary = t.accent;
        t.on_primary = QColor(0x1a, 0x13, 0x07);
        t.active = t.accent;
        t.control = QColor(0x26, 0x29, 0x30);
        t.control_line = QColor(0x33, 0x36, 0x3d);
        t.disabled_text = QColor(0x6f, 0x71, 0x7b);
        t.card = t.panel;
        t.card_recess = QColor(0x14, 0x15, 0x19);
        t.card_text = t.text;
        t.card_muted = t.muted;
        t.font_family = first_family(
            { QStringLiteral("Inter") }, QFontDatabase::GeneralFont
        );
        t.mono_family = first_family(
            { QStringLiteral("JetBrains Mono"),
              QStringLiteral("JetBrains Mono NL") },
            QFontDatabase::FixedFont
        );
        t.radius = 10;
        t.window = t.surface;
        t.inset = t.card_recess;
        t.separator = t.line;
        t.quiet = QColor(0x8f, 0x90, 0x99);
        t.success_fill = QColor(0x2f, 0x7d, 0x5f);
        t.negative_fill = QColor(0xa8, 0x47, 0x3a);
        t.toolbar = t.panel;
        t.canvas = t.surface;
        t.raised = t.control;
        t.selection = QColor(0x2c, 0x2f, 0x37);
        return t;
    }
} // namespace

material_tokens tokens_for(
    const material value, const platform_profile profile,
    const QPalette& palette, const material_context& context
) {
    switch (resolve_material(value, profile)) {
    case material::felt: {
        auto tokens = felt_tokens(context);
        if (context.felt_surface.isValid()) {
            tokens.text = readable_on(tokens.text, tokens.panel);
            tokens.muted = readable_on(tokens.muted, tokens.panel);
            tokens.accent = readable_on(tokens.accent, tokens.panel);
            tokens.focus = readable_on(tokens.focus, tokens.panel);
            tokens.negative = readable_on(tokens.negative, tokens.panel);
            tokens.warning = readable_on(tokens.warning, tokens.panel);
            tokens.positive = readable_on(tokens.positive, tokens.panel);
        }
        return tokens;
    }
    case material::slate:
        return slate_tokens();
    case material::graphite:
        return graphite_tokens();
    case material::system:
        break;
    }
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
    QStringList paths;
    const QDir dir(directory);
    // Register a complete bundled family only when it is absent. Loading a
    // same-named subset over a platform face would change Native windows too.
    const QStringList available = QFontDatabase::families();
    static const QList<QPair<QString, QString>> prefixes = {
        { QStringLiteral("Archivo"), QStringLiteral("Archivo") },
        { QStringLiteral("Inter"), QStringLiteral("Inter") },
        { QStringLiteral("SpaceGrotesk"), QStringLiteral("Space Grotesk") },
        { QStringLiteral("JetBrainsMono"), QStringLiteral("JetBrains Mono") },
        { QStringLiteral("NotoSans"), QStringLiteral("Noto Sans") },
        { QStringLiteral("DejaVuSansMono"), QStringLiteral("DejaVu Sans Mono") },
    };
    for (const char* name :
         { "Archivo-Regular", "Archivo-Medium", "Archivo-SemiBold",
           "Archivo-Bold", "Inter-Regular", "Inter-Medium", "Inter-SemiBold",
           "Inter-Bold", "SpaceGrotesk-SemiBold", "SpaceGrotesk-Bold",
           "JetBrainsMono-Regular", "JetBrainsMono-Medium",
           "JetBrainsMono-SemiBold", "JetBrainsMono-Bold", "NotoSans-Regular",
           "NotoSans-Medium", "NotoSans-Bold", "DejaVuSansMono",
           "DejaVuSansMono-Bold" }) {
        const QString face = QString::fromLatin1(name);
        QString family;
        for (const auto& [prefix, value] : prefixes)
            if (face.startsWith(prefix))
                family = value;
        if (available.contains(family, Qt::CaseInsensitive)
            || (family == QStringLiteral("JetBrains Mono")
                && available.contains(
                    QStringLiteral("JetBrains Mono NL"), Qt::CaseInsensitive
                )))
            continue;
        const QString relative = face + QStringLiteral(".ttf");
        const QString path = directory.isEmpty()
            ? material_resource_path(QStringLiteral("brand/fonts/") + relative)
            : dir.filePath(relative);
        if (QFile::exists(path))
            paths.append(path);
    }
    register_fonts(paths);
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
