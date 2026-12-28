#include "shared_ui/qt/visual_style.hpp"

#include <QActionGroup>
#include <QApplication>
#include <QComboBox>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QMenu>
#include <QSettings>

namespace shared_ui::qt {
namespace {
    const decorations* skin = nullptr;

    QSettings preferences() {
        return QSettings(
            QSettings::IniFormat, QSettings::UserScope,
            QStringLiteral("ninjaro"), QCoreApplication::applicationName()
        );
    }

    QString title() {
        return QCoreApplication::translate("VisualStyle", "Visual preset");
    }
} // namespace

void install_decorations(const decorations& provider) { skin = &provider; }

const decorations* installed_decorations() { return skin; }

QString material_title(material value) {
    switch (value) {
    case material::system:
        return QCoreApplication::translate("VisualStyle", "System");
    case material::felt:
        return QCoreApplication::translate("VisualStyle", "Felt");
    case material::slate:
        return QCoreApplication::translate("VisualStyle", "Slate");
    case material::graphite:
        return QCoreApplication::translate("VisualStyle", "Graphite");
    case material::night:
        return QCoreApplication::translate("VisualStyle", "Night Felt");
    case material::midnight:
        return QCoreApplication::translate("VisualStyle", "Midnight");
    case material::parchment:
        return QCoreApplication::translate("VisualStyle", "Parchment");
    case material::classic_red:
        return QCoreApplication::translate("VisualStyle", "Classic Red");
    case material::classic_green:
        return QCoreApplication::translate("VisualStyle", "Classic Green");
    case material::classic_blue:
        return QCoreApplication::translate("VisualStyle", "Classic Blue");
    }
    return {};
}

visual_style::visual_style()
    : QObject(qApp) {
    if (skin)
        current_ = material_from_id(preferences().value("ui/preset").toString())
                       .value_or(material::system);
}

visual_style& visual_style::instance() {
    static QPointer<visual_style> style;
    if (!style)
        style = new visual_style;
    return *style;
}

material current_material() { return visual_style::instance().current(); }

void visual_style::select(material value) {
    if (value == current_
        || !material_available(value, platform_profile::desktop_qt))
        return;
    current_ = value;
    preferences().setValue("ui/preset", material_id(value));
    emit changed(value);
}

QWidget* visual_style::picker(QWidget* parent) {
    auto* row = new QWidget(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* label = new QLabel(title(), row);
    auto* box = new QComboBox(row);
    label->setBuddy(box);
    box->setAccessibleName(title());
    box->setObjectName("ui_preset");
#ifdef Q_OS_ANDROID
    box->setMinimumHeight(48);
#endif
    for (auto value : materials_for(platform_profile::desktop_qt))
        box->addItem(material_title(value), material_id(value));
    layout->addWidget(label);
    layout->addWidget(box, 1);
    auto sync = [box](material value) {
        box->setCurrentIndex(box->findData(material_id(value)));
    };
    sync(current_material());
    connect(&instance(), &visual_style::changed, box, sync);
    connect(box, &QComboBox::activated, box, [box](int index) {
        if (auto value = material_from_id(box->itemData(index).toString()))
            instance().select(*value);
    });
    return row;
}

QMenu* visual_style::menu(QWidget* parent) {
    auto* menu = new QMenu(title(), parent);
    menu->setObjectName("ui_preset_menu");
    auto* group = new QActionGroup(menu);
    for (auto value : materials_for(platform_profile::desktop_qt)) {
        auto* action = menu->addAction(material_title(value));
        action->setData(material_id(value));
        group->addAction(action);
        action->setCheckable(true);
        action->setChecked(value == current_material());
        connect(action, &QAction::triggered, action, [value] {
            instance().select(value);
        });
        connect(
            &instance(), &visual_style::changed, action,
            [value, action](material selected) {
                action->setChecked(selected == value);
            }
        );
    }
    return menu;
}

const desk_tokens& control_colors() {
    const auto palette = QApplication::palette();
    const auto value = current_material();
    static desk_tokens colors;
    static qint64 key = -1;
    static material previous = material::system;
    if (previous != value || key != palette.cacheKey()) {
        previous = value;
        key = palette.cacheKey();
        colors = desk_tokens_for(value, palette);
    }
    return colors;
}

void follow_style(QWidget& root, platform_profile profile) {
    auto refresh = [&root, profile](material value) {
        apply_presentation(root, { value, profile, {} });
        root.update();
    };
    QObject::connect(
        &visual_style::instance(), &visual_style::changed, &root, refresh
    );
    refresh(current_material());
}

void set_floating_shadow(QWidget& panel) {
    auto* effect = new QGraphicsDropShadowEffect(&panel);
    effect->setBlurRadius(24);
    effect->setOffset(0, 8);
    effect->setColor(touch_alpha(panel.palette().color(QPalette::Shadow), 0.4));
    panel.setGraphicsEffect(effect);
}

QLinearGradient cover_fade(qreal height) {
    // Match the backing to the palette from which the overlaid labels read.
    const QColor base = control_colors().ground;
    QLinearGradient fade(0, 0, 0, height);
    fade.setColorAt(0.25, touch_alpha(base, 0));
    fade.setColorAt(0.80, touch_alpha(base, 0.94));
    fade.setColorAt(1, touch_alpha(base, 0.96));
    return fade;
}

void set_label_ink(QLabel& label, touch_ink ink) {
    if (!label.property("ui_ink").isValid()) {
        QObject::connect(
            &visual_style::instance(), &visual_style::changed, &label,
            [&label] {
                set_label_ink(
                    label,
                    static_cast<touch_ink>(label.property("ui_ink").toInt())
                );
            }
        );
    }
    label.setProperty("ui_ink", static_cast<int>(ink));
    auto palette = label.palette();
    palette.setColor(
        QPalette::WindowText, touch_ink_color(control_colors(), ink)
    );
    label.setPalette(palette);
}

} // namespace shared_ui::qt
