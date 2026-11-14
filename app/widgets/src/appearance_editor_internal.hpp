#pragma once

#include "shared_ui/qt/appearance_editor.hpp"
#include "shared_ui/qt/status_badge.hpp"

#include <QPushButton>
#include <QRadioButton>

namespace shared_ui::qt {
namespace editor_detail {
    struct grounds {
        QColor body;
        QColor bar;
        QColor preview;
        QColor rule;
    };

    grounds grounds_of(
        material shown, const material_tokens& tokens, const QPalette& palette
    );
    void ink(QWidget* widget, const QColor& color);
    QFont sized(QFont font, int pixels, int weight = -1, bool native = false);
    int leading_flags(Qt::LayoutDirection direction, int extra);

    class option_card final : public QRadioButton {
    public:
        enum class shape { card, plain_card, row };

        option_card(const shape form, QWidget* parent);

        void set_content(
            const QString& title, const QString& note,
            const QString& badge = {}, const bool badge_strong = false,
            const QString& trailing = {}, const bool trailing_live = true
        );

        void set_look(
            const material_tokens& tokens, const material shown,
            const bool touch, const QColor& ground
        );

        [[nodiscard]] QSize sizeHint() const override;

        [[nodiscard]] QSize minimumSizeHint() const override;

    protected:
        [[nodiscard]] bool hitButton(const QPoint& pos) const override;

        void paintEvent(QPaintEvent*) override;

    private:
        [[nodiscard]] QMargins padding() const;

        [[nodiscard]] int dot_space() const;

        [[nodiscard]] QFont base_font() const;

        [[nodiscard]] QFont title_font() const;

        [[nodiscard]] QFont note_font() const;

        [[nodiscard]] QFont badge_font() const;

        shape shape_;
        QString note_;
        QString badge_;
        bool badge_strong_ = false;
        QString trailing_;
        bool trailing_live_ = true;
        material_tokens tokens_;
        material shown_ = material::system;
        bool touch_ = false;
        QColor ground_;
    };

    enum class button_kind { primary, secondary, accent };

    class command_button final : public QPushButton {
    public:
        command_button(
            const QString& text, const button_kind kind, QWidget* parent
        );

        void set_look(
            const material_tokens& tokens, const material shown,
            const bool touch, const QColor& ground
        );

        [[nodiscard]] QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        [[nodiscard]] QFont kit_font() const;

        button_kind kind_;
        material_tokens tokens_;
        material shown_ = material::system;
        bool touch_ = false;
        QColor ground_;
    };
} // namespace editor_detail

class editor_notice final : public QWidget {
public:
    struct command {
        QString label;
        std::function<void()> run;
        bool primary = false;
    };

    editor_notice(
        const status_kind kind, const QString& heading, const QString& text,
        const QList<command>& commands, QWidget* parent
    );

    [[nodiscard]] QString text() const;

    void set_look(
        const material_tokens& tokens, const material shown, const bool touch
    );

protected:
    void paintEvent(QPaintEvent*) override;

private:
    status_kind kind_;
    QLabel* heading_ = nullptr;
    QLabel* text_ = nullptr;
    QList<editor_detail::command_button*> buttons_;
    material_tokens tokens_;
    material shown_ = material::system;
    status_colors colors_;
};
} // namespace shared_ui::qt
