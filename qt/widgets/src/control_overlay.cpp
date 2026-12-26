#include "shared_ui/qt/control_overlay.hpp"
#include "shared_ui/qt/action_group.hpp"
#include "shared_ui/qt/presentation.hpp"
#include <QBoxLayout>
#include <QEvent>
#include <algorithm>

namespace shared_ui::qt {
control_overlay::control_overlay(QWidget* parent)
    : QWidget(parent)
    , commands_(new QFrame(this))
    , layout_(new QBoxLayout(QBoxLayout::TopToBottom, this))
    , command_layout_(new QBoxLayout(QBoxLayout::LeftToRight, commands_)) {
    layout_->setContentsMargins(2, 2, 2, 2);
    layout_->setSpacing(2);
    layout_->setSizeConstraint(QLayout::SetNoConstraint);
    set_presentation_role(*commands_, QStringLiteral("transparent"));
    commands_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    command_layout_->setContentsMargins(4, 4, 4, 4);
    command_layout_->setSpacing(2);
}

void control_overlay::set_widgets(action_group& actions, QWidget& content) {
    // Replacing an adopted surface would create competing ownership/lifetimes.
    if (actions_ || content_)
        return;
    actions_ = &actions;
    content_ = &content;
    actions.setParent(commands_);
    content.setParent(this);
    command_layout_->addWidget(&actions);
    command_layout_->addStretch();
    relayout();
}

void control_overlay::arrange(
    Qt::Orientation composition, Qt::Orientation commands,
    bool emphasize_content, bool include_commands
) {
    composition_ = composition;
    orientation_ = commands;
    emphasize_ = emphasize_content;
    include_ = include_commands;
    relayout();
}

void control_overlay::set_bottom_clearance(int pixels) {
    const QMargins margins(2, 2, 2, std::max(2, pixels));
    if (layout_->contentsMargins() != margins)
        layout_->setContentsMargins(margins);
}

void control_overlay::relayout() {
    if (!content_ || !actions_)
        return;
    const bool docked = emphasize_ && composition_ == Qt::Vertical
        && presentation_for(*this).value == material::felt;
    const std::array<int, 5> arrangement { static_cast<int>(composition_),
                                           static_cast<int>(orientation_),
                                           static_cast<int>(emphasize_),
                                           static_cast<int>(include_),
                                           static_cast<int>(docked) };
    if (arrangement == arrangement_)
        return;
    arrangement_ = arrangement;
    while (layout_->count())
        delete layout_->takeAt(0);
    layout_->setDirection(
        composition_ == Qt::Horizontal ? QBoxLayout::LeftToRight
                                       : QBoxLayout::TopToBottom
    );
    command_layout_->setDirection(
        orientation_ == Qt::Vertical ? QBoxLayout::TopToBottom
                                     : QBoxLayout::LeftToRight
    );
    actions_->set_orientation(orientation_);
    if (emphasize_) {
        layout_->addStretch(docked ? 3 : 1);
        layout_->addWidget(content_, 0, Qt::AlignCenter);
        if (include_)
            layout_->addWidget(commands_, 0, Qt::AlignCenter);
        layout_->addStretch(1);
    } else {
        layout_->addStretch();
        layout_->addWidget(commands_, 0, Qt::AlignCenter);
        layout_->addWidget(content_, 0, Qt::AlignCenter);
    }
}

void control_overlay::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange
        || event->type() == QEvent::PaletteChange
        || event->type() == QEvent::FontChange)
        relayout();
}
} // namespace shared_ui::qt
