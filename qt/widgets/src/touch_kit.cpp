#include "shared_ui/qt/touch_kit.hpp"

#include "shared_ui/qt/fonts.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QAccessible>
#include <QEvent>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QApplication>
#include <QStyle>
#include <QStyleHints>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace shared_ui::qt {
namespace {
    qreal text_scale = 1.0;

    // Settings > Display > Font size; Qt Widgets on Android ignore it.
    qreal system_text_scale() {
#ifdef Q_OS_ANDROID
        const QJniObject context = QNativeInterface::QAndroidApplication::context();
        if (!context.isValid())
            return 1.0;
        const auto configuration
            = context
                  .callObjectMethod(
                      "getResources", "()Landroid/content/res/Resources;"
                  )
                  .callObjectMethod(
                      "getConfiguration",
                      "()Landroid/content/res/Configuration;"
                  );
        if (configuration.isValid())
            return configuration.getField<jfloat>("fontScale");
#endif
        return 1.0;
    }

    // Android draws message boxes and other activity-owned surfaces from
    // Qt's DayNight activity theme, which follows the device, not the
    // window: a light device put light dialogs over the dark kit. Ask the
    // platform for the kit's night mode for this application (API 31+).
    void request_platform_night_mode([[maybe_unused]] const bool dark) {
#ifdef Q_OS_ANDROID
        static std::optional<bool> requested;
        if (requested == dark
            || QNativeInterface::QAndroidApplication::sdkVersion() < 31)
            return;
        const QJniObject context
            = QNativeInterface::QAndroidApplication::context();
        if (!context.isValid())
            return;
        const auto service = QJniObject::getStaticObjectField<jstring>(
            "android/content/Context", "UI_MODE_SERVICE"
        );
        const auto manager = context.callObjectMethod(
            "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;",
            service.object<jstring>()
        );
        if (!manager.isValid())
            return;
        constexpr jint mode_night_no = 1;
        constexpr jint mode_night_yes = 2;
        manager.callMethod<void>(
            "setApplicationNightMode", "(I)V",
            dark ? mode_night_yes : mode_night_no
        );
        requested = dark;
#endif
    }

    // The platform's body size for native widgets (forms, menus, dialogs),
    // kept in the platform's own unit (Android's is pixels) so hosts that
    // adjust it keep working; kit components choose their own sizes.
    std::optional<QFont> application_body;

    void scale_application_font() {
        QFont font = QApplication::font();
        if (!application_body)
            return;
        if (application_body->pointSizeF() > 0)
            font.setPointSizeF(application_body->pointSizeF() * text_scale);
        else if (application_body->pixelSize() > 0)
            font.setPixelSize(static_cast<int>(
                    std::lround(application_body->pixelSize() * text_scale)
            ));
        else
            return;
        QApplication::setFont(font);
    }
} // namespace

qreal touch_text_scale() { return text_scale; }

void set_touch_text_scale(const qreal scale) {
    const qreal value = std::clamp(scale, 0.85, 2.0);
    if (qFuzzyCompare(value, text_scale))
        return;
    text_scale = value;
    scale_application_font();
    // Labels keep their font; painted kit widgets measure on demand.
    for (auto* widget : QApplication::allWidgets()) {
        if (auto* label = qobject_cast<touch_label*>(widget))
            label->restyle();
        widget->updateGeometry();
        widget->update();
    }
}

QColor touch_alpha(const QColor& color, const qreal alpha) {
    QColor value = color;
    value.setAlphaF(static_cast<float>(std::clamp(alpha, 0.0, 1.0)));
    return value;
}

namespace {
    touch_tokens system_touch_tokens(
        const QPalette& palette, const material_context& context
    ) {
        const auto m = tokens_for(
            material::system, platform_profile::android, palette, context
        );
        touch_tokens t;
        t.ground = palette.color(QPalette::Window);
        t.surface = palette.color(QPalette::Base);
        t.raised = palette.color(QPalette::Button);
        t.line = palette.color(QPalette::Mid);
        t.table = context.felt_surface.isValid() ? context.felt_surface
                                                 : t.surface;
        t.text = palette.color(QPalette::WindowText);
        t.muted = mix_colors(t.text, t.ground, 0.3);
        t.label = mix_colors(t.text, t.ground, 0.4);
        t.accent = palette.color(QPalette::Highlight);
        t.on_accent = palette.color(QPalette::HighlightedText);
        t.positive = m.positive;
        t.negative = m.negative;
        t.on_status = t.ground;
        t.danger = m.negative;
        t.sans = m.font_family;
        t.display = m.font_family;
        t.mono = m.mono_family;
        return t;
    }

    // The three host materials share one dark kit and one type system.
    touch_tokens make_dark_touch_tokens(const material value) {
        register_material_fonts();
        touch_tokens t;
        t.text = QColor(0xec, 0xef, 0xea);
        t.muted = QColor(0xa3, 0xad, 0xa8);
        t.label = QColor(0x8a, 0x95, 0x90);
        t.positive = QColor(0x5a, 0xd1, 0xa0);
        t.negative = QColor(0xee, 0x6a, 0x55);
        t.danger = t.negative;
        t.accent = QColor(0xe8, 0xbd, 0x5a);
        t.on_accent = QColor(0x1a, 0x14, 0x05);
        switch (value) {
        case material::felt: // Night Felt
            t.ground = QColor(0x0b, 0x0f, 0x0e);
            t.surface = QColor(0x12, 0x18, 0x16);
            t.raised = QColor(0x1a, 0x22, 0x20);
            t.line = QColor(0x2c, 0x37, 0x33);
            t.table = QColor(0x12, 0x30, 0x2a);
            break;
        case material::graphite: // Graphite & Brass
            t.ground = QColor(0x11, 0x12, 0x15);
            t.surface = QColor(0x1a, 0x1c, 0x21);
            t.raised = QColor(0x26, 0x29, 0x30);
            t.line = QColor(0x2c, 0x2e, 0x34);
            t.table = t.ground;
            t.text = QColor(0xee, 0xec, 0xe7);
            t.muted = QColor(0xa3, 0xa2, 0xa9);
            t.label = QColor(0x8f, 0x90, 0x99);
            t.accent = QColor(0xe2, 0xb4, 0x5a);
            t.on_accent = QColor(0x1a, 0x13, 0x07);
            break;
        default: // Slate
            t.ground = QColor(0x16, 0x19, 0x1c);
            t.surface = QColor(0x1f, 0x23, 0x27);
            t.raised = QColor(0x2a, 0x2f, 0x34);
            t.line = QColor(0x34, 0x3a, 0x40);
            t.table = QColor(0x0c, 0x0e, 0x10);
            t.text = QColor(0xef, 0xf0, 0xf1);
            t.muted = QColor(0xa7, 0xab, 0xae);
            t.label = QColor(0x8d, 0x92, 0x96);
            t.accent = QColor(0x3d, 0xae, 0xe9);
            t.on_accent = QColor(0x06, 0x18, 0x24);
            break;
        }
        t.on_status = t.ground;
        t.sans = first_family({ QStringLiteral("Inter") }, QFontDatabase::GeneralFont);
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

    // Built once per material: every paint asks for its tokens.
    const touch_tokens& dark_touch_tokens(const material value) {
        static const touch_tokens felt
            = make_dark_touch_tokens(material::felt);
        static const touch_tokens slate
            = make_dark_touch_tokens(material::slate);
        static const touch_tokens graphite
            = make_dark_touch_tokens(material::graphite);
        return value == material::felt ? felt
            : value == material::graphite ? graphite
                                          : slate;
    }
} // namespace

touch_tokens touch_tokens_for(
    const material value, const QPalette& palette,
    const material_context& context
) {
    if (value == material::system)
        return system_touch_tokens(palette, context);
    auto t = dark_touch_tokens(value);
    // The host's table colour (Kcuckoounter's felt choice) tints the play
    // area only; chrome keeps the kit's ground.
    if (context.felt_surface.isValid())
        t.table = flatten(context.felt_surface, t.table);
    return t;
}

QPalette touch_palette(const touch_tokens& t) {
    QPalette p;
    p.setColor(QPalette::Window, t.ground);
    p.setColor(QPalette::WindowText, t.text);
    p.setColor(QPalette::Base, t.surface);
    p.setColor(QPalette::AlternateBase, t.raised);
    p.setColor(QPalette::Text, t.text);
    p.setColor(QPalette::PlaceholderText, t.label);
    p.setColor(QPalette::Button, t.raised);
    p.setColor(QPalette::ButtonText, t.text);
    p.setColor(QPalette::BrightText, t.text);
    p.setColor(QPalette::Highlight, t.accent);
    p.setColor(QPalette::HighlightedText, t.on_accent);
    p.setColor(QPalette::Link, t.accent);
    p.setColor(QPalette::ToolTipBase, t.raised);
    p.setColor(QPalette::ToolTipText, t.text);
    p.setColor(QPalette::Light, t.line.lighter(140));
    p.setColor(QPalette::Midlight, t.line);
    p.setColor(QPalette::Mid, t.line);
    p.setColor(QPalette::Dark, t.ground);
    p.setColor(QPalette::Shadow, Qt::black);
    for (const auto role : { QPalette::WindowText, QPalette::Text,
                             QPalette::ButtonText }) {
        p.setColor(QPalette::Disabled, role, touch_alpha(t.text, 0.4));
    }
    return p;
}

void prepare_touch_application(const material value) {
    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app)
        return;
    // Qt's Android style paints the platform's light theme assets and ignores
    // most of the palette; Fusion draws native controls from it.
    if (app->style()->name().compare(
            QStringLiteral("fusion"), Qt::CaseInsensitive
        )
        != 0)
        QApplication::setStyle(QStringLiteral("Fusion"));
    const auto t = touch_tokens_for(value, QApplication::palette());
    // On a phone the application is one window: forms, menus and dialogs
    // read the kit's colours from the application palette.
    QApplication::setPalette(touch_palette(t));
    // Native widgets read the kit's interface face too, not the platform's.
    QFont font = QApplication::font();
    if (!application_body)
        application_body = font;
    font.setFamilies({ t.sans });
    font.setHintingPreference(QFont::PreferNoHinting);
    QApplication::setFont(font);
    scale_application_font();
    // Android draws its bar icons from the application's colour scheme, and
    // its own dialogs from the application's night mode.
    const bool dark = t.ground.lightnessF() < 0.5;
    QGuiApplication::styleHints()->setColorScheme(
        dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light
    );
    request_platform_night_mode(dark);
    // The font size can change in Settings while the application is in the
    // background; Android keeps the activity, so read it again on return.
    set_touch_text_scale(system_text_scale());
    if (!app->property("shared_ui_text_scale_follow").toBool()) {
        app->setProperty("shared_ui_text_scale_follow", true);
        QObject::connect(
            app, &QGuiApplication::applicationStateChanged, app,
            [](const Qt::ApplicationState state) {
                if (state == Qt::ApplicationActive)
                    set_touch_text_scale(system_text_scale());
            }
        );
    }
}

void prepare_touch_window(QWidget& window, const material value) {
    prepare_touch_application(value);
    window.setPalette(touch_palette(touch_tokens_for(value, window.palette())));
    window.setAutoFillBackground(true);
}

touch_tokens touch_tokens_for(const QWidget& widget) {
    const auto scope = presentation_for(widget);
    return touch_tokens_for(scope.value, widget.palette(), scope.context);
}

QFont touch_font(
    const touch_tokens& tokens, const qreal pixels, const int weight,
    const touch_face face, const qreal tracking
) {
    QFont font(
        face == touch_face::mono        ? tokens.mono
            : face == touch_face::display ? tokens.display
                                          : tokens.sans
    );
    const qreal scaled = pixels + std::min(pixels, 18.0) * (text_scale - 1.0);
    font.setPixelSize(std::max(1, static_cast<int>(std::lround(scaled))));
    font.setWeight(static_cast<QFont::Weight>(weight));
    if (tracking != 0.0)
        font.setLetterSpacing(QFont::AbsoluteSpacing, scaled * tracking);
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}

QFont fit_touch_font(
    QFont font, const QString& text, const qreal width,
    const qreal floor_pixels
) {
    const int floor = std::max(1, static_cast<int>(std::lround(floor_pixels)));
    while (font.pixelSize() > floor
           && QFontMetricsF(font).horizontalAdvance(text) > width)
        font.setPixelSize(font.pixelSize() - 1);
    return font;
}

namespace {
    // Stroke icons on the kit's 24-unit grid.
    void stroke(QPainter& painter, const QPainterPath& path, qreal width) {
        QPen pen = painter.pen();
        pen.setWidthF(width);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    }

    QPainterPath polyline(std::initializer_list<QPointF> points) {
        QPainterPath path;
        bool first = true;
        for (const auto& point : points) {
            if (first)
                path.moveTo(point);
            else
                path.lineTo(point);
            first = false;
        }
        return path;
    }

    void rays(QPainterPath& path, qreal inner, qreal outer, int count) {
        for (int i = 0; i < count; ++i) {
            const qreal angle = i * 2.0 * std::acos(-1.0) / count;
            path.moveTo(
                12 + inner * std::cos(angle), 12 + inner * std::sin(angle)
            );
            path.lineTo(
                12 + outer * std::cos(angle), 12 + outer * std::sin(angle)
            );
        }
    }
} // namespace

void paint_touch_icon(
    QPainter& painter, const touch_icon icon, const QRectF& box,
    const QColor& color
) {
    if (icon == touch_icon::none || box.isEmpty())
        return;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal side = std::min(box.width(), box.height());
    painter.translate(box.center() - QPointF(side / 2.0, side / 2.0));
    painter.scale(side / 24.0, side / 24.0);
    painter.setPen(QPen(color));
    QPainterPath path;
    switch (icon) {
    case touch_icon::none:
        break;
    case touch_icon::back:
        stroke(painter, polyline({ { 15, 6 }, { 9, 12 }, { 15, 18 } }), 2);
        break;
    case touch_icon::chevron:
        stroke(painter, polyline({ { 9, 6 }, { 15, 12 }, { 9, 18 } }), 2);
        break;
    case touch_icon::close:
        path.moveTo(6, 6);
        path.lineTo(18, 18);
        path.moveTo(18, 6);
        path.lineTo(6, 18);
        stroke(painter, path, 2);
        break;
    case touch_icon::plus:
        path.moveTo(12, 5);
        path.lineTo(12, 19);
        path.moveTo(5, 12);
        path.lineTo(19, 12);
        stroke(painter, path, 2.2);
        break;
    case touch_icon::minus:
        stroke(painter, polyline({ { 5, 12 }, { 19, 12 } }), 2.2);
        break;
    case touch_icon::pause:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(QRectF(6, 5, 4, 14), 1, 1);
        painter.drawRoundedRect(QRectF(14, 5, 4, 14), 1, 1);
        break;
    case touch_icon::play:
        path.moveTo(7, 4.5);
        path.lineTo(7, 19.5);
        path.lineTo(19, 12);
        path.closeSubpath();
        painter.setPen(Qt::NoPen);
        painter.fillPath(path, color);
        break;
    case touch_icon::sun:
        path.addEllipse(QPointF(12, 12), 3.2, 3.2);
        rays(path, 6.5, 9.5, 8);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::appearance:
        path.addEllipse(QPointF(12, 12), 3.2, 3.2);
        rays(path, 6.5, 9, 4);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::chart:
        path.moveTo(4, 20);
        path.lineTo(4, 10);
        path.moveTo(10, 20);
        path.lineTo(10, 4);
        path.moveTo(16, 20);
        path.lineTo(16, 13);
        path.moveTo(22, 20);
        path.lineTo(2, 20);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::book:
        path.addRoundedRect(QRectF(4, 3, 12, 17), 2, 2);
        path.moveTo(8, 7);
        path.lineTo(12, 7);
        path.moveTo(8, 11);
        path.lineTo(12, 11);
        path.moveTo(19, 7);
        path.lineTo(19, 20);
        path.quadTo(19, 21, 18, 21);
        path.lineTo(8, 21);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::search:
        path.addEllipse(QPointF(11, 11), 6.5, 6.5);
        path.moveTo(16, 16);
        path.lineTo(20.5, 20.5);
        stroke(painter, path, 2);
        break;
    case touch_icon::swap:
        path = polyline({ { 7, 4 }, { 3, 8 }, { 7, 12 } });
        path.moveTo(3, 8);
        path.lineTo(17, 8);
        path.moveTo(17, 20);
        path.lineTo(21, 16);
        path.lineTo(17, 12);
        path.moveTo(21, 16);
        path.lineTo(7, 16);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::details:
        path.addRoundedRect(QRectF(5, 3, 14, 18), 2, 2);
        path.moveTo(9, 8);
        path.lineTo(15, 8);
        path.moveTo(9, 12);
        path.lineTo(15, 12);
        path.moveTo(9, 16);
        path.lineTo(12, 16);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::corrections:
        path.moveTo(4, 6);
        path.lineTo(20, 6);
        path.moveTo(4, 12);
        path.lineTo(14, 12);
        path.moveTo(4, 18);
        path.lineTo(11, 18);
        path.addEllipse(QPointF(18, 17), 3, 3);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::lock:
        path.addRoundedRect(QRectF(5, 11, 14, 9), 2, 2);
        path.moveTo(8, 11);
        path.lineTo(8, 8);
        path.arcTo(QRectF(8, 4, 8, 8), 180, -180);
        path.lineTo(16, 11);
        stroke(painter, path, 2);
        break;
    case touch_icon::timer:
        path.addEllipse(QPointF(12, 13), 8, 8);
        path.moveTo(12, 9);
        path.lineTo(12, 13);
        path.lineTo(14.5, 15.5);
        path.moveTo(9.5, 2.5);
        path.lineTo(14.5, 2.5);
        stroke(painter, path, 2);
        break;
    case touch_icon::keypad:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        for (int row = 0; row < 3; ++row)
            for (int column = 0; column < 3; ++column)
                painter.drawEllipse(
                    QPointF(6.0 + 6 * column, 6.0 + 6 * row), 1.7, 1.7
                );
        break;
    case touch_icon::info:
        path.addEllipse(QPointF(12, 12), 9, 9);
        path.moveTo(12, 11);
        path.lineTo(12, 17);
        path.moveTo(12, 7.5);
        path.lineTo(12, 8);
        stroke(painter, path, 2);
        break;
    case touch_icon::backspace:
        path = polyline(
            { { 9, 5 }, { 21, 5 }, { 21, 19 }, { 9, 19 }, { 2.5, 12 } }
        );
        path.closeSubpath();
        path.moveTo(12, 9);
        path.lineTo(17, 15);
        path.moveTo(17, 9);
        path.lineTo(12, 15);
        stroke(painter, path, 2);
        break;
    case touch_icon::check:
        stroke(painter, polyline({ { 5, 12.5 }, { 10, 17 }, { 19, 7 } }), 2.4);
        break;
    case touch_icon::settings:
        path.moveTo(4, 6);
        path.lineTo(13.8, 6);
        path.moveTo(18.2, 6);
        path.lineTo(20, 6);
        path.moveTo(4, 12);
        path.lineTo(7.8, 12);
        path.moveTo(12.2, 12);
        path.lineTo(20, 12);
        path.moveTo(4, 18);
        path.lineTo(15.8, 18);
        path.addEllipse(QPointF(16, 6), 2.2, 2.2);
        path.addEllipse(QPointF(10, 12), 2.2, 2.2);
        path.addEllipse(QPointF(18, 18), 2.2, 2.2);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::more:
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        for (const qreal x : { 5.0, 12.0, 19.0 })
            painter.drawEllipse(QPointF(x, 12), 1.9, 1.9);
        break;
    case touch_icon::sound_on:
    case touch_icon::sound_off:
        path.addPolygon(QPolygonF(
            { { 11, 5 }, { 6, 9 }, { 3, 9 }, { 3, 15 }, { 6, 15 }, { 11, 19 },
              { 11, 5 } }
        ));
        if (icon == touch_icon::sound_on) {
            path.arcMoveTo(QRectF(7, 7, 10, 10), 45);
            path.arcTo(QRectF(7, 7, 10, 10), 45, -90);
            path.arcMoveTo(QRectF(3, 3, 18, 18), 45);
            path.arcTo(QRectF(3, 3, 18, 18), 45, -90);
        } else {
            path.moveTo(16, 9);
            path.lineTo(22, 15);
            path.moveTo(22, 9);
            path.lineTo(16, 15);
        }
        stroke(painter, path, 1.8);
        break;
    case touch_icon::undo:
    case touch_icon::redo:
        path.moveTo(9, 14);
        path.lineTo(4, 9);
        path.lineTo(9, 4);
        path.moveTo(4, 9);
        path.lineTo(14.5, 9);
        path.arcTo(QRectF(9, 9, 11, 11), 90, -180);
        path.lineTo(11, 20);
        if (icon == touch_icon::redo)
            path = QTransform(-1, 0, 0, 1, 24, 0).map(path);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::hint:
        path.moveTo(9, 18);
        path.lineTo(15, 18);
        path.moveTo(10, 21);
        path.lineTo(14, 21);
        path.moveTo(9.6, 15.6);
        path.lineTo(9.6, 14.4);
        path.arcTo(QRectF(6, 3, 12, 12), 232, -284);
        path.lineTo(14.4, 15.6);
        path.lineTo(9.6, 15.6);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::flip:
        path.moveTo(7, 4);
        path.lineTo(7, 20);
        path.addPath(polyline({ { 4, 17 }, { 7, 20 }, { 10, 17 } }));
        path.moveTo(17, 20);
        path.lineTo(17, 4);
        path.addPath(polyline({ { 14, 7 }, { 17, 4 }, { 20, 7 } }));
        stroke(painter, path, 1.8);
        break;
    case touch_icon::save:
        path.addPolygon(QPolygonF(
            { { 5, 4 }, { 16, 4 }, { 19, 7 }, { 19, 20 }, { 5, 20 }, { 5, 4 } }
        ));
        path.addPath(polyline({ { 8, 4 }, { 8, 9 }, { 15, 9 }, { 15, 4 } }));
        path.addPath(polyline({ { 8, 20 }, { 8, 14 }, { 16, 14 }, { 16, 20 } }
        ));
        stroke(painter, path, 1.8);
        break;
    case touch_icon::folder:
        path.addPolygon(QPolygonF(
            { { 3, 6 }, { 9, 6 }, { 11, 8 }, { 21, 8 }, { 21, 19 }, { 3, 19 },
              { 3, 6 } }
        ));
        stroke(painter, path, 1.8);
        break;
    case touch_icon::monitor:
        path.addRoundedRect(QRectF(3, 4, 18, 13), 2, 2);
        path.moveTo(9, 21);
        path.lineTo(15, 21);
        path.moveTo(12, 17);
        path.lineTo(12, 21);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::grid:
        for (const QPointF& corner :
             { QPointF(4, 4), QPointF(13, 4), QPointF(4, 13), QPointF(13, 13) })
            path.addRoundedRect(QRectF(corner, QSizeF(7, 7)), 1.5, 1.5);
        stroke(painter, path, 1.8);
        break;
    case touch_icon::list:
        for (const qreal y : { 6.0, 12.0, 18.0 }) {
            path.moveTo(9, y);
            path.lineTo(20, y);
        }
        stroke(painter, path, 1.8);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        for (const qreal y : { 6.0, 12.0, 18.0 })
            painter.drawEllipse(QPointF(5, y), 1.4, 1.4);
        break;
    case touch_icon::lines:
        path.addRoundedRect(QRectF(3, 4, 18, 16), 2, 2);
        stroke(painter, path, 1.6);
        stroke(
            painter,
            polyline({ { 6, 16 }, { 10, 10 }, { 14, 13 }, { 18, 7 } }), 2
        );
        break;
    }
    painter.restore();
}

namespace {
    struct tag_look {
        QColor fill;
        QColor edge;
        QColor ink;
        qreal pixels;
        int weight;
        qreal tracking;
        qreal radius;
        QMarginsF padding;
    };

    tag_look look_of(const touch_tokens& t, touch_tag_style style) {
        const QMarginsF tag(7, 3, 7, 3);
        switch (style) {
        case touch_tag_style::solid:
            return { t.text, {}, t.ground, 10, 600, 0.12, 5, tag };
        case touch_tag_style::outline:
            return { {}, t.line, t.muted, 10, 600, 0.12, 5, tag };
        case touch_tag_style::accent:
            return { t.accent, {},   t.on_accent, 11,
                     600,      0.14, 6,           QMarginsF(8, 4, 8, 4) };
        case touch_tag_style::positive:
            return { t.positive, {},   t.on_status, 12,
                     700,        0.14, 6,           QMarginsF(9, 5, 9, 5) };
        case touch_tag_style::negative:
            return { t.negative, {},   t.on_status, 12,
                     700,        0.14, 6,           QMarginsF(9, 5, 9, 5) };
        case touch_tag_style::chip:
            return { t.raised, {},  t.text, 12, 500, 0,
                     999,      QMarginsF(10, 4, 10, 4) };
        }
        return {};
    }
} // namespace

QSizeF touch_tag_size(
    const touch_tokens& tokens, const QString& text,
    const touch_tag_style style, const qreal scale
) {
    const auto look = look_of(tokens, style);
    const QFont font = touch_font(
        tokens, look.pixels * scale, look.weight, touch_face::mono,
        look.tracking
    );
    const QFontMetricsF metrics(font);
    // Tracking adds trailing space after the last glyph; trim it.
    const qreal width
        = metrics.horizontalAdvance(text) - look.pixels * scale * look.tracking;
    return {
        std::ceil(width + (look.padding.left() + look.padding.right()) * scale),
        std::ceil(
            metrics.height()
            + (look.padding.top() + look.padding.bottom()) * scale
        )
    };
}

QRectF paint_touch_tag(
    QPainter& painter, const touch_tokens& tokens, const QPointF& origin,
    const QString& text, const touch_tag_style style, const qreal scale
) {
    const auto look = look_of(tokens, style);
    const QRectF box(origin, touch_tag_size(tokens, text, style, scale));
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal radius = std::min(look.radius * scale, box.height() / 2.0);
    painter.setPen(
        look.edge.isValid() ? QPen(look.edge, 1.0) : QPen(Qt::NoPen)
    );
    painter.setBrush(look.fill.isValid() ? QBrush(look.fill) : Qt::NoBrush);
    painter.drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
    painter.setPen(look.ink);
    painter.setFont(touch_font(
        tokens, look.pixels * scale, look.weight, touch_face::mono,
        look.tracking
    ));
    painter.drawText(
        box.adjusted(look.padding.left() * scale, 0, 0, 0),
        Qt::AlignLeft | Qt::AlignVCenter, text
    );
    painter.restore();
    return box;
}

touch_tag::touch_tag(
    const QString& text, const touch_tag_style style, QWidget* parent
)
    : QWidget(parent)
    , text_(text)
    , style_(style) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAccessibleName(text);
}

void touch_tag::set_text(const QString& text) {
    text_ = text;
    setAccessibleName(text);
    updateGeometry();
    update();
}

void touch_tag::set_style(const touch_tag_style style) {
    style_ = style;
    updateGeometry();
    update();
}

QSize touch_tag::sizeHint() const {
    return touch_tag_size(touch_tokens_for(*this), text_, style_)
        .toSize()
        .expandedTo({ 1, 1 });
}

void touch_tag::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const auto tokens = touch_tokens_for(*this);
    const QSizeF size = touch_tag_size(tokens, text_, style_);
    paint_touch_tag(
        painter, tokens, QPointF(0, (height() - size.height()) / 2.0), text_,
        style_
    );
}

QFont touch_type_font(const touch_tokens& t, const touch_type type) {
    switch (type) {
    case touch_type::display:
        return touch_font(t, 24, QFont::Bold, touch_face::display);
    case touch_type::heading:
        return touch_font(t, 22, QFont::Bold, touch_face::display);
    case touch_type::title:
        return touch_font(t, 19, QFont::DemiBold, touch_face::display);
    case touch_type::lead:
        return touch_font(t, 20, QFont::DemiBold, touch_face::display);
    case touch_type::item:
        return touch_font(t, 17, QFont::DemiBold);
    case touch_type::item_plain:
        return touch_font(t, 16);
    case touch_type::strong:
        return touch_font(t, 16, QFont::DemiBold);
    case touch_type::body:
        return touch_font(t, 15);
    case touch_type::small:
        return touch_font(t, 13);
    case touch_type::note:
        return touch_font(t, 12);
    case touch_type::caption:
        return touch_font(t, 11, QFont::Medium, touch_face::mono, 0.14);
    case touch_type::caption_small:
        return touch_font(t, 10, QFont::Medium, touch_face::mono, 0.16);
    case touch_type::mono:
        return touch_font(t, 12, QFont::Normal, touch_face::mono);
    case touch_type::mono_body:
        return touch_font(t, 13, QFont::Normal, touch_face::mono);
    case touch_type::value:
        return touch_font(t, 16, QFont::Medium, touch_face::mono);
    case touch_type::figure:
        return touch_font(t, 44, QFont::DemiBold, touch_face::mono);
    }
    return touch_font(t, 15);
}

QColor touch_ink_color(const touch_tokens& t, const touch_ink ink) {
    switch (ink) {
    case touch_ink::text:
        return t.text;
    case touch_ink::muted:
        return t.muted;
    case touch_ink::label:
        return t.label;
    case touch_ink::accent:
        return t.accent;
    case touch_ink::positive:
        return t.positive;
    case touch_ink::negative:
        return t.negative;
    case touch_ink::danger:
        return t.danger;
    case touch_ink::on_accent:
        return t.on_accent;
    }
    return t.text;
}

touch_label::touch_label(
    const QString& text, const touch_type type, const touch_ink ink,
    QWidget* parent
)
    : QLabel(parent)
    , type_(type)
    , ink_(ink) {
    setText(
        type == touch_type::caption || type == touch_type::caption_small
            ? text.toUpper()
            : text
    );
    setTextFormat(Qt::PlainText);
    restyle();
}

void touch_label::set_type(const touch_type type, const touch_ink ink) {
    type_ = type;
    ink_ = ink;
    restyle();
}

void touch_label::set_custom_font(const QFont& font) {
    custom_ = font;
    restyle();
}

void touch_label::set_dimmed(const bool dimmed) {
    dimmed_ = dimmed;
    restyle();
}

bool touch_keyboard_focus(const QWidget& widget) {
    return widget.hasFocus()
        && widget.window()->testAttribute(Qt::WA_KeyboardFocusChange);
}

bool touch_label::event(QEvent* event) {
    const bool handled = QLabel::event(event);
    // Show as well: a label may be polished before its row joins the scope
    // that decides its material.
    if (!restyling_
        && (event->type() == QEvent::ParentChange
            || event->type() == QEvent::Polish || event->type() == QEvent::Show
            || event->type() == QEvent::PaletteChange))
        restyle();
    return handled;
}

void touch_label::restyle() {
    restyling_ = true;
    // The label writes its derived ink into its own palette. Read the host
    // palette so showing or rescaling the label cannot tint that ink again.
    const auto scope = presentation_for(*this);
    const auto host_palette = parentWidget() ? parentWidget()->palette()
                                             : QApplication::palette(this);
    const auto tokens
        = touch_tokens_for(scope.value, host_palette, scope.context);
    setFont(custom_ ? *custom_ : touch_type_font(tokens, type_));
    QPalette colours = palette();
    QColor ink = touch_ink_color(tokens, ink_);
    if (dimmed_)
        ink = touch_alpha(ink, 0.45);
    colours.setColor(QPalette::WindowText, ink);
    colours.setColor(QPalette::Text, ink);
    setPalette(colours);
    restyling_ = false;
}

namespace {
    struct button_look {
        QColor fill;
        QColor edge;
        QColor ink;
        qreal radius = 12;
        int height = 52;
        qreal pixels = 15;
        int weight = QFont::Medium;
        bool mono = false;
    };

    button_look
    button_look_of(const touch_tokens& t, const touch_button_style style) {
        switch (style) {
        case touch_button_style::primary:
            return { t.accent, {}, t.on_accent, 12, 52, 16, QFont::DemiBold };
        case touch_button_style::secondary:
            return { t.raised, t.line, t.text, 12, 52, 16, QFont::Medium };
        case touch_button_style::outline:
            return { {}, t.line, t.text, 12, 52, 15, QFont::Medium };
        case touch_button_style::accent_outline:
            return { {}, touch_alpha(t.accent, 0.55), t.accent, 10, 40, 14,
                     QFont::Medium };
        case touch_button_style::danger:
            return { {}, touch_alpha(t.danger, 0.55), t.danger, 12, 52,
                     15, QFont::DemiBold };
        case touch_button_style::ghost:
            return { {}, {}, t.text, 12, 52, 15, QFont::Medium };
        case touch_button_style::tile:
            return { t.raised, t.line, t.text, 14, 64, 15, QFont::DemiBold };
        case touch_button_style::icon:
            return { {}, t.line, t.text, 12, 56, 15 };
        case touch_button_style::bare_icon:
            return { {}, {}, t.text, 0, 48, 15 };
        case touch_button_style::key:
            return { t.raised, {}, t.text, 12, 52, 22, QFont::Medium, true };
        case touch_button_style::key_alt:
            return { touch_alpha(t.accent, 0.14),
                     {},
                     t.accent,
                     12,
                     52,
                     22,
                     QFont::Medium,
                     true };
        case touch_button_style::nudge:
            return { t.raised, t.line, t.text, 12, 56, 17, QFont::Medium, true };
        case touch_button_style::nudge_value:
            return { touch_alpha(t.accent, 0.12),
                     t.accent,
                     t.accent,
                     12,
                     56,
                     30,
                     QFont::DemiBold,
                     true };
        case touch_button_style::alert:
            return { t.danger, {}, t.on_status, 10, 44, 14, QFont::DemiBold };
        }
        return {};
    }
} // namespace

touch_button::touch_button(
    const QString& text, const touch_button_style style, QWidget* parent
)
    : QAbstractButton(parent)
    , style_(style) {
    setText(text);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void touch_button::set_style(const touch_button_style style) {
    style_ = style;
    updateGeometry();
    update();
}

void touch_button::set_icon(const touch_icon icon) {
    icon_ = icon;
    updateGeometry();
    update();
}

void touch_button::set_trailing(const QString& text) {
    trailing_ = text;
    updateGeometry();
    update();
}

void touch_button::set_height(const int height) {
    height_ = height;
    updateGeometry();
    update();
}

void touch_button::set_text_size(const qreal pixels) {
    text_size_ = pixels;
    updateGeometry();
    update();
}

int touch_button::natural_height() const {
    if (height_ > 0)
        return height_;
    return button_look_of(touch_tokens_for(*this), style_).height;
}

QFont touch_button::label_font(const touch_tokens& tokens) const {
    const auto look = button_look_of(tokens, style_);
    return touch_font(
        tokens, text_size_ > 0 ? text_size_ : look.pixels, look.weight,
        look.mono ? touch_face::mono : touch_face::sans
    );
}

QSize touch_button::sizeHint() const {
    const auto tokens = touch_tokens_for(*this);
    const int height = natural_height();
    if (style_ == touch_button_style::icon
        || style_ == touch_button_style::bare_icon)
        return { text().isEmpty() ? height : height + 40, height };
    const QFontMetricsF metrics(label_font(tokens));
    qreal width = metrics.horizontalAdvance(text()) + 36;
    if (icon_ != touch_icon::none)
        width += 30;
    if (!trailing_.isEmpty())
        width += metrics.horizontalAdvance(trailing_) + 16;
    return { static_cast<int>(std::ceil(std::max<qreal>(width, height))),
             height };
}

QSize touch_button::minimumSizeHint() const {
    const int height = natural_height();
    return { std::min(sizeHint().width(), height), height };
}

void touch_button::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto tokens = touch_tokens_for(*this);
    const auto look = button_look_of(tokens, style_);
    if (!isEnabled())
        painter.setOpacity(0.35);
    const qreal edge_width
        = style_ == touch_button_style::nudge_value ? 2.0 : 1.0;
    const QRectF box = QRectF(rect()).adjusted(
        edge_width / 2, edge_width / 2, -edge_width / 2, -edge_width / 2
    );
    QColor fill = look.fill;
    if (isDown() && fill.isValid())
        fill = fill.darker(112);
    else if (isDown())
        fill = touch_alpha(look.ink, 0.08);
    painter.setPen(
        look.edge.isValid() ? QPen(look.edge, edge_width) : QPen(Qt::NoPen)
    );
    painter.setBrush(fill.isValid() ? QBrush(fill) : Qt::NoBrush);
    if (look.radius > 0)
        painter.drawRoundedRect(box, look.radius, look.radius);
    else if (fill.isValid())
        painter.drawRect(box);
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(tokens.accent, 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(
            box.adjusted(1, 1, -1, -1), std::max<qreal>(look.radius - 1, 2),
            std::max<qreal>(look.radius - 1, 2)
        );
    }
    const qreal icon_room = icon_ != touch_icon::none ? 30 : 0;
    const QFont font = fit_touch_font(
        label_font(tokens), text(), width() - 24 - icon_room,
        text_size_ > 0 ? text_size_ : look.pixels
    );
    painter.setFont(font);
    painter.setPen(look.ink);
    const QFontMetricsF metrics(font);
    const qreal icon_side = style_ == touch_button_style::icon
            || style_ == touch_button_style::bare_icon
        ? 22.0
        : 20.0;
    if (style_ == touch_button_style::tile) {
        qreal x = 14;
        if (icon_ != touch_icon::none) {
            paint_touch_icon(
                painter, icon_,
                QRectF(x, (height() - icon_side) / 2.0, icon_side, icon_side),
                look.ink
            );
            x += icon_side + 10;
        }
        QRectF text_box(x, 0, width() - x - 14, height());
        if (!trailing_.isEmpty()) {
            painter.save();
            painter.setFont(
                touch_font(tokens, 13, QFont::Medium, touch_face::mono)
            );
            painter.setPen(tokens.muted);
            painter.drawText(
                text_box, Qt::AlignRight | Qt::AlignVCenter, trailing_
            );
            painter.restore();
        }
        painter.drawText(
            text_box, Qt::AlignLeft | Qt::AlignVCenter,
            metrics.elidedText(text(), Qt::ElideRight, text_box.width())
        );
        return;
    }
    if (text().isEmpty()) {
        paint_touch_icon(
            painter, icon_,
            QRectF(
                (width() - icon_side) / 2.0, (height() - icon_side) / 2.0,
                icon_side, icon_side
            ),
            look.ink
        );
        return;
    }
    const qreal text_width = metrics.horizontalAdvance(text());
    const qreal gap = icon_ != touch_icon::none ? 10 : 0;
    const qreal content
        = text_width + (icon_ != touch_icon::none ? icon_side - 2 + gap : 0);
    qreal x = std::max(0.0, (width() - content) / 2.0);
    if (icon_ != touch_icon::none) {
        const qreal side = icon_side - 2;
        paint_touch_icon(
            painter, icon_, QRectF(x, (height() - side) / 2.0, side, side),
            look.ink
        );
        x += side + gap;
    }
    const QRectF text_box(x, 0, width() - x, height());
    painter.drawText(
        text_box, Qt::AlignLeft | Qt::AlignVCenter,
        metrics.elidedText(text(), Qt::ElideRight, width() - x)
    );
}

touch_tool_button::touch_tool_button(
    const touch_icon icon, const QString& text, QWidget* parent
)
    : QAbstractButton(parent)
    , icon_(icon) {
    setText(text);
    setAccessibleName(text);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void touch_tool_button::set_icon(const touch_icon icon) {
    icon_ = icon;
    update();
}

void touch_tool_button::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (!isEnabled())
        painter.setOpacity(0.35);
    const QRectF box = QRectF(rect()).adjusted(1, 1, -1, -1);
    painter.setPen(Qt::NoPen);
    if (isChecked()) {
        painter.setBrush(touch_alpha(t.accent, 0.14));
        painter.drawRoundedRect(box, 12, 12);
    } else if (isDown()) {
        painter.setBrush(t.raised);
        painter.drawRoundedRect(box, 12, 12);
    }
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(t.accent, 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(box, 12, 12);
    }
    const QColor ink = isChecked() ? t.accent : t.muted;
    paint_touch_icon(
        painter, icon_, QRectF(width() / 2.0 - 11, 9, 22, 22), ink
    );
    const QFont font = fit_touch_font(
        touch_font(t, label_pixels, QFont::Medium), text(), width() - 4,
        label_pixels
    );
    painter.setFont(font);
    painter.setPen(isChecked() ? t.accent : t.text);
    const QFontMetricsF metrics(font);
    painter.drawText(
        QRectF(2, 35, width() - 4, metrics.height() + 2),
        Qt::AlignHCenter | Qt::AlignTop,
        metrics.elidedText(text(), Qt::ElideRight, width() - 4)
    );
}

QSize touch_tool_button::sizeHint() const {
    return { 64, minimumSizeHint().height() };
}

QSize touch_tool_button::minimumSizeHint() const {
    // Icon row, then one label line at the reader's text size.
    const QFontMetricsF metrics(
        touch_font(touch_tokens_for(*this), label_pixels, QFont::Medium)
    );
    return { 48, std::max(60, 35 + static_cast<int>(std::ceil(metrics.height())) + 6) };
}

touch_choice::touch_choice(
    const QStringList& options, const touch_choice_style style, QWidget* parent
)
    : QWidget(parent)
    , options_(options)
    , style_(style) {
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    stretch_ = style == touch_choice_style::steps;
}

void touch_choice::set_options(const QStringList& options) {
    options_ = options;
    current_ = std::clamp(current_, 0, std::max(0, int(options.size()) - 1));
    updateGeometry();
    update();
}

void touch_choice::set_current(const int index) {
    if (index < 0 || index >= options_.size() || index == current_)
        return;
    current_ = index;
    update();
}

void touch_choice::set_stretch(const bool stretch) {
    stretch_ = stretch;
    updateGeometry();
    update();
}

int touch_choice::segment_height() const {
    switch (style_) {
    case touch_choice_style::steps:
        return 30;
    case touch_choice_style::filters:
        return 36;
    case touch_choice_style::segmented:
        return 42;
    }
    return 42;
}

QFont touch_choice::option_font(const touch_tokens& tokens, bool on) const {
    switch (style_) {
    case touch_choice_style::steps:
        return touch_font(
            tokens, 12, on ? QFont::DemiBold : QFont::Normal, touch_face::mono
        );
    case touch_choice_style::filters:
        return touch_font(tokens, 13, QFont::Medium);
    case touch_choice_style::segmented:
        return touch_font(tokens, 14, on ? QFont::DemiBold : QFont::Medium);
    }
    return touch_font(tokens, 14);
}

qreal touch_choice::natural_width(const int index) const {
    const auto tokens = touch_tokens_for(*this);
    const QFontMetricsF metrics(option_font(tokens, true));
    const qreal text = metrics.horizontalAdvance(options_.at(index));
    switch (style_) {
    case touch_choice_style::filters:
        return text + 28;
    default:
        return std::max(72.0, text + 24);
    }
}

QList<QRectF> touch_choice::segments() const {
    QList<QRectF> result;
    const int count = int(options_.size());
    if (count == 0)
        return result;
    const bool tray = style_ == touch_choice_style::segmented;
    const qreal pad = tray ? 3 : 0;
    const qreal gap = tray ? 3 : 8;
    const qreal h = segment_height();
    if (stretch_) {
        const qreal w = (width() - 2 * pad - gap * (count - 1)) / count;
        for (int i = 0; i < count; ++i)
            result.append(QRectF(pad + i * (w + gap), pad, w, h));
        return result;
    }
    qreal x = pad;
    for (int i = 0; i < count; ++i) {
        const qreal w = natural_width(i);
        result.append(QRectF(x, pad, w, h));
        x += w + gap;
    }
    // Right-align trays inside wider rows, as the kit's rows do.
    const qreal used = x - gap + pad;
    if (tray && used < width())
        for (auto& segment : result)
            segment.translate(width() - used, 0);
    return result;
}

QSize touch_choice::sizeHint() const {
    const bool tray = style_ == touch_choice_style::segmented;
    const qreal pad = tray ? 3 : 0;
    const qreal gap = tray ? 3 : 8;
    qreal width = 2 * pad;
    for (int i = 0; i < options_.size(); ++i)
        width += natural_width(i) + (i ? gap : 0);
    return { static_cast<int>(std::ceil(width)),
             segment_height() + static_cast<int>(2 * pad) };
}

void touch_choice::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (!isEnabled())
        painter.setOpacity(0.45);
    const auto boxes = segments();
    if (boxes.isEmpty())
        return;
    if (style_ == touch_choice_style::segmented) {
        QRectF tray = boxes.front().united(boxes.back()).adjusted(-3, -3, 3, 3);
        painter.setPen(QPen(t.line, 1.0));
        painter.setBrush(t.ground);
        painter.drawRoundedRect(tray.adjusted(0.5, 0.5, -0.5, -0.5), 11, 11);
    }
    for (int i = 0; i < boxes.size(); ++i) {
        const bool on = i == current_;
        const QRectF box = boxes.at(i);
        QColor fill;
        QColor edge;
        QColor ink;
        qreal radius = 8;
        switch (style_) {
        case touch_choice_style::segmented:
            fill = on ? t.raised : QColor();
            ink = on ? t.text : t.muted;
            break;
        case touch_choice_style::steps:
            fill = on ? t.accent : touch_alpha(t.text, 0.08);
            ink = on ? t.on_accent : t.muted;
            break;
        case touch_choice_style::filters:
            fill = on ? touch_alpha(t.accent, 0.14) : QColor();
            edge = on ? t.accent : t.line;
            ink = on ? t.accent : t.text;
            radius = box.height() / 2.0;
            break;
        }
        painter.setPen(edge.isValid() ? QPen(edge, 1.0) : QPen(Qt::NoPen));
        painter.setBrush(fill.isValid() ? QBrush(fill) : Qt::NoBrush);
        if (fill.isValid() || edge.isValid())
            painter.drawRoundedRect(
                box.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius
            );
        painter.setPen(ink);
        painter.setFont(option_font(t, on));
        painter.drawText(box, Qt::AlignCenter, options_.at(i));
        if (on && touch_keyboard_focus(*this)) {
            painter.setPen(QPen(t.accent, 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(box.adjusted(1, 1, -1, -1), radius, radius);
        }
    }
}

void touch_choice::mouseReleaseEvent(QMouseEvent* event) {
    if (!isEnabled())
        return;
    const auto boxes = segments();
    for (int i = 0; i < boxes.size(); ++i)
        if (boxes.at(i).contains(event->position()) && i != current_) {
            current_ = i;
            update();
            emit current_changed(i);
            return;
        }
}

void touch_choice::keyPressEvent(QKeyEvent* event) {
    int next = current_;
    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Up)
        next = std::max(0, current_ - 1);
    else if (event->key() == Qt::Key_Right || event->key() == Qt::Key_Down)
        next = std::min(int(options_.size()) - 1, current_ + 1);
    else {
        QWidget::keyPressEvent(event);
        return;
    }
    if (next != current_) {
        current_ = next;
        update();
        emit current_changed(next);
    }
}

void touch_choice::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange)
        update();
}

touch_switch::touch_switch(QWidget* parent)
    : QAbstractButton(parent) {
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void touch_switch::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const bool on = isChecked();
    if (!isEnabled() && !on)
        painter.setOpacity(0.45);
    const QRectF track((width() - 52) / 2.0, (height() - 32) / 2.0, 52, 32);
    const QColor fill = on ? t.accent : t.raised;
    const QColor knob = on ? t.on_accent : t.muted;
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    painter.drawRoundedRect(track, 16, 16);
    painter.setBrush(knob);
    const qreal x = on ? track.right() - 28 : track.left() + 4;
    painter.drawEllipse(QRectF(x, track.top() + 4, 24, 24));
    if (touch_keyboard_focus(*this)) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(t.text, 1.5));
        painter.drawRoundedRect(track.adjusted(-2, -2, 2, 2), 18, 18);
    }
}

touch_stepper::touch_stepper(QWidget* parent)
    : QWidget(parent)
    , less_(new touch_button({}, touch_button_style::icon, this))
    , more_(new touch_button({}, touch_button_style::icon, this)) {
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    for (auto* button : { less_, more_ }) {
        button->set_height(44);
        button->setFixedSize(44, 44);
        button->setFocusPolicy(Qt::NoFocus);
        button->setAutoRepeat(true);
    }
    less_->set_icon(touch_icon::minus);
    more_->set_icon(touch_icon::plus);
    less_->setObjectName(QStringLiteral("touch_stepper_less"));
    more_->setObjectName(QStringLiteral("touch_stepper_more"));
    set_accessible_names(tr("Less"), tr("More"));
    connect(less_, &QAbstractButton::clicked, this, [this] { step_by(-1); });
    connect(more_, &QAbstractButton::clicked, this, [this] { step_by(1); });
    refresh();
}

void touch_stepper::set_range(const double minimum, const double maximum) {
    minimum_ = std::min(minimum, maximum);
    maximum_ = std::max(minimum, maximum);
    value_ = std::clamp(value_, minimum_, maximum_);
    refresh();
}

void touch_stepper::set_step(const double step) { step_ = step > 0 ? step : 1; }

void touch_stepper::set_value(const double value) {
    value_ = std::clamp(value, minimum_, maximum_);
    refresh();
}

void touch_stepper::set_formatter(std::function<QString(double)> format) {
    format_ = std::move(format);
    refresh();
}

void touch_stepper::set_value_width(const int width) {
    value_width_ = width;
    refresh();
}

void touch_stepper::set_accessible_names(
    const QString& less, const QString& more
) {
    less_->setAccessibleName(less);
    more_->setAccessibleName(more);
}

QString touch_stepper::text() const {
    return format_ ? format_(value_) : QLocale().toString(value_, 'f', 0);
}

QSize touch_stepper::sizeHint() const {
    return { 44 * 2 + 8 + value_width_, 44 };
}

void touch_stepper::refresh() {
    less_->move(0, 0);
    more_->move(44 + 4 + value_width_ + 4, 0);
    less_->setEnabled(isEnabled() && value_ > minimum_);
    more_->setEnabled(isEnabled() && value_ < maximum_);
    setAccessibleDescription(text());
    updateGeometry();
    update();
}

void touch_stepper::step_by(const int steps) {
    const double next = std::clamp(value_ + steps * step_, minimum_, maximum_);
    if (next == value_)
        return;
    value_ = next;
    refresh();
    QAccessibleValueChangeEvent event(this, value_);
    QAccessible::updateAccessibility(&event);
    emit value_changed(value_);
}

void touch_stepper::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    if (!isEnabled())
        painter.setOpacity(0.45);
    painter.setFont(touch_font(t, 18, QFont::Medium, touch_face::mono));
    painter.setPen(t.text);
    const QRectF box(48, 0, value_width_, height());
    painter.drawText(box, Qt::AlignCenter, text());
    if (touch_keyboard_focus(*this)) {
        painter.setPen(QPen(t.accent, 2));
        painter.drawLine(
            QPointF(box.left() + 8, height() - 4),
            QPointF(box.right() - 8, height() - 4)
        );
    }
}

void touch_stepper::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_Right:
    case Qt::Key_Plus:
        step_by(1);
        break;
    case Qt::Key_Down:
    case Qt::Key_Left:
    case Qt::Key_Minus:
        step_by(-1);
        break;
    default:
        QWidget::keyPressEvent(event);
    }
}

void touch_stepper::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange)
        refresh();
}

touch_panel::touch_panel(const touch_surface surface, QWidget* parent)
    : QFrame(parent)
    , surface_(surface) {
    setFrameShape(QFrame::NoFrame);
}

void touch_panel::set_surface(const touch_surface surface) {
    surface_ = surface;
    update();
}

void touch_panel::paintEvent(QPaintEvent*) {
    if (surface_ == touch_surface::transparent)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const auto t = touch_tokens_for(*this);
    const QRectF box = QRectF(rect());
    const auto rounded = [&](const QColor& fill, const QColor& edge,
                             qreal radius, qreal edge_width = 1.0) {
        painter.setPen(
            edge.isValid() ? QPen(edge, edge_width) : QPen(Qt::NoPen)
        );
        painter.setBrush(fill.isValid() ? QBrush(fill) : Qt::NoBrush);
        const qreal inset = edge.isValid() ? edge_width / 2.0 : 0.0;
        painter.drawRoundedRect(
            box.adjusted(inset, inset, -inset, -inset), radius, radius
        );
    };
    const auto top_rounded = [&](const QColor& fill, qreal radius) {
        QPainterPath path;
        path.moveTo(0, box.bottom() + 1);
        path.lineTo(0, radius);
        path.quadTo(0, 0, radius, 0);
        path.lineTo(box.right() - radius, 0);
        path.quadTo(box.right(), 0, box.right(), radius);
        path.lineTo(box.right(), box.bottom() + 1);
        path.closeSubpath();
        painter.fillPath(path, fill);
        return path;
    };
    switch (surface_) {
    case touch_surface::transparent:
        return;
    case touch_surface::ground:
        painter.fillRect(box, t.ground);
        return;
    case touch_surface::table:
        painter.fillRect(box, t.table);
        return;
    case touch_surface::bar:
        painter.fillRect(box, t.ground);
        painter.setPen(QPen(t.line, 1.0));
        if (property("touch_edge").toString() == QStringLiteral("top"))
            painter.drawLine(QPointF(0, 0.5), QPointF(box.right(), 0.5));
        else if (property("touch_edge").toString() == QStringLiteral("end"))
            painter.drawLine(
                QPointF(box.right() - 0.5, 0),
                QPointF(box.right() - 0.5, box.bottom())
            );
        else
            painter.drawLine(
                QPointF(0, box.bottom() - 0.5),
                QPointF(box.right(), box.bottom() - 0.5)
            );
        return;
    case touch_surface::footer: {
        for (int i = 0; i < 6; ++i) {
            painter.fillRect(
                QRectF(0, -12 + i * 2, box.width(), 2),
                QColor(0, 0, 0, 6 + i * 4)
            );
        }
        const QColor fill = property("touch_fill").value<QColor>();
        painter.fillRect(box, fill.isValid() ? fill : t.ground);
        painter.setPen(QPen(t.line, 1.0));
        painter.drawLine(QPointF(0, 0.5), QPointF(box.right(), 0.5));
        return;
    }
    case touch_surface::card:
        rounded(t.surface, t.line, 16);
        return;
    case touch_surface::card_selected:
        rounded(t.surface, t.accent, 16, 2.0);
        return;
    case touch_surface::sheet: {
        top_rounded(t.surface, 24);
        QPainterPath edge;
        edge.moveTo(0.5, 24);
        edge.quadTo(0.5, 0.5, 24, 0.5);
        edge.lineTo(box.right() - 24, 0.5);
        edge.quadTo(box.right() - 0.5, 0.5, box.right() - 0.5, 24);
        painter.setPen(QPen(t.line, 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(edge);
        return;
    }
    case touch_surface::side:
        painter.fillRect(box, t.surface);
        painter.setPen(QPen(t.line, 1.0));
        painter.drawLine(QPointF(0.5, 0), QPointF(0.5, box.bottom()));
        return;
    case touch_surface::banner_alert:
        rounded(touch_alpha(t.danger, 0.16), touch_alpha(t.danger, 0.4), 14);
        return;
    case touch_surface::tile:
        rounded({}, t.line, 12);
        return;
    case touch_surface::note_accent:
        rounded(touch_alpha(t.accent, 0.14), {}, 10);
        return;
    case touch_surface::inset:
        rounded(t.ground, t.line, 10);
        return;
    }
}

touch_divider::touch_divider(QWidget* parent)
    : QWidget(parent) {
    setFixedHeight(1);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void touch_divider::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const auto t = touch_tokens_for(*this);
    painter.fillRect(rect(), t.line);
}

QString touch_signed(const qint64 value, const bool plus) {
    QString text = QString::number(value);
    if (value < 0)
        text[0] = QChar(0x2212);
    else if (plus && value > 0)
        text.prepend(u'+');
    return text;
}
} // namespace shared_ui::qt
