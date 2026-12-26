#include "studio/widgets.hpp"

#include "shared_ui/qt/style_sheet.hpp"

#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

namespace studio {
using shared_ui::qt::material;
using shared_ui::qt::material_tokens;
using shared_ui::qt::platform_profile;

QColor muted_of(const QPalette& palette) {
    return shared_ui::qt::mix_colors(
        palette.color(QPalette::WindowText), palette.color(QPalette::Window),
        0.35
    );
}

void tint(QWidget* widget, const QColor& color) {
    QPalette palette = widget->palette();
    palette.setColor(QPalette::WindowText, color);
    palette.setColor(QPalette::Text, color);
    widget->setPalette(palette);
}

QFont scaled(const QFont& base, const qreal factor, const int weight) {
    QFont font = base;
    font.setPointSizeF(base.pointSizeF() * factor);
    if (weight > 0)
        font.setWeight(static_cast<QFont::Weight>(weight));
    return font;
}

QFont mono(const qreal pixels) {
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPixelSize(qRound(pixels));
    return font;
}

QLabel* muted_label(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    tint(label, muted_of(label->palette()));
    return label;
}

QLabel* heading(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    QFont font = scaled(label->font(), 0.9, 600);
    font.setCapitalization(QFont::AllUppercase);
    font.setLetterSpacing(QFont::PercentageSpacing, 106);
    label->setFont(font);
    tint(label, muted_of(label->palette()));
    return label;
}

QHBoxLayout* centred(QWidget* widget) {
    auto* row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    row->addWidget(widget);
    row->addStretch(1);
    return row;
}

bool running_kde() {
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP")
        .contains(QLatin1String("KDE"), Qt::CaseInsensitive);
}

QString material_name(const material value, const platform_profile profile) {
    switch (value) {
    case material::system:
        return profile == platform_profile::desktop_kde
            ? QStringLiteral("System (KDE)")
            : QStringLiteral("System");
    case material::felt:
        return profile == platform_profile::android
            ? QStringLiteral("Night Felt")
            : QStringLiteral("Felt");
    case material::slate:
        return QStringLiteral("Slate");
    case material::graphite:
        return QStringLiteral("Graphite");
    }
    return {};
}

QPalette field_palette(
    const material_tokens& t, const bool on_card, const QPalette& base
) {
    QPalette palette = base;
    const QColor ground
        = on_card ? t.card : shared_ui::qt::flatten(t.panel, t.surface);
    const QColor ink = on_card ? t.card_text : t.text;
    const QColor field = on_card
        ? shared_ui::qt::mix_colors(t.card, Qt::white, 0.5)
        : shared_ui::qt::mix_colors(ground, Qt::black, 0.2);
    for (const QPalette::ColorGroup group :
         { QPalette::Active, QPalette::Inactive }) {
        palette.setColor(group, QPalette::Window, ground);
        palette.setColor(group, QPalette::WindowText, ink);
        palette.setColor(group, QPalette::Base, field);
        palette.setColor(group, QPalette::Text, ink);
        palette.setColor(group, QPalette::Button, on_card ? field : t.control);
        palette.setColor(group, QPalette::ButtonText, ink);
        palette.setColor(group, QPalette::Highlight, t.focus);
        palette.setColor(group, QPalette::HighlightedText, t.on_primary);
    }
    palette.setColor(QPalette::Disabled, QPalette::Text, t.disabled_text);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, t.disabled_text);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, t.disabled_text);
    return palette;
}

check_chip::check_chip(
    const QString& text, const chip_kind kind, QWidget* parent
)
    : QLabel(text, parent) {
    switch (kind) {
    case chip_kind::ok:
        fill_ = QColor(0xe3, 0xf2, 0xe9);
        edge_ = QColor(0x9c, 0xcf, 0xb0);
        tint(this, QColor(0x1b, 0x5e, 0x35));
        break;
    case chip_kind::warn:
        fill_ = QColor(0xff, 0xf4, 0xd6);
        edge_ = QColor(0xd9, 0xb5, 0x4a);
        tint(this, QColor(0x5a, 0x43, 0x00));
        break;
    case chip_kind::info:
        fill_ = QColor(0xfc, 0xfc, 0xfc);
        edge_ = QColor(0xc3, 0xc7, 0xcb);
        tint(this, QColor(0x3d, 0x42, 0x47));
        break;
    }
    setFont(scaled(font(), 0.92));
    setContentsMargins(11, 4, 11, 4);
}

void check_chip::paintEvent(QPaintEvent* event) {
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(edge_);
        p.setBrush(fill_);
        const QRectF box = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        p.drawRoundedRect(box, box.height() / 2, box.height() / 2);
    }
    QLabel::paintEvent(event);
}

segmented::segmented(QWidget* parent, const int columns, const bool tabs)
    : QWidget(parent)
    , columns_(columns)
    , tabs_(tabs) {
    layout_ = new QGridLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(columns_ ? 6 : 0);
    group_.setExclusive(true);
    QObject::connect(&group_, &QButtonGroup::idClicked, this, [this](int id) {
        if (pick_)
            pick_(id);
    });
}

void segmented::add(const int id, const QString& text) {
    auto* button = new QToolButton(this);
    button->setText(text);
    button->setCheckable(true);
    button->setAutoRaise(tabs_);
    button->setMinimumHeight(28);
    button->setSizePolicy(
        columns_ ? QSizePolicy::Expanding : QSizePolicy::Preferred,
        QSizePolicy::Fixed
    );
    const int index = static_cast<int>(group_.buttons().size());
    group_.addButton(button, id);
    if (columns_)
        layout_->addWidget(button, index / columns_, index % columns_);
    else
        layout_->addWidget(button, 0, index);
}

void segmented::reset() {
    for (QAbstractButton* button : group_.buttons()) {
        group_.removeButton(button);
        delete button;
    }
}

void segmented::set_text(const int id, const QString& text) {
    if (QAbstractButton* button = group_.button(id))
        button->setText(text);
}

void segmented::set_available(
    const int id, const bool available, const QString& reason
) {
    if (QAbstractButton* button = group_.button(id)) {
        button->setEnabled(available);
        button->setToolTip(available ? QString() : reason);
    }
}

void segmented::set_current(const int id) {
    if (QAbstractButton* button = group_.button(id))
        button->setChecked(true);
}

void segmented::on_pick(std::function<void(int)> pick) {
    pick_ = std::move(pick);
}

void preview_canvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(0xdf, 0xe2, 0xe5));
    p.setPen(QColor(0xd6, 0xd9, 0xdc));
    for (int x = 0; x < width(); x += 16)
        p.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += 16)
        p.drawLine(0, y, width(), y);
    p.setPen(QColor(0xc3, 0xc7, 0xcb));
    p.drawRect(rect().adjusted(0, 0, -1, -1));
}

host_surface::host_surface(QWidget* parent)
    : QWidget(parent) {
    layout_ = new QVBoxLayout(this);
    layout_->setSpacing(12);
    // Android surfaces sit at the bottom of the phone; desktop ones hug.
    layout_->addStretch(0);
    caption_ = new QLabel(this);
    layout_->addWidget(caption_);
    QSizePolicy policy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void host_surface::set_content(QWidget* content) {
    if (content == content_)
        return;
    if (content_) {
        layout_->removeWidget(content_);
        content_->hide();
    }
    content_ = content;
    if (content_) {
        content_->setParent(this);
        layout_->addWidget(content_);
        content_->show();
    }
    updateGeometry();
}

void host_surface::set_look(
    const material_tokens& tokens, const qreal scale, const bool android,
    const int width, const QString& caption
) {
    tokens_ = tokens;
    android_ = android;
    width_ = width;
    QFont font(tokens.mono_family);
    font.setPixelSize(qRound(10.5 * scale));
    font.setCapitalization(QFont::AllUppercase);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 0.12 * font.pixelSize());
    caption_->setFont(font);
    caption_->setText(caption);
    tint(caption_, tokens.muted);
    layout_->setStretch(0, android ? 1 : 0);
    if (android) {
        layout_->setContentsMargins(14, 18, 14, 22);
        setMinimumHeight(520);
        setFixedWidth(width);
    } else {
        layout_->setContentsMargins(18, 18, 18, 18);
        setMinimumHeight(0);
        setMinimumWidth(0);
        setMaximumWidth(QWIDGETSIZE_MAX);
    }
    updateGeometry();
    update();
}

QSize host_surface::sizeHint() const {
    return { width_, heightForWidth(width_) };
}

void host_surface::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal r = android_ ? 20 : tokens_.radius + 2;
    p.setPen(QColor(0, 0, 0, 30));
    p.setBrush(tokens_.surface);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
}

device_frame::device_frame(QWidget* parent)
    : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
}

void device_frame::set_android(const bool android) {
    android_ = android;
    layout()->setContentsMargins(
        android ? QMargins(10, 14, 10, 22) : QMargins()
    );
    update();
}

void device_frame::paintEvent(QPaintEvent*) {
    if (!android_)
        return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x11, 0x14, 0x16));
    p.drawRoundedRect(rect(), 30, 30);
}
} // namespace studio
