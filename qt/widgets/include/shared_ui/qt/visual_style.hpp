#pragma once

#include <shared_ui/qt/desk_kit.hpp>
#include <shared_ui/qt/presentation.hpp>

class QMenu;
class QLinearGradient;

namespace shared_ui::qt {

/// The control library has no link back to a skin. Studio can still use
/// independent, scoped materials without changing the host application.
struct decorations {
    material_tokens (*desktop)(material, const material_context&);
    touch_tokens (*touch)(material);
    QString (*sheet)(const presentation&, presentation_surface);
    void (*fonts)(const QString&);
};

/// Borrow a provider for the process. Its callbacks and storage must remain
/// valid while installed.
void install_decorations(const decorations& provider);
/// Return null when the host uses native presentation without a provider.
const decorations* installed_decorations();

/// GUI-thread material selection shared by hosts that follow the application
/// style.
class visual_style final : public QObject {
    Q_OBJECT
public:
    static visual_style& instance();

    [[nodiscard]] material current() const { return current_; }

    void select(material value);
    static QWidget* picker(QWidget* parent);
    static QMenu* menu(QWidget* parent);

signals:
    void changed(shared_ui::qt::material value);

private:
    visual_style();
    material current_ = material::system;
};

QString material_title(material value);
material current_material();
const desk_tokens& control_colors();
// Resolve in the host translation unit. The native controls SDK may be
// shared between standalone Qt and KDE applications.
#if defined(KC_ANDROID) || defined(Q_OS_ANDROID)
constexpr auto host_profile = platform_profile::android;
#elif defined(KC_KDE)
constexpr auto host_profile = platform_profile::desktop_kde;
#else
constexpr auto host_profile = platform_profile::desktop_qt;
#endif
/// Apply the current material now and on changes until root is destroyed.
void follow_style(QWidget& root, platform_profile profile = host_profile);
void set_floating_shadow(QWidget& panel);
QLinearGradient cover_fade(qreal height);
void set_label_ink(QLabel& label, touch_ink ink);
} // namespace shared_ui::qt
