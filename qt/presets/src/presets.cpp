#include "material_styles.hpp"
#include <QApplication>
#include <QDir>
#include <appearance/presets.hpp>
#include <shared_ui/qt/fonts.hpp>
#include <shared_ui/qt/style_sheet.hpp>
#include <shared_ui/qt/visual_style.hpp>

namespace appearance {
using namespace shared_ui::qt;

namespace {
    QColor rgba(const int r, const int g, const int b, const qreal a) {
        QColor color(r, g, b);
        color.setAlphaF(static_cast<float>(a));
        return color;
    }

    void fonts(const QString& directory) {
        QStringList paths;
        const QDir dir(directory);
        // Register a complete bundled family only when it is absent. Loading a
        // same-named subset over a platform face would change Native windows
        // too.
        const QStringList available = QFontDatabase::families();
        static const QList<QPair<QString, QString>> prefixes = {
            { QStringLiteral("Archivo"), QStringLiteral("Archivo") },
            { QStringLiteral("Inter"), QStringLiteral("Inter") },
            { QStringLiteral("SpaceGrotesk"), QStringLiteral("Space Grotesk") },
            { QStringLiteral("JetBrainsMono"),
              QStringLiteral("JetBrains Mono") },
            { QStringLiteral("NotoSans"), QStringLiteral("Noto Sans") },
            { QStringLiteral("DejaVuSansMono"),
              QStringLiteral("DejaVu Sans Mono") },
        };
        for (const char* name :
             { "Archivo-Regular", "Archivo-Medium", "Archivo-SemiBold",
               "Archivo-Bold", "Inter-Regular", "Inter-Medium",
               "Inter-SemiBold", "Inter-Bold", "SpaceGrotesk-SemiBold",
               "SpaceGrotesk-Bold", "JetBrainsMono-Regular",
               "JetBrainsMono-Medium", "JetBrainsMono-SemiBold",
               "JetBrainsMono-Bold", "NotoSans-Regular", "NotoSans-Medium",
               "NotoSans-Bold", "DejaVuSansMono", "DejaVuSansMono-Bold" }) {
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
                ? material_resource_path(
                      QStringLiteral("sets/fonts/") + relative
                  )
                : dir.filePath(relative);
            if (QFile::exists(path))
                paths.append(path);
        }
        register_fonts(paths);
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

    // Recovered from the original Queen Chase screens (b98ddb24), the
    // illustrated QML shell (7d68bcf6), and the three 40c8a423 table palettes.
    // Board squares, pieces and card artwork remain the player's content.
    material_tokens historical(material value) {
        auto t = graphite_tokens();
        if (value == material::night) {
            t.surface = QColor(0x12, 0x30, 0x2a);
            t.window = QColor(0x0b, 0x0f, 0x0e);
            t.panel = QColor(0x12, 0x18, 0x16);
            t.control = QColor(0x1a, 0x22, 0x20);
            t.line = QColor(0x2c, 0x37, 0x33);
            t.text = QColor(0xec, 0xef, 0xea);
            t.muted = QColor(0xa3, 0xad, 0xa8);
            t.accent = QColor(0xe8, 0xbd, 0x5a);
            t.on_primary = QColor(0x1a, 0x14, 0x05);
            t.negative = QColor(0xee, 0x6a, 0x55);
            t.positive = QColor(0x5a, 0xd1, 0xa0);
        } else if (value == material::midnight) {
            t.window = t.surface = QColor(0x17, 0x19, 0x23);
            t.panel = QColor(0x20, 0x23, 0x35);
            t.control = QColor(0x30, 0x36, 0x4e);
            t.line = QColor(0x77, 0x7f, 0x9b);
            t.text = QColor(0xf4, 0xf1, 0xde);
            t.muted = QColor(0xb8, 0xbf, 0xd6);
            t.accent = QColor(0xd6, 0xa8, 0x4f);
        } else if (value == material::parchment) {
            t.window = t.surface = QColor(0xea, 0xdf, 0xc9);
            t.panel = QColor(0xff, 0xf9, 0xed);
            t.control = QColor(0xff, 0xf1, 0xd0);
            t.line = QColor(0xad, 0x94, 0x70);
            t.text = QColor(0x2c, 0x28, 0x24);
            t.muted = QColor(0x65, 0x54, 0x41);
            t.accent = QColor(0x80, 0x47, 0x26);
            t.on_primary = Qt::white;
            t.positive = QColor(0x19, 0x64, 0x38);
            t.negative = QColor(0xa2, 0x28, 0x1e);
            t.warning = t.accent;
        } else {
            const bool red = value == material::classic_red;
            const bool blue = value == material::classic_blue;
            t.surface = red ? QColor(100, 20, 20)
                : blue      ? QColor(20, 50, 115)
                            : QColor(8, 70, 35);
            t.panel = red ? QColor(70, 15, 15)
                : blue    ? QColor(15, 35, 85)
                          : QColor(6, 50, 25);
            t.line = red ? QColor(160, 70, 60)
                : blue   ? QColor(95, 130, 175)
                         : QColor(90, 140, 100);
            t.window = t.surface;
            t.control = mix_colors(t.surface, t.line, 0.25);
            t.text = Qt::white;
            t.muted = mix_colors(t.text, t.surface, 0.22);
            t.accent = t.text;
            t.on_primary = t.panel;
        }
        // StoryColors used a green primary action and a warm selection.
        t.primary = value == material::parchment ? QColor(0x2f, 0x7d, 0x3a)
                                                 : t.accent;
        t.focus = t.active = t.accent;
        t.card = t.toolbar = t.panel;
        t.card_text = t.text;
        t.quiet = t.card_muted = t.muted;
        t.raised = t.card_recess = t.control;
        t.selection = mix_colors(t.panel, t.accent, 0.2);
        t.inset = t.canvas = t.surface;
        t.separator = t.control_line = t.line;
        t.disabled_text = mix_colors(t.text, t.panel, 0.48);
        return t;
    }

    material_tokens
    desktop(const material value, const material_context& context) {
        switch (value) {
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
        default:
            break;
        }
        return historical(value);
    }

    // Desk and touch controls use the same material as the host. Keep only
    // the compact controls’ token overrides here.
    touch_tokens make_touch_tokens(material value) {
        const auto v = desktop(value, {});
        touch_tokens t;
        t.ground = v.window;
        t.surface = v.panel;
        t.raised = v.control;
        t.line = v.line;
        t.table = v.surface;
        t.text = v.text;
        t.label = t.muted = v.muted;
        t.accent = v.primary;
        t.on_accent = v.on_primary;
        t.positive = v.positive;
        t.negative = t.danger = v.negative;
        // Shared controls keep one set of font metrics across presets.
        t.sans = first_family(
            { QStringLiteral("Inter") }, QFontDatabase::GeneralFont
        );
        if (value == material::felt) {
            t.raised = v.surface;
            t.line = flatten(v.line, v.panel);
        } else if (value == material::slate) {
            t.ground = QColor(0x16, 0x19, 0x1c);
            t.surface = QColor(0x1f, 0x23, 0x27);
            t.raised = QColor(0x2a, 0x2f, 0x34);
            t.line = QColor(0x34, 0x3a, 0x40);
            t.table = QColor(0x0c, 0x0e, 0x10);
            t.text = QColor(0xef, 0xf0, 0xf1);
            t.label = QColor(0x8d, 0x92, 0x96);
            t.on_accent = QColor(0x06, 0x18, 0x24);
        } else if (value == material::night) {
            t.label = QColor(0x8a, 0x95, 0x90);
        } else if (value == material::graphite) {
            t.label = QColor(0x8f, 0x90, 0x99);
        }
        t.on_status = t.ground;
        t.display = first_family(
            { QStringLiteral("Space Grotesk") }, QFontDatabase::GeneralFont
        );
        t.mono = first_family(
            { QStringLiteral("JetBrains Mono"),
              QStringLiteral("JetBrains Mono NL") },
            QFontDatabase::FixedFont
        );
        return t;
    }

    touch_tokens themed_touch(material value) {
        // Avoid repeating font lookup during paint.
        static const auto colors = [] {
            register_material_fonts();
            QHash<material, touch_tokens> result;
            for (auto preset : materials_for(platform_profile::android))
                if (preset != material::system)
                    result.insert(preset, make_touch_tokens(preset));
            return result;
        }();
        return colors.value(value);
    }

    // A kit scope on a phone themes the native forms its host keeps; System
    // keeps native inheritance and only the per-control touch geometry.
    QString touch_form_sheet(const material value) {
        const auto t = touch_tokens_for(value, QApplication::palette());
        QList<style_token> tokens {
            { QStringLiteral("accent_soft"), css_rgba(t.accent, 0.14) },
            { QStringLiteral("disabled"), css_rgba(t.text, 0.4) },
            { QStringLiteral("line_strong"),
              mix_colors(t.line, t.text, 0.3).name() },
            { QStringLiteral("on_accent"), t.on_accent.name() },
        };
        for (const auto& [name, color] : QList<QPair<QString, QColor>> {
                 { QStringLiteral("surface"), t.surface },
                 { QStringLiteral("raised"), t.raised },
                 { QStringLiteral("line"), t.line },
                 { QStringLiteral("text"), t.text },
                 { QStringLiteral("muted"), t.muted },
                 { QStringLiteral("label"), t.label },
                 { QStringLiteral("accent"), t.accent } })
            tokens.append({ name, color.name() });
        for (const auto& [name, file] : QList<QPair<QString, QString>> {
                 { QStringLiteral("check_on_accent"),
                   QStringLiteral("kit_check_on_accent.svg") },
                 { QStringLiteral("chevron_down"),
                   QStringLiteral("kit_chevron_down.svg") } })
            tokens.append(
                { name, material_resource_path(QStringLiteral("sets/") + file) }
            );
        return apply_style_tokens(
            QString::fromLatin1(detail::touch_forms), tokens
        );
    }

    QString badge_sheet(const touch_tokens& t) {
        return QStringLiteral(
                   "QLabel[appearance_role=\"active-badge\"] { color:%1; "
                   "background:%2; border-radius:15px; }"
                   "QLabel[appearance_role=\"quiet-badge\"] { color:%3; "
                   "background:%4; border-radius:15px; }"
                   "QLabel[appearance_role=\"detail-badge\"] { color:%5; "
                   "background:%6; border-radius:6px; }"
                   "QLabel[appearance_role=\"muted-badge\"] { color:%3; "
                   "background:%6; border-radius:6px; }"
        )
            .arg(
                t.on_accent.name(), t.accent.name(), t.muted.name(),
                t.raised.name(), t.text.name(), css_rgba(t.text, 15 / 255.0)
            );
    }

    QString
    sheet_for(const presentation& value, const presentation_surface surface) {
        if (value.profile == platform_profile::android)
            return value.value == material::system
                ? QString()
                : touch_form_sheet(value.value)
                    + badge_sheet(
                        touch_tokens_for(value.value, QApplication::palette())
                    );
        const auto t = tokens_for(
            value.value, value.profile, QApplication::palette(), value.context
        );
        QString sheet;
        if (value.value != material::felt) {
            sheet = QString::fromLatin1(detail::slate_window);
        } else {
            switch (surface) {
            case presentation_surface::window:
                sheet = QString::fromLatin1(detail::felt_window);
                break;
            case presentation_surface::paper:
                sheet = QString::fromLatin1(detail::felt_paper);
                break;
            case presentation_surface::overlay:
                sheet = QString::fromLatin1(detail::felt_overlay);
                break;
            case presentation_surface::instruments:
                sheet = QString::fromLatin1(detail::felt_hud);
                break;
            }
        }
        QList<style_token> tokens {
            { QStringLiteral("gold_line_soft"), css_rgba(t.accent, 0.28) },
            { QStringLiteral("accent_divider"), css_rgba(t.accent, 0.22) },
            { QStringLiteral("accent_caption"), css_rgba(t.accent, 0.65) },
            { QStringLiteral("accent_stamp"), css_rgba(t.accent, 0.75) },
            { QStringLiteral("accent_selection"), css_rgba(t.accent, 0.12) },
            { QStringLiteral("secondary_edge"), css_rgba(t.card, 0.3) },
            { QStringLiteral("negative_glass"),
              css_rgba(t.negative_fill, 0.94) },
            { QStringLiteral("disabled_ink"), css_rgba(t.text, 0.35) },
            { QStringLiteral("quiet_ink"), css_rgba(t.text, 0.62) },
            { QStringLiteral("gold_line"), css_rgba(t.accent, 0.45) },
            { QStringLiteral("gold_soft"), css_rgba(t.accent, 0.16) },
            { QStringLiteral("gold_light"), t.focus.name() },
            { QStringLiteral("gold"), t.accent.name() },
            { QStringLiteral("ink"), t.window.name() },
            { QStringLiteral("deep_glass"), css_rgba(t.panel, 0.94) },
            { QStringLiteral("deep"), t.panel.name() },
            { QStringLiteral("line_strong"),
              mix_colors(t.separator, t.text, 0.18).name() },
            { QStringLiteral("muted_dim"),
              mix_colors(t.muted, t.window, 0.45).name() },
            { QStringLiteral("dim"), t.quiet.name() },
            { QStringLiteral("table"), t.surface.name() },
            { QStringLiteral("right"), t.success_fill.name() },
            { QStringLiteral("wrong"), t.negative_fill.name() },
            { QStringLiteral("paper"), t.card.name() },
            { QStringLiteral("card_recess"), t.card_recess.name() },
            { QStringLiteral("paper_ink"), t.card_text.name() },
            { QStringLiteral("ui"), t.font_family },
            { QStringLiteral("mono"), t.mono_family },
        };
        for (const auto& [name, color] : QList<QPair<QString, QColor>> {
                 { QStringLiteral("window"), t.window },
                 { QStringLiteral("surface"), t.surface },
                 { QStringLiteral("panel"), t.panel },
                 { QStringLiteral("inset"), t.inset },
                 { QStringLiteral("line"),
                   value.value == material::felt ? t.separator : t.line },
                 { QStringLiteral("text"), t.text },
                 { QStringLiteral("muted"), t.muted },
                 { QStringLiteral("focus"), t.focus },
                 { QStringLiteral("control"), t.control },
                 { QStringLiteral("on_primary"), t.on_primary },
                 { QStringLiteral("canvas"), t.canvas },
                 { QStringLiteral("toolbar"), t.toolbar },
                 { QStringLiteral("separator"), t.separator },
                 { QStringLiteral("raised"), t.raised },
                 { QStringLiteral("selection"), t.selection },
                 { QStringLiteral("disabled_text"), t.disabled_text },
                 { QStringLiteral("success_fill"), t.success_fill } })
            tokens.append({ name, color.name() });
        for (const auto& [name, file] : QList<QPair<QString, QString>> {
                 { QStringLiteral("knob_off"),
                   QStringLiteral("kit_switch_knob_off.svg") },
                 { QStringLiteral("knob_on"),
                   QStringLiteral("kit_switch_knob_on.svg") },
                 { QStringLiteral("chevron"),
                   QStringLiteral("kit_chevron.svg") },
                 { QStringLiteral("plus"), QStringLiteral("kit_plus.svg") },
                 { QStringLiteral("minus"), QStringLiteral("kit_minus.svg") },
                 { QStringLiteral("check"), QStringLiteral("kit_check.svg") } })
            tokens.append(
                { name, material_resource_path(QStringLiteral("sets/") + file) }
            );
        // Qt unpolishes inherited palettes when replacing a sheet. Supply the
        // ordinary label ink in the same scope as its background. More specific
        // selectors in the material (e.g. paper notes) still win.
        if (surface == presentation_surface::window) {
            sheet.prepend(QStringLiteral(
                ".QLabel { color: $text$; } .QLabel:disabled { color: "
                "$disabled_text$; }"
            ));
            const auto ink
                = touch_tokens_for(value.value, QApplication::palette());
            sheet += badge_sheet(ink);
            for (auto role :
                 { touch_ink::text, touch_ink::muted, touch_ink::label,
                   touch_ink::accent, touch_ink::positive, touch_ink::negative,
                   touch_ink::danger, touch_ink::on_accent })
                sheet += QStringLiteral("QLabel[ui_ink=\"%1\"] { color: %2; }")
                             .arg(static_cast<int>(role))
                             .arg(touch_ink_color(ink, role).name());
        }
        return apply_style_tokens(sheet, tokens);
    }

} // namespace

void install() {
    static const decorations presets { desktop, themed_touch, sheet_for,
                                       fonts };
    install_decorations(presets);
}
} // namespace appearance
