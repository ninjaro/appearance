#ifndef SHARED_UI_QT_CONTROL_OVERLAY_HPP
#define SHARED_UI_QT_CONTROL_OVERLAY_HPP

#include <QFrame>
#include <QPointer>
#include <array>

class QBoxLayout;

namespace shared_ui::qt {
class action_group;

/// Two supplied surfaces: secondary commands and primary content. Owns their
/// presentation layout only, not visibility/permissions or a draft transaction.
/// Compose with the existing adaptive_surface when the whole overlay cannot
/// fit.
class control_overlay final : public QWidget {
    Q_OBJECT
public:
    explicit control_overlay(QWidget* parent = nullptr);
    void set_widgets(action_group& actions, QWidget& content);
    void arrange(
        Qt::Orientation composition, Qt::Orientation commands,
        bool emphasize_content, bool include_commands
    );
    void set_bottom_clearance(int pixels);

    [[nodiscard]] QFrame* command_surface() const { return commands_; }

protected:
    void changeEvent(QEvent* event) override;

private:
    void relayout();
    QFrame* commands_;
    QBoxLayout* layout_;
    QBoxLayout* command_layout_;
    QPointer<action_group> actions_;
    QPointer<QWidget> content_;
    Qt::Orientation composition_ = Qt::Vertical;
    Qt::Orientation orientation_ = Qt::Horizontal;
    bool emphasize_ = false;
    bool include_ = false;
    std::array<int, 5> arrangement_ { -1, -1, -1, -1, -1 };
};
} // namespace shared_ui::qt
#endif
