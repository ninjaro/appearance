#ifndef SHARED_UI_QT_STATUS_BADGE_HPP
#define SHARED_UI_QT_STATUS_BADGE_HPP

#include "shared_ui/qt/material.hpp"

#include <QString>
#include <QWidget>

namespace shared_ui::qt {
/// The kind of a host-supplied outcome or state. The badge communicates it and
/// never decides it.
enum class status_kind { positive, negative, warning, progress, neutral, live };

struct status_colors {
    QColor fill;
    QColor edge;
    QColor ink;
    bool dashed = false;
};

/// Colours and edge style of @p kind in @p tokens. Warning is dashed, so it
/// differs from the others by shape as well as colour.
[[nodiscard]] status_colors
status_colors_for(status_kind kind, const material_tokens& tokens);

/// A compact labelled status: text, an icon or edge style per kind, and the
/// material's colours. Never colour alone: every kind but neutral carries an
/// icon or a dashed edge.
class status_badge final : public QWidget {
    Q_OBJECT
public:
    explicit status_badge(QWidget* parent = nullptr);
    status_badge(
        status_kind kind, const QString& text, QWidget* parent = nullptr
    );

    void set_status(status_kind kind, const QString& text);

    [[nodiscard]] status_kind kind() const { return kind_; }

    [[nodiscard]] QString text() const { return text_; }

    void set_presentation(
        material value, platform_profile profile,
        const material_context& context = {}
    );

    [[nodiscard]] const material_tokens& tokens() const { return tokens_; }

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    [[nodiscard]] QFont label_font() const;
    [[nodiscard]] bool has_icon() const;
    [[nodiscard]] int icon_size() const;
    [[nodiscard]] QMargins padding() const;

    status_kind kind_ = status_kind::neutral;
    QString text_;
    material material_ = material::system;
    platform_profile profile_ = platform_profile::desktop_qt;
    material_tokens tokens_;
    material_context context_;
};
} // namespace shared_ui::qt

#endif // SHARED_UI_QT_STATUS_BADGE_HPP
