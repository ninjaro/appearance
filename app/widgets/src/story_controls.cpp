#include "shared_ui/qt/story_controls.hpp"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace shared_ui::qt {

story_page::story_page(QWidget* parent)
    : QWidget(parent) {
    const QColor ink("#2c2824");
    auto colors = palette();
    colors.setColor(QPalette::WindowText, ink);
    colors.setColor(QPalette::Text, ink);
    colors.setColor(QPalette::Base, QColor("#fff9ed"));
    setPalette(colors);
    // Apply the surface ink to labels and plain layout rows. Dialogs keep
    // their platform styling.
    setStyleSheet(
        QStringLiteral(
            "shared_ui--qt--story_page > QLabel, "
            "shared_ui--qt--story_page > .QWidget > QLabel { color: %1; }"
        )
            .arg(ink.name())
    );
}

void story_page::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    QLinearGradient gradient(0, 0, 0, height());
    gradient.setColorAt(0, QColor("#eadfc9"));
    gradient.setColorAt(1, QColor("#cdb38d"));
    painter.fillRect(rect(), gradient);
}

story_button::story_button(const QString& caption, QWidget* parent)
    : QAbstractButton(parent) {
    setText(caption);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    auto label_font = font();
    label_font.setPixelSize(15);
    label_font.setBold(true);
    setFont(label_font);
}

void story_button::set_primary(bool value) {
    primary_ = value;
    update();
}

QSize story_button::sizeHint() const {
    return { std::max(64, fontMetrics().horizontalAdvance(text()) + 24), 48 };
}

void story_button::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(isEnabled() ? 1.0 : 0.45);
    const auto fill = primary_ ? (isDown() ? "#256431" : "#2f7d3a")
        : isChecked()          ? (isDown() ? "#e2bb67" : "#f1d28f")
                               : (isDown() ? "#f3eadb" : "#ffffff");
    painter.setBrush(QColor(fill));
    painter.setPen(QPen(
        QColor(
            isChecked() || hasFocus() ? "#c88a1d"
                                      : (primary_ ? "#256431" : "#33000000")
        ),
        isChecked() || hasFocus() ? 2 : 1
    ));
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 12, 12);
    painter.setPen(QColor(primary_ ? "#ffffff" : "#2c2824"));
    const auto label = rect().adjusted(6, 0, -6, 0);
    painter.drawText(
        label, Qt::AlignCenter,
        fontMetrics().elidedText(text(), Qt::ElideRight, label.width())
    );
}

choice_card::choice_card(QWidget* parent)
    : QAbstractButton(parent) {
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void choice_card::set_caption(const QString& title, const QString& subtitle) {
    setText(title);
    subtitle_ = subtitle;
    setAccessibleName(title);
    setAccessibleDescription(subtitle);
    update();
}

void choice_card::set_picture(const QPixmap& picture) {
    picture_ = picture;
    update();
}

void choice_card::set_scene(bool value) {
    scene_ = value;
    updateGeometry();
    update();
}

QSize choice_card::sizeHint() const { return { 160, scene_ ? 128 : 132 }; }

QSize choice_card::minimumSizeHint() const { return { 72, 96 }; }

void choice_card::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(isEnabled() ? 1.0 : 0.5);
    const auto bounds = QRectF(rect()).adjusted(2, 2, -2, -2);
    QPainterPath clip;
    clip.addRoundedRect(bounds, 18, 18);
    painter.setClipPath(clip);
    painter.fillRect(
        bounds,
        QColor(
            scene_ ? (isChecked() ? "#ffd84f" : "#2a1d16")
                   : (isChecked() ? "#fff1d0" : "#fff9ed")
        )
    );
    const int caption_height = scene_ ? 28 : (subtitle_.isEmpty() ? 28 : 44);
    const QRect picture(6, 6, width() - 12, height() - caption_height - 12);
    if (!picture_.isNull()) {
        const auto scaled = picture_.scaled(
            picture.size(),
            scene_ ? Qt::KeepAspectRatioByExpanding : Qt::KeepAspectRatio,
            Qt::SmoothTransformation
        );
        painter.save();
        painter.setClipRect(picture);
        painter.drawPixmap(
            picture.center() - QPoint(scaled.width() / 2, scaled.height() / 2),
            scaled
        );
        painter.restore();
    }
    auto caption_font = font();
    caption_font.setBold(true);
    caption_font.setPixelSize(scene_ ? 12 : 14);
    painter.setFont(caption_font);
    painter.setPen(QColor(scene_ && !isChecked() ? "#ffffff" : "#2c2824"));
    painter.drawText(
        QRect(6, height() - caption_height, width() - 12, 24), Qt::AlignCenter,
        QFontMetrics(caption_font)
            .elidedText(text(), Qt::ElideRight, width() - 12)
    );
    if (!scene_ && !subtitle_.isEmpty()) {
        caption_font.setBold(false);
        caption_font.setPixelSize(11);
        painter.setFont(caption_font);
        painter.setPen(QColor("#75685c"));
        painter.drawText(
            QRect(6, height() - 22, width() - 12, 18), Qt::AlignCenter,
            QFontMetrics(caption_font)
                .elidedText(subtitle_, Qt::ElideRight, width() - 12)
        );
    }
    painter.setClipping(false);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(
        isChecked() ? QColor(scene_ ? "#ffd84f" : "#c88a1d")
                    : QColor("#d8c28a"),
        isChecked() || hasFocus() ? 3 : 2
    ));
    painter.drawRoundedRect(bounds, 18, 18);
}

} // namespace shared_ui::qt
