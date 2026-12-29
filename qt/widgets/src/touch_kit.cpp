#include "shared_ui/qt/touch_kit.hpp"
#include "shared_ui/qt/visual_style.hpp"

#include "shared_ui/qt/fonts.hpp"
#include "shared_ui/qt/presentation.hpp"
#include "shared_ui/qt/style_sheet.hpp"

#include <QApplication>
#include <QEvent>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QStyleHints>

#include <algorithm>
#include <cmath>
#include <optional>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

namespace shared_ui::qt {
namespace {
    qreal text_scale = 1.0;

#ifdef Q_OS_ANDROID
    // QtActivity pauses before SurfaceView teardown. Starting a frame in
    // that interval can race the loss of the EGL surface, even if the
    // decor view is still visible. QtActivity excludes multi-window from
    // this pause and Qt sends a fresh Expose on resume.
    class android_surface_filter final : public QObject {
    public:
        using QObject::QObject;

        bool eventFilter(QObject* object, QEvent* event) override {
            const bool repaint = event->type() == QEvent::Expose
                || (event->type() == QEvent::UpdateRequest
                    && object->isWidgetType());
            return repaint
                && QGuiApplication::applicationState()
                == Qt::ApplicationInactive;
        }
    };
#endif

    // Settings > Display > Font size; Qt Widgets on Android ignore it.
    qreal system_text_scale() {
#ifdef Q_OS_ANDROID
        const QJniObject context
            = QNativeInterface::QAndroidApplication::context();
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
            font.setPixelSize(
                static_cast<int>(
                    std::lround(application_body->pixelSize() * text_scale)
                )
            );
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
        t.table
            = context.felt_surface.isValid() ? context.felt_surface : t.surface;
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

} // namespace

touch_tokens touch_tokens_for(
    const material value, const QPalette& palette,
    const material_context& context
) {
    const auto* skin = installed_decorations();
    if (!skin || value == material::system)
        return system_touch_tokens(palette, context);
    auto t = skin->touch(value);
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
    for (const auto role :
         { QPalette::WindowText, QPalette::Text, QPalette::ButtonText }) {
        p.setColor(QPalette::Disabled, role, touch_alpha(t.text, 0.4));
    }
    return p;
}

void prepare_touch_application(const material value) {
    auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
    if (!app)
        return;
    if (!application_body)
        application_body = QApplication::font();
    if (resolve_material(value, platform_profile::android)
        != material::system) {
        // Qt's Android style paints the platform's light theme assets and
        // ignores most of the palette; Fusion draws native controls from it.
        if (QApplication::style()->name().compare(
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
    }
    // The font size can change in Settings while the application is in the
    // background; Android keeps the activity, so read it again on return.
    set_touch_text_scale(system_text_scale());
    if (!app->property("shared_ui_touch_lifecycle").toBool()) {
        app->setProperty("shared_ui_touch_lifecycle", true);
#ifdef Q_OS_ANDROID
        app->installEventFilter(new android_surface_filter(app));
#endif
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
    if (resolve_material(value, platform_profile::android) != material::system)
        window.setPalette(
            touch_palette(touch_tokens_for(value, window.palette()))
        );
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
        face == touch_face::mono          ? tokens.mono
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
    QFont font, const QString& text, const qreal width, const qreal floor_pixels
) {
    const int floor = std::max(1, static_cast<int>(std::lround(floor_pixels)));
    while (font.pixelSize() > floor
           && QFontMetricsF(font).horizontalAdvance(text) > width)
        font.setPixelSize(font.pixelSize() - 1);
    return font;
}

bool touch_keyboard_focus(const QWidget& widget) {
    return widget.hasFocus()
        && widget.window()->testAttribute(Qt::WA_KeyboardFocusChange);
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
        const auto fill = property("touch_fill").value<QColor>();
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
        // This panel floats over arbitrary artwork and modal scrims.
        rounded(
            mix_colors(t.surface, t.danger, 0.12), touch_alpha(t.danger, 0.4),
            14
        );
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
} // namespace shared_ui::qt
