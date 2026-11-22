#pragma once

#include <QAbstractButton>
#include <QPixmap>
#include <QWidget>

namespace shared_ui::qt {

/// Warm page and controls adapted from the existing Chess interface.
/// Hosts supply content and commands; these components contain no game policy.
class story_page : public QWidget {
    Q_OBJECT
public:
    explicit story_page(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

class story_button : public QAbstractButton {
    Q_OBJECT
public:
    explicit story_button(const QString& text = {}, QWidget* parent = nullptr);
    void set_primary(bool value);
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool primary_ = false;
};

/// Selectable picture/caption card. Images are provided by the host, not loaded
/// or cached here. Scene mode retains the original dark gallery caption.
class choice_card : public QAbstractButton {
    Q_OBJECT
public:
    explicit choice_card(QWidget* parent = nullptr);
    void set_caption(const QString& title, const QString& subtitle = {});
    void set_picture(const QPixmap& picture);
    void set_scene(bool value);
    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString subtitle_;
    QPixmap picture_;
    bool scene_ = false;
};

} // namespace shared_ui::qt
